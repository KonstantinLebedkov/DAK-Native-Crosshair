#pragma once
#include "FrameTransport.h"
#include "Program.h"
namespace dak::game {
struct IngressDescriptor {
 bool receiptMarker{},ingressMarker{},bodyMarker{},crossReceipt{},extendedReceipt{},legacyResume{};
 bool Receipts()const{return receiptMarker&&crossReceipt&&extendedReceipt;}
};
// No cached verdict/pointers: inspect the current declaration once under the
// caller's existing execution-domain protection, then discard the descriptor.
template<class Type,class Named>IngressDescriptor InspectIngressContract(Type*type,Named named){
 IngressDescriptor out;if(!type)return out;
 auto props=type->GetPropertyIter();
 for(std::uint32_t i=0;i<type->GetNumProperties();++i){
  if(!props[i].info.type.IsBool())continue;
  auto key=props[i].name.c_str();
  out.receiptMarker|=FrameNameEqual(key,"DAKN_ReceiptContract1");
  out.ingressMarker|=FrameNameEqual(key,"DAKN_NativeIngressContract2");
  out.bodyMarker|=FrameNameEqual(key,"DAKN_NativeBodyContract3");
 }
 if(!out.receiptMarker)return out;
 auto funcs=type->GetMemberFuncIter();
 for(std::uint32_t i=0;i<type->GetNumMemberFuncs();++i){
  auto f=funcs[i].func;if(!f)continue;
  auto name=f->GetName().c_str();
  bool cross=FrameNameEqual(name,"DAKN_ResumeReceipt1"),ext=FrameNameEqual(name,"DAKN_FinishReceipt1"),legacy=FrameNameEqual(name,"DAKN_Resume");
  if(!cross&&!ext&&!legacy)continue;
  if(f->GetIsNative()||f->GetIsStatic()||!named(f->GetReturnType(),"None"))continue;
  auto count=ext?3u:(legacy?2u:4u)+unsigned(dak::resumeLocalIndices.size());
  if(f->GetParamCount()!=count)continue;bool valid=true;
  for(unsigned j=0;j<count;++j){
   RE::BSFixedString key;RE::BSScript::TypeInfo param;f->GetParam(j,key,param);
   const char*want=legacy?(j==0?"ObjectReference":j==1?"Int":dak::symbols[dak::resumeLocalIndices[j-2]].type):
    j==0?"Int":j==1?"String":ext?"DAKN_Frame1":j==2?"ObjectReference":j==3?"Int":dak::symbols[dak::resumeLocalIndices[j-4]].type;
   valid=valid&&named(param,want);
  }
  if(legacy)out.legacyResume=valid;
  else if(cross)out.crossReceipt|=valid;
  else out.extendedReceipt|=valid;
 }
 return out;
}
}
