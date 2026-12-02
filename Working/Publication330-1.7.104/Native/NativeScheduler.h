#pragma once
#include <condition_variable>
#include <functional>
#include <deque>
#include <mutex>
#include <thread>
#include <chrono>
#include <map>
namespace dak::strict {
// Independent sleeping executors; callbacks/capture destruction never hold queue locks.
class Scheduler {
 using Task=std::function<void()>;
 std::function<void(Task)>post;std::function<bool()>cross,binding;
 std::mutex mutex,pureMutex;std::condition_variable wake,pureWake;
 unsigned requested{},queued{};bool stopping{},pureStopping{};std::deque<Task>pure;
 std::thread worker,metadata;
 struct Timed {Task job;std::function<bool()> allowed;};
 std::multimap<std::chrono::steady_clock::time_point,Timed> timed;
 void Compute(){for(;;){Task job;{
  std::unique_lock lock(pureMutex);pureWake.wait(lock,[&]{return pureStopping||!pure.empty();});
  if(pureStopping)return;job=std::move(pure.front());pure.pop_front();
 }try{job();}catch(...){} }}
 void Run(){std::unique_lock lock(mutex);for(;;){
  if(stopping)return;
  auto now=std::chrono::steady_clock::now();
  if(!timed.empty()&&timed.begin()->first<=now){
   auto job=std::move(timed.begin()->second);timed.erase(timed.begin());lock.unlock();
   try{if(!job.allowed||job.allowed())post([task=std::move(job.job)]{try{task();}catch(...){}});}catch(...){}job={};lock.lock();continue;
  }
  if(requested&~queued){
   wake.wait_for(lock,std::chrono::milliseconds(16),[&]{return stopping;});if(stopping)return;
   for(unsigned lane:{2u,1u})if((requested&~queued)&lane){
    requested&=~lane;queued|=lane;lock.unlock();
    try{post([this,lane]{bool again=false;try{again=lane==1?cross():binding();}catch(...){again=true;}
     {std::lock_guard guard(mutex);queued&=~lane;if(again)requested|=lane;}wake.notify_one();
    });}catch(...){std::lock_guard guard(mutex);queued&=~lane;requested|=lane;}
    lock.lock();
   }continue;
  }
  if(timed.empty())wake.wait(lock,[&]{return stopping||(requested&~queued)||!timed.empty();});
  else {auto deadline=timed.begin()->first;wake.wait_until(lock,deadline);}
 }}
public:
 Scheduler(std::function<void(Task)>p,std::function<bool()>c,std::function<bool()>b):
  post(std::move(p)),cross(std::move(c)),binding(std::move(b)){
  worker=std::thread([this]{Run();});
  try{metadata=std::thread([this]{Compute();});}catch(...){
   {std::lock_guard lock(mutex);stopping=true;}wake.notify_one();worker.join();throw;
  }
 }
 ~Scheduler(){std::deque<Task>release;decltype(timed) timedRelease;
  {std::lock_guard lock(mutex);stopping=true;timedRelease.swap(timed);}
  {std::lock_guard lock(pureMutex);pureStopping=true;release.swap(pure);}
  wake.notify_one();pureWake.notify_one();worker.join();metadata.join();
 }
 void Pure(Task job){{std::lock_guard lock(pureMutex);if(!pureStopping)pure.push_back(std::move(job));}pureWake.notify_one();}
 void At(std::chrono::steady_clock::time_point time,Task job,std::function<bool()> allowed={}){{std::lock_guard lock(mutex);if(!stopping)timed.emplace(time,Timed{std::move(job),std::move(allowed)});}wake.notify_one();}
 void Cross(){Request(1);}void Binding(){Request(2);}
 void Request(unsigned lane){{std::lock_guard lock(mutex);if(!stopping)requested|=lane;}wake.notify_one();}
};
}
