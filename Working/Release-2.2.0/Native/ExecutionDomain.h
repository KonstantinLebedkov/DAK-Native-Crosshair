#pragma once
#include <shared_mutex>
namespace dak {
// Readers are ordinary VM execution/mutation; they remain concurrent. Native
// field snapshots/writes only TRY an exclusive acquisition. They never wait
// for a worker/foreign VM lock or prevent new readers while waiting.
class ExecutionDomain {
 std::shared_mutex mutex;
 struct Context {const ExecutionDomain*reader{};const ExecutionDomain*writer{};unsigned depth{};};
 inline static thread_local Context context{};
public:
 bool ReadingHere()const{return context.reader==this&&context.depth;}
 bool WritingHere()const{return context.writer==this;}
 struct Read {
  ExecutionDomain&domain;Context previous;bool acquired{};
  explicit Read(ExecutionDomain&d):domain(d),previous(context){
   if(!d.ReadingHere()&&!d.WritingHere()){d.mutex.lock_shared();acquired=true;}
   context.reader=&d;context.depth=previous.reader==&d?previous.depth+1:1;
  }
  ~Read(){context=previous;if(acquired)domain.mutex.unlock_shared();}
  Read(const Read&)=delete;
 };
 struct TryWrite {
  ExecutionDomain&domain;const ExecutionDomain*previous{};bool acquired{},suspended{};Context saved{};
  explicit TryWrite(ExecutionDomain&d,bool pausedVMNative=false):domain(d){
   if(d.WritingHere())return;
   if(d.ReadingHere()){
    if(!pausedVMNative)return;
    saved=context;d.mutex.unlock_shared();context.reader=nullptr;context.depth=0;suspended=true;
   }
   acquired=d.mutex.try_lock();if(acquired){previous=context.writer;context.writer=&d;}
   else if(suspended){d.mutex.lock_shared();context=saved;suspended=false;}
  }
  ~TryWrite(){if(acquired){context.writer=previous;domain.mutex.unlock();}if(suspended){domain.mutex.lock_shared();context=saved;}}
  explicit operator bool()const{return acquired;}
  TryWrite(const TryWrite&)=delete;
 };
};
}
