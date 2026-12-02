#pragma once
#include "ExecutionDomain.h"
#include <utility>
namespace dak {
template<class Machine,int ID=0>struct VMUpdateAfterReader {
 inline static void(*prior)(Machine*,float){};
 inline static ExecutionDomain*domain{};inline static void(*after)(){};
 static void Call(Machine*vm,float time){{ExecutionDomain::Read scope(*domain);prior(vm,time);}after();}
 static bool Install(ExecutionDomain&context,void*target,bool(*install)(void*,void*,void**),void(*callback)()){
  domain=&context;after=callback;return install(target,reinterpret_cast<void*>(&Call),reinterpret_cast<void**>(&prior));
 }
};
template<class Signature,int ID>struct ReaderHook;
template<int ID,class R,class...A>struct ReaderHook<R(A...),ID>{
 inline static R(*prior)(A...){};
 inline static ExecutionDomain*domain{};
 static R Call(A...args){ExecutionDomain::Read scope(*domain);return prior(std::forward<A>(args)...);}
 static bool Install(ExecutionDomain&context,void*target,bool(*install)(void*,void*,void**)){
  domain=&context;return install(target,reinterpret_cast<void*>(&Call),reinterpret_cast<void**>(&prior));
 }
};
}
