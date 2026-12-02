#pragma once
#include <RE/Skyrim.h>
#include <functional>
#undef GetObject
namespace dak::game {
class ReceiptAckNative final:public RE::BSScript::NF_util::NativeFunctionBase {
public:
 using Body=std::function<bool(int,std::string_view,const RE::BSTSmartPointer<RE::BSScript::Object>&,const RE::BSFixedString&)>;
 Body body;
 explicit ReceiptAckNative(Body fn):NativeFunctionBase("AcceptReceipt1","DAKNativeCrosshair",true,2),body(std::move(fn)){
  _retType=RE::BSScript::TypeInfo(RE::BSScript::TypeInfo::RawType::kBool);
  _descTable.entries[0].second=RE::BSScript::TypeInfo(RE::BSScript::TypeInfo::RawType::kInt);
  _descTable.entries[1].second=RE::BSScript::TypeInfo(RE::BSScript::TypeInfo::RawType::kString);
 }
 bool HasStub()const override{return bool(body);}
 bool MarshallAndDispatch(RE::BSScript::Variable&,RE::BSScript::Internal::VirtualMachine&,std::uint32_t,RE::BSScript::Variable&result,const RE::BSScript::StackFrame&frame)const override{
  // False ACK is a valid negative result. It never means accepted/completed.
  result.SetBool(false);
  try{
   auto ticket=frame.GetStackFrameVariable(0,frame.GetPageForFrame());if(!ticket.IsInt())return true;
   auto token=frame.GetStackFrameVariable(1,frame.GetPageForFrame());if(!token.IsString())return true;
   unsigned depth=0;
   for(auto p=frame.previousFrame;p&&depth++<64;p=p->previousFrame)if(p->owningFunction&&!p->owningFunction->GetIsNative()){
    if(p->self.IsObject()&&p->self.GetObject())result.SetBool(body(ticket.GetSInt(),token.GetString(),p->self.GetObject(),p->owningFunction->GetName()));
    break;
   }
   return true;
  }catch(...){return false;} // failed native call is not an affirmative ACK
 }
};
}
