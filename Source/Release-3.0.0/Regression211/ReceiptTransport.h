#pragma once
#include "FrameTransport.h"
#include "Program.h"
#include <vector>
namespace dak::game {
struct ReceiptPacket final:RE::BSScript::IFunctionArguments {
 std::vector<Value>values;
 explicit ReceiptPacket(std::vector<Value>v):values(std::move(v)){}
 bool operator()(RE::BSScrapArray<Value>&out)const override{
  out.clear();for(auto const&v:values)out.push_back(v);return true;
 }
};
template<class Capture>void EnsureReceiptPacket(std::shared_ptr<ReceiptPacket>&packet,Capture capture){
 if(!packet)packet=capture(); // failed capture leaves null; no partial cache
}
inline std::vector<Value> ReceiptPrefix(int ticket,std::string_view token){
 std::vector<Value>values;Value id;id.SetSInt(ticket);values.push_back(id);
 Value key;key.SetString(token);values.push_back(std::move(key));return values;
}
template<class Transport,class Node>
std::shared_ptr<ReceiptPacket> CaptureExtendedReceipt(int ticket,std::string_view token,Transport&transport,const Node&node,bool done,bool yielded){
 if(!transport)throw std::runtime_error("Frame1 transport temporarily unavailable");
 auto values=ReceiptPrefix(ticket,token);Value frame;
 frame.SetObject(transport.Capture(node,done,yielded),transport.frameType->GetRawType());values.push_back(std::move(frame));
 return std::make_shared<ReceiptPacket>(std::move(values));
}
template<class Frame>
std::shared_ptr<ReceiptPacket> CaptureCrossReceipt(int ticket,std::string_view token,const Frame&cross){
 auto values=ReceiptPrefix(ticket,token);values.push_back(cross.locals[dak::referenceParameter]);
 Value pc;pc.SetSInt(cross.pc);values.push_back(pc);
 for(auto i:dak::resumeLocalIndices)values.push_back(cross.locals[i]);
 return std::make_shared<ReceiptPacket>(std::move(values));
}
template<class Machine>
bool OfferReceipt(Machine&vm,ObjectPtr subject,int channel,const std::shared_ptr<ReceiptPacket>&packet){
 RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>callback;
 const RE::BSFixedString name(channel==0?"DAKN_ResumeReceipt1":"DAKN_FinishReceipt1");
 return vm.DispatchMethodCall(subject,name,packet.get(),callback);
}
}
