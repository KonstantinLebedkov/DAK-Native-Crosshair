#pragma once
#include "ExtendedHost.h"
#include <functional>
#include "FrameTransport.h"
namespace dak::game {
using ExtendedNode=dak::extended::Frame<ExtendedHost>;
using ExtendedTree=dak::extended::Tree<ExtendedHost>;
inline bool ExtendedContract(const ObjectPtr&subject){
 if(!subject||!subject->IsConstructed()||!subject->IsInitialized()||!subject->IsValid())return false;
 auto type=subject->GetTypeInfo();if(!type||!NameIs(type->GetName(),"DAK_AddonsCollectionQuestScript"))return false;
 auto props=type->GetPropertyIter();for(std::uint32_t i=0;i<type->GetNumProperties();++i)if(NameIs(props[i].name.c_str(),"DAKN_NativeBodyContract3")&&props[i].info.type.IsBool())return true;
 return false;
}
using ExtendedTransport=FrameTransport<ExtendedHost,VM>;
// Public native-function interface, with an explicitly declared script-object
// result. The generic templated form marshaller cannot express a pure VM class.
class FrameNative final:public RE::BSScript::NF_util::NativeFunctionBase {
public:
 using Body=std::function<bool(VM&,std::uint32_t,std::span<const Value>,Value&,const ObjectPtr&)>;
private:
 Body body;
public:
 FrameNative(VM*vm,const char*name,bool continuation,Body callback):
  NativeFunctionBase(name,"DAKNativeCrosshair",true,continuation?2:5),body(std::move(callback)){
  Type frame,alias,actor,perk;
  vm->GetScriptObjectType1("DAKN_Frame1",frame);vm->GetScriptObjectType1("ReferenceAlias",alias);
  vm->GetScriptObjectType1("Actor",actor);vm->GetScriptObjectType1("Perk",perk);
  if(!frame||!alias||!actor||!perk)throw std::runtime_error("extended native interface types unavailable");
  _retType=RE::BSScript::TypeInfo(frame->GetRawType());
  _descTable.entries[0].second=RE::BSScript::TypeInfo(alias->GetRawType());
  if(continuation)_descTable.entries[1].second=RE::BSScript::TypeInfo(frame->GetRawType());
  else{
   using Raw=RE::BSScript::TypeInfo::RawType;
   _descTable.entries[1].second=RE::BSScript::TypeInfo(Raw::kInt);
   _descTable.entries[2].second=RE::BSScript::TypeInfo(Raw::kString);
   _descTable.entries[3].second=RE::BSScript::TypeInfo(actor->GetRawType());
   _descTable.entries[4].second=RE::BSScript::TypeInfo(perk->GetRawType());
  }
 }
 bool HasStub()const override{return bool(body);}
 bool MarshallAndDispatch(Value&,VM&vm,std::uint32_t stack,Value&result,const RE::BSScript::StackFrame&frame)const override{
  try{
   auto page=frame.GetPageForFrame();std::array<Value,5>args{};
   for(unsigned i=0;i<GetParamCount();++i)args[i]=frame.GetStackFrameVariable(i,page);
   ObjectPtr caller;unsigned depth=0;
   for(auto f=frame.previousFrame;f&&depth++<64;f=f->previousFrame){
    if(f->owningFunction&&!f->owningFunction->GetIsNative()){
     if(f->self.IsObject()&&f->self.GetObject()&&f->self.GetObject()->GetTypeInfo()&&NameIs(f->self.GetObject()->GetTypeInfo()->GetName(),"DAK_AddonsCollectionQuestScript"))caller=f->self.GetObject();
     break;
    }
   }
   return body(vm,stack,std::span<const Value>(args.data(),GetParamCount()),result,caller);
  }catch(const std::exception&e){spdlog::error("DAK extended bridge abort: {}; no prefix replay",e.what());return false;}
 }
};
}
