#pragma once
#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <limits>
#include <stdexcept>
#include <chrono>
#include <string>
#include <string_view>
namespace dak::receipt {
enum class State:int {Prepared,Running,Pending,Offering,AwaitAck,Refused,CaptureFault,PublicationUnknown,NativeAborted,ExecutionUnknown,ResultQuarantined,Cancelled,Transferred,Completed};
enum class Reply {Refused,AcceptedUnconfirmed};
enum class CancelReason {None,Explicit,WorldBoundary,UnknownTimeout};
inline std::uint64_t MonotonicMs(){return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
struct Base {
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
template<class Work>class Ledger {
 std::mutex mutex;std::map<int,std::shared_ptr<Work>>entries;int next{},lastRetry{};std::atomic_uint live{};
public:
 std::atomic_uint64_t transferred{},cancelled{},completed{},unknownTimeouts{};
 std::shared_ptr<Work> Register(std::shared_ptr<Work>w){
  std::lock_guard lock(mutex);if(next==(std::numeric_limits<int>::max)())throw std::overflow_error("receipt id exhausted before native entry");
  w->id=++next;entries.emplace(w->id,w);live.fetch_add(1,std::memory_order_release);return w;
 }
 std::shared_ptr<Work> Find(int id){std::lock_guard lock(mutex);auto i=entries.find(id);return i==entries.end()?nullptr:i->second;}
 unsigned Count(){std::lock_guard lock(mutex);return unsigned(entries.size());}
 bool Empty()const{return live.load(std::memory_order_acquire)==0;}
 std::shared_ptr<Work> Retryable(std::uint64_t epoch,bool includeAwait=false,std::uint64_t now=(std::numeric_limits<std::uint64_t>::max)()){
  std::lock_guard lock(mutex);
  auto eligible=[&](const auto&w){auto s=w->state.load();return w->epoch==epoch&&w->channel!=2&&(includeAwait||now>=w->retryAfter.load())&&(s==State::Refused||s==State::CaptureFault||s==State::PublicationUnknown||(includeAwait&&s==State::AwaitAck));};
  // Rotate eligible deliveries; a permanent capture fault cannot starve others.
  auto start=entries.upper_bound(lastRetry);
  for(auto i=start;i!=entries.end();++i)if(eligible(i->second)){lastRetry=i->first;return i->second;}
  for(auto i=entries.begin();i!=start;++i)if(eligible(i->second)){lastRetry=i->first;return i->second;}
  return {};
 }
 // Entry ACK is the ownership receipt. A bool dispatch result is never commit.
 std::shared_ptr<Work> Claim(int id,std::uint64_t epoch,std::uintptr_t owner,int channel,std::string_view token={}){
  std::lock_guard lock(mutex);auto i=entries.find(id);if(i==entries.end())return {};
  auto w=i->second;if(w->epoch!=epoch||w->owner!=owner||w->channel!=channel||w->token!=token||!w->offered||!PublicationState(w->state))return {};
  w->state=State::Transferred;entries.erase(i);live.fetch_sub(1,std::memory_order_release);++transferred;return w;
 }
 void Retire(const std::shared_ptr<Work>&w,State terminal,CancelReason reason=CancelReason::Explicit){
  std::shared_ptr<Work>release;
  {std::lock_guard lock(mutex);auto i=entries.find(w->id);if(i==entries.end()||i->second!=w)return;
   w->cancelReason=terminal==State::Cancelled?reason:CancelReason::None;w->state=terminal;release=std::move(i->second);entries.erase(i);live.fetch_sub(1,std::memory_order_release);
   if(terminal==State::Completed)++completed;else if(terminal==State::Cancelled)++cancelled;}
 }
 unsigned CancelAll(){
  std::map<int,std::shared_ptr<Work>>release;
  {std::lock_guard lock(mutex);release.swap(entries);live.store(0,std::memory_order_release);}
  for(auto&[id,w]:release){w->cancelReason=CancelReason::WorldBoundary;w->state=State::Cancelled;}
  cancelled+=release.size();return unsigned(release.size()); // destruct outside mutex
 }
 // Polling does not alter unknownStamp. Only an explicit substantive Progress
 // update resets it; regular Pending/awaited calls have no Unknown deadline.
 bool Progress(int id,std::uint64_t epoch,std::uint64_t substantiveKey,std::uint64_t now){
  std::lock_guard lock(mutex);auto i=entries.find(id);if(i==entries.end()||i->second->epoch!=epoch)return false;
  if(i->second->progressKey==substantiveKey)return false;
  i->second->progressKey=substantiveKey;if(i->second->unknownStamp)i->second->unknownStamp=now+1;return true;
 }
 unsigned ExpireUnknown(std::uint64_t now){
  std::map<int,std::shared_ptr<Work>>release;
  {std::lock_guard lock(mutex);for(auto i=entries.begin();i!=entries.end();){
   auto stamp=i->second->unknownStamp.load();
   if(stamp&&i->second->state!=State::AwaitAck&&now>=stamp-1&&now-(stamp-1)>=10000){
    i->second->cancelReason=CancelReason::UnknownTimeout;i->second->state=State::Cancelled;
    auto node=entries.extract(i++);release.insert(std::move(node));live.fetch_sub(1,std::memory_order_release);++unknownTimeouts;++cancelled;
   }else ++i;
  }}
  return unsigned(release.size()); // release roots after the lock, never ACK VM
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
