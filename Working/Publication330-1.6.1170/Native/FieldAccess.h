#pragma once
#include "ExecutionDomain.h"
#include <utility>
namespace dak {
template<class Value,class Alive,class Lookup>
bool ReadField(ExecutionDomain&domain,Alive alive,Lookup lookup,Value&out,bool pausedVMNative=false){
 Value snapshot;
 {
  ExecutionDomain::TryWrite access(domain,pausedVMNative);
  if(!access||!alive())return false;
  auto field=lookup();if(!field)return false;snapshot=*field;
 }
 out=std::move(snapshot);return true;
}
template<class Value,class Alive,class Lookup>
bool WriteField(ExecutionDomain&domain,Alive alive,Lookup lookup,Value value,bool pausedVMNative=false){
 Value retired;
 {
  ExecutionDomain::TryWrite access(domain,pausedVMNative);
  if(!access||!alive())return false;
  auto field=lookup();if(!field)return false;
  retired=std::move(*field);*field=std::move(value);
 }
 return true;
}
inline bool OwnerThread(unsigned expected,unsigned current){return expected!=0&&expected==current;}
}
