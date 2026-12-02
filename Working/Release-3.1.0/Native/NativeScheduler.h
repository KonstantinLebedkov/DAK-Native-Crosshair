#pragma once
#include <condition_variable>
#include <functional>
#include <deque>
#include <mutex>
#include <thread>
#include <chrono>
namespace dak::strict {
// Independent sleeping executors; callbacks/capture destruction never hold queue locks.
class Scheduler {
 using Task=std::function<void()>;
 std::function<void(Task)>post;std::function<bool()>cross,binding;
 std::mutex mutex,pureMutex;std::condition_variable wake,pureWake;
 unsigned requested{},queued{};bool stopping{},pureStopping{};std::deque<Task>pure;
 std::thread worker,metadata;
 void Compute(){for(;;){Task job;{
  std::unique_lock lock(pureMutex);pureWake.wait(lock,[&]{return pureStopping||!pure.empty();});
  if(pureStopping)return;job=std::move(pure.front());pure.pop_front();
 }try{job();}catch(...){} }}
 void Run(){std::unique_lock lock(mutex);for(;;){
  wake.wait(lock,[&]{return stopping||(requested&~queued);});if(stopping)return;
  wake.wait_for(lock,std::chrono::milliseconds(16),[&]{return stopping;});if(stopping)return;
  for(unsigned lane:{2u,1u})if((requested&~queued)&lane){
   requested&=~lane;queued|=lane;lock.unlock();
   try{post([this,lane]{bool again=false;try{again=lane==1?cross():binding();}catch(...){again=true;}
    {std::lock_guard guard(mutex);queued&=~lane;if(again)requested|=lane;}wake.notify_one();
   });}catch(...){std::lock_guard guard(mutex);queued&=~lane;requested|=lane;}
   lock.lock();
  }
 }}
public:
 Scheduler(std::function<void(Task)>p,std::function<bool()>c,std::function<bool()>b):
  post(std::move(p)),cross(std::move(c)),binding(std::move(b)){
  worker=std::thread([this]{Run();});
  try{metadata=std::thread([this]{Compute();});}catch(...){
   {std::lock_guard lock(mutex);stopping=true;}wake.notify_one();worker.join();throw;
  }
 }
 ~Scheduler(){std::deque<Task>release;
  {std::lock_guard lock(mutex);stopping=true;}
  {std::lock_guard lock(pureMutex);pureStopping=true;release.swap(pure);}
  wake.notify_one();pureWake.notify_one();worker.join();metadata.join();
 }
 void Pure(Task job){{std::lock_guard lock(pureMutex);if(!pureStopping)pure.push_back(std::move(job));}pureWake.notify_one();}
 void Cross(){Request(1);}void Binding(){Request(2);}
 void Request(unsigned lane){{std::lock_guard lock(mutex);if(!stopping)requested|=lane;}wake.notify_one();}
};
}
