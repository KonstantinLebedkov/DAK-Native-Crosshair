#pragma once
#include <atomic>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <memory>
#include <mutex>
#include <limits>
#include <stdexcept>
#include <chrono>
#include <string>
#include <string_view>
#include "TimeSlice.h"
namespace dak::receipt {
enum class State:int {Prepared,Running,Pending,Offering,AwaitAck,Refused,CaptureFault,PublicationUnknown,NativeAborted,ExecutionUnknown,ResultQuarantined,Cancelled,Transferred,Completed};
enum class Reply {Refused,AcceptedUnconfirmed};
enum class CancelReason {None,Explicit,WorldBoundary,UnknownTimeout};
inline std::uint64_t MonotonicMs(){return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
struct Base {
 std::shared_ptr<Base>releaseNext;
 int id{};std::uint64_t epoch{};std::uintptr_t owner{};int channel{};std::string token;
 std::atomic<State>state{State::Prepared};std::atomic_bool offered{};
 std::atomic_uint attempts{};
 std::atomic_uint64_t retryAfter{};
 std::atomic_uint64_t unknownStamp{};std::atomic<CancelReason>cancelReason{CancelReason::None};
 std::atomic_uint64_t progressKey{};
 void Unknown(std::uint64_t now){std::uint64_t zero=0;unknownStamp.compare_exchange_strong(zero,now+1);}
};
inline bool PublicationState(State s){return s==State::Pending||s==State::Offering||s==State::AwaitAck||s==State::Refused||s==State::CaptureFault||s==State::PublicationUnknown;}
inline void DeferPublicationRetry(Base&w,State state,std::uint64_t now){
 if(state==State::Refused||state==State::CaptureFault||state==State::PublicationUnknown)w.retryAfter=now+100;
}
template<class Work,class Allocator=std::allocator<std::shared_ptr<Work>>>class Ledger {
 std::mutex mutex;std::vector<std::shared_ptr<Work>,Allocator>entries;int next{},lastRetry{},lastExpire{};std::atomic_uint live{};
 auto Lower(int id){return std::lower_bound(entries.begin(),entries.end(),id,[](const auto&w,int key){return w->id<key;});}
 static void Chain(std::shared_ptr<Base>&release,std::shared_ptr<Work>&w){w->releaseNext=std::move(release);release=std::move(w);}
 static void Drain(std::shared_ptr<Base>release){
  // Iterative release, outside mutex, with no allocation or recursive chain
  // destruction. Every extracted work loses the temporary cleanup link.
  while(release){auto nextRoot=std::move(release->releaseNext);release.reset();release=std::move(nextRoot);}
 }
public:
 std::atomic_uint64_t transferred{},cancelled{},completed{},unknownTimeouts{};
 std::shared_ptr<Work> Register(std::shared_ptr<Work>w){
  std::lock_guard lock(mutex);if(next==(std::numeric_limits<int>::max)())throw std::overflow_error("receipt id exhausted before native entry");
  w->id=++next;entries.push_back(w);live.fetch_add(1,std::memory_order_release);return w;
 }
 std::shared_ptr<Work> Find(int id){std::lock_guard lock(mutex);auto i=Lower(id);return i==entries.end()||(*i)->id!=id?nullptr:*i;}
 unsigned Count(){std::lock_guard lock(mutex);return unsigned(entries.size());}
 bool Empty()const{return live.load(std::memory_order_acquire)==0;}
 std::shared_ptr<Work> Retryable(std::uint64_t epoch,bool includeAwait=false,std::uint64_t now=(std::numeric_limits<std::uint64_t>::max)(),unsigned limit=(std::numeric_limits<unsigned>::max)()){
  std::lock_guard lock(mutex);if(entries.empty())return {};dak::TimeSlice slice;
  auto eligible=[&](const auto&w){auto state=w->state.load();return w->epoch==epoch&&w->channel!=2&&(includeAwait||now>=w->retryAfter.load())&&(state==State::Refused||state==State::CaptureFault||state==State::PublicationUnknown||(includeAwait&&state==State::AwaitAck));};
  auto i=std::upper_bound(entries.begin(),entries.end(),lastRetry,[](int key,const auto&w){return key<w->id;});
  auto count=(std::min)(std::size_t(limit),entries.size());
  for(std::size_t n=0;n<count&&(limit==(std::numeric_limits<unsigned>::max)()||slice.More());++n){
   if(i==entries.end())i=entries.begin();lastRetry=(*i)->id;if(eligible(*i))return *i;++i;
  }return {};
 }
 std::shared_ptr<Work> Claim(int id,std::uint64_t epoch,std::uintptr_t owner,int channel,std::string_view token={}){
  std::lock_guard lock(mutex);auto i=Lower(id);if(i==entries.end()||(*i)->id!=id)return {};
  auto w=*i;if(w->epoch!=epoch||w->owner!=owner||w->channel!=channel||w->token!=token||!w->offered||!PublicationState(w->state))return {};
  w->state=State::Transferred;entries.erase(i);live.fetch_sub(1,std::memory_order_release);++transferred;return w;
 }
 void Retire(const std::shared_ptr<Work>&w,State terminal,CancelReason reason=CancelReason::Explicit){
  std::shared_ptr<Work>release;
  {std::lock_guard lock(mutex);auto i=Lower(w->id);if(i==entries.end()||*i!=w)return;
   w->cancelReason=terminal==State::Cancelled?reason:CancelReason::None;w->state=terminal;release=std::move(*i);entries.erase(i);live.fetch_sub(1,std::memory_order_release);
   if(terminal==State::Completed)++completed;else if(terminal==State::Cancelled)++cancelled;}
 }
 unsigned CancelAll(){
  std::shared_ptr<Base>release;unsigned count{};
  {std::lock_guard lock(mutex);count=unsigned(entries.size());
   for(auto&w:entries){w->cancelReason=CancelReason::WorldBoundary;w->state=State::Cancelled;Chain(release,w);}
   entries.clear();live.store(0,std::memory_order_release);cancelled+=count;
  }
  Drain(std::move(release));return count;
 }
 bool Progress(int id,std::uint64_t epoch,std::uint64_t substantiveKey,std::uint64_t now){
  std::lock_guard lock(mutex);auto i=Lower(id);if(i==entries.end()||(*i)->id!=id||(*i)->epoch!=epoch)return false;
  auto&w=*i;if(w->progressKey==substantiveKey)return false;
  w->progressKey=substantiveKey;if(w->unknownStamp)w->unknownStamp=now+1;return true;
 }
 unsigned ExpireUnknown(std::uint64_t now,unsigned limit=(std::numeric_limits<unsigned>::max)()){
  std::shared_ptr<Base>release;unsigned removed{};
  {std::lock_guard lock(mutex);dak::TimeSlice slice;
   auto i=std::upper_bound(entries.begin(),entries.end(),lastExpire,[](int key,const auto&w){return key<w->id;});
   auto count=(std::min)(std::size_t(limit),entries.size());
   for(std::size_t n=0;n<count&&!entries.empty()&&(limit==(std::numeric_limits<unsigned>::max)()||slice.More());++n){
    if(i==entries.end())i=entries.begin();auto&w=*i;lastExpire=w->id;auto stamp=w->unknownStamp.load();
    if(stamp&&w->state!=State::AwaitAck&&now>=stamp-1&&now-(stamp-1)>=10000){
     w->cancelReason=CancelReason::UnknownTimeout;w->state=State::Cancelled;Chain(release,w);i=entries.erase(i);++removed;
    }else ++i;
   }
   live.fetch_sub(removed,std::memory_order_release);unknownTimeouts+=removed;cancelled+=removed;
  }Drain(std::move(release));return removed;
 }

};
// Only (idempotent) packaging/publication is retried. This function never
// executes the handler, advances PC, invokes an effect or treats None as success.
template<class Work,class Capture,class Dispatch>State Publish(const std::shared_ptr<Work>&w,Capture capture,Dispatch dispatch,std::uint64_t(*now)()=&MonotonicMs){
 auto expected=w->state.load();
 do{if(!PublicationState(expected))return expected;}while(!w->state.compare_exchange_weak(expected,State::Pending));
 ++w->attempts;
 try{capture();}catch(...){expected=State::Pending;w->state.compare_exchange_strong(expected,State::CaptureFault);return w->state;}
 expected=State::Pending;w->offered=true;if(!w->state.compare_exchange_strong(expected,State::Offering))return w->state;
 try{auto reply=dispatch();State offering=State::Offering;auto changed=w->state.compare_exchange_strong(offering,reply==Reply::AcceptedUnconfirmed?State::AwaitAck:State::Refused);if(changed&&reply==Reply::AcceptedUnconfirmed)w->unknownStamp=0;}
 catch(...){State offering=State::Offering;if(w->state.compare_exchange_strong(offering,State::PublicationUnknown))w->Unknown(now());}
 return w->state;
}
}
