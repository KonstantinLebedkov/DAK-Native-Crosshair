#include "NativeScheduler.h"
#include <vector>
#include <future>
#include <iostream>
#include <stdexcept>
#include <atomic>
using dak::strict::Scheduler;
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
int main()try{
 std::mutex mutex;std::condition_variable wake;std::deque<std::function<void()>> ownerQueue;
 std::atomic_uint posts{},crossCalls{},bindingCalls{};auto owner=std::this_thread::get_id();
 std::promise<std::thread::id>pureDone;auto done=pureDone.get_future();
 Scheduler scheduler([&](auto task){{std::lock_guard lock(mutex);ownerQueue.push_back(std::move(task));++posts;}wake.notify_one();},
 [&]{check(std::this_thread::get_id()==owner,"cross owner affinity");return ++crossCalls<3;},
 [&]{check(std::this_thread::get_id()==owner,"binding owner affinity");++bindingCalls;return false;});
 scheduler.Pure([&]{pureDone.set_value(std::this_thread::get_id());});
 check(done.wait_for(std::chrono::seconds(3))==std::future_status::ready&&done.get()!=owner,"pure metadata work is asynchronous");
 for(int i=0;i<1000;++i)scheduler.Cross();
 scheduler.Binding();
 auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
 while((crossCalls<3||bindingCalls<1)&&std::chrono::steady_clock::now()<deadline){
  std::function<void()> task;{std::unique_lock lock(mutex);wake.wait_for(lock,std::chrono::milliseconds(100),[&]{return !ownerQueue.empty();});if(ownerQueue.empty())continue;check(ownerQueue.size()<=2,"one task per lane in flight");task=std::move(ownerQueue.front());ownerQueue.pop_front();}task();
 }
 check(crossCalls==3&&bindingCalls==1,"coalesced native retries and distinct binding lane complete");
 auto before=posts.load();
 {std::unique_lock lock(mutex);check(!wake.wait_for(lock,std::chrono::milliseconds(80),[&]{return !ownerQueue.empty();}),"idle scheduler does not poll owner");}
 check(posts==before&&posts<=5,"no per-event owner task flood");
 auto start=std::chrono::steady_clock::now();std::vector<unsigned>timers;
 scheduler.At(start+std::chrono::milliseconds(20),[]{throw std::runtime_error("cancelled timer executed");},[]{return false;});
 for(unsigned delay:{100u,500u,1000u})scheduler.At(start+std::chrono::milliseconds(delay),[&,delay]{check(std::this_thread::get_id()==owner,"timed callbacks execute on owner");check(std::chrono::steady_clock::now()>=start+std::chrono::milliseconds(delay),"timer never fires before absolute deadline");timers.push_back(delay);});
 while(timers.size()<3&&std::chrono::steady_clock::now()<start+std::chrono::seconds(3)){
  std::function<void()> task;{std::unique_lock lock(mutex);wake.wait_for(lock,std::chrono::milliseconds(100),[&]{return !ownerQueue.empty();});if(ownerQueue.empty())continue;task=std::move(ownerQueue.front());ownerQueue.pop_front();}task();
 }
 check(posts==before+3,"cancelled timer discarded on worker before owner post");
 check(timers==std::vector<unsigned>({100,500,1000}),"three absolute deadlines in order, no per-frame polling");
 std::cout<<"PASS worker pure tasks, owner affinity, 1000-arrival coalescing, independent lanes, retained native retry, idle zero-poll\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
