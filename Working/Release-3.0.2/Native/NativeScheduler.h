#pragma once
#include <condition_variable>
#include <functional>
#include <deque>
#include <mutex>
#include <thread>
#include <chrono>
namespace dak::strict {
// Native scheduling only. Crosshair and binding maintenance are distinct tasks:
// a crosshair callback cannot call a VM bootstrap/index API.
class Scheduler {
 using Task=std::function<void()>;
 std::function<void(Task)>post;
 std::function<bool()>cross,binding;
 std::mutex mutex;std::condition_variable wake;
 unsigned requested{},queued{};bool stopping{};std::deque<Task> pure;
 std::thread worker;
 void Run(){
  std::unique_lock lock(mutex);
  for(;;){
   wake.wait(lock,[&]{return stopping||!pure.empty()||(requested&~queued);});if(stopping)return;
   if(!pure.empty()){auto job=std::move(pure.front());pure.pop_front();lock.unlock();try{job();}catch(...){}lock.lock();continue;}
   // Coalesce arrivals and bound retry frequency. This wait is on the worker.
   wake.wait_for(lock,std::chrono::milliseconds(16),[&]{return stopping;});if(stopping)return;
   for(unsigned lane:{2u,1u})if((requested&~queued)&lane){
    requested&=~lane;queued|=lane;
    lock.unlock();
    try{post([this,lane]{
     bool again=false;try{again=lane==1?cross():binding();}catch(...){again=true;}
     {std::lock_guard guard(mutex);queued&=~lane;if(again)requested|=lane;}wake.notify_one();
    });}catch(...){std::lock_guard guard(mutex);queued&=~lane;requested|=lane;}
    lock.lock();
   }
  }
 }
public:
 Scheduler(std::function<void(Task)>p,std::function<bool()>c,std::function<bool()>b):
  post(std::move(p)),cross(std::move(c)),binding(std::move(b)),worker([this]{Run();}){}
 ~Scheduler(){{std::lock_guard lock(mutex);stopping=true;}wake.notify_one();worker.join();}
 void Pure(Task job){{std::lock_guard lock(mutex);pure.push_back(std::move(job));}wake.notify_one();}
 void Cross(){Request(1);}void Binding(){Request(2);}
 void Request(unsigned lane){{std::lock_guard lock(mutex);requested|=lane;}wake.notify_one();}
};
}
