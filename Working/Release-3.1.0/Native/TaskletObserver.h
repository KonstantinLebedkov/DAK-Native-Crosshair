#pragma once
#include <RE/Skyrim.h>
#include "ExecutionDomain.h"
#undef GetObject
namespace dak {
// The dispatch owns tasklet/stack on entry. Engine ID105176 prepares its
// scratch topFrame FROM stack->top (1.7.104 RVA14D635D..14D6365).
// Snapshot only the receiver while that input frame exists. prior may pop
// frames or retire the tasklet: no tasklet/stack/frame access is allowed after.
template<class Context>struct TaskletObserver {
 using Tasklet=RE::BSScript::Internal::CodeTasklet;
 using ObjectPtr=RE::BSTSmartPointer<RE::BSScript::Object>;
 inline static void(*prior)(Tasklet*){};
 static void Call(Tasklet*tasklet){
  ExecutionDomain::Read guard(Context::Domain());
  const auto epoch=Context::Epoch();
  ObjectPtr object;
  if(tasklet&&tasklet->stack){
   auto frame=tasklet->stack->top;
   if(frame&&frame->self.IsObject()&&Context::Relevant(frame->self.GetType().GetTypeInfo()))
    object=frame->self.GetObject();
  }
  prior(tasklet);
  if(object&&Context::Alive(epoch))Context::Notify(std::move(object));
 }
};
}
