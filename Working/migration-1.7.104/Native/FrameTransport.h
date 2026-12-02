#pragma once
#include <RE/Skyrim.h>
#undef GetObject
#include "ExtendedInterpreter.h"
#include <string>
#include <string_view>
#include <memory>
#include <stdexcept>
namespace dak::game {
using Value=RE::BSScript::Variable;
using ObjectPtr=RE::BSTSmartPointer<RE::BSScript::Object>;
using Type=RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo>;
inline bool FrameNameEqual(std::string_view a,std::string_view b){
 if(a.size()!=b.size())return false;
 for(std::size_t i=0;i<a.size();++i){auto x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return false;}return true;
}
inline Value* FramePrivateSlot(const ObjectPtr&object,const std::string&name){
 return object?object->GetVariable(RE::BSFixedString("::"+name+"_var")):nullptr;
}
template<class Host,class Machine>struct FrameTransport {
 using ExtendedNode=dak::extended::Frame<Host>;
 Machine*vm;Type frameType;
 explicit FrameTransport(Machine*v):vm(v){vm->GetScriptObjectType1("DAKN_Frame1",frameType);}
 explicit operator bool()const{return bool(frameType);}
 ObjectPtr New()const{ObjectPtr out;if(!vm->CreateObject2("DAKN_Frame1",out)||!out)return {};return out;}
 void Put(const ObjectPtr&o,const std::string&key,const Value&v)const{
  auto field=FramePrivateSlot(o,key);if(!field)throw std::runtime_error("missing typed frame field: "+key);
  RE::BSScript::TypeInfo expected;bool found=false;auto props=frameType->GetPropertyIter();for(std::uint32_t i=0;i<frameType->GetNumProperties();++i)if(props[i].name==std::string_view(key)){expected=props[i].info.type;found=true;break;}
  if(!found)throw std::runtime_error("frame field declaration missing: "+key);
  if(v.GetType().GetRawType()==RE::BSScript::TypeInfo::RawType::kNone){
   // Canonical declared typed None. Never retag a live incompatible object.
   *field=Value(expected);
  }else {if(v.GetType()!=expected)throw std::runtime_error("typed continuation local mismatch: "+key);*field=v;}
 }
 void Int(const ObjectPtr&o,const char*key,int n)const{Value value;value.SetSInt(n);Put(o,key,value);}
 void Bool(const ObjectPtr&o,const char*key,bool b)const{Value value;value.SetBool(b);Put(o,key,value);}
 ObjectPtr Capture(const std::shared_ptr<ExtendedNode>&node,bool done,bool yielded)const{
  auto out=New();if(!out)throw std::runtime_error("cannot allocate typed VM continuation object");
  Int(out,"Program",node->kind);Int(out,"PC",node->pc);Bool(out,"Done",done);Bool(out,"Yielded",yielded);
  auto&d=dak::extended::definitions[node->kind];
  for(auto i:d.slots)Put(out,"L"+std::to_string(node->kind)+"_"+std::to_string(i),node->values[i]);
  if(done&&node->kind==6)Put(out,"ResultRefs",node->result);
  if(node->parent){Value up;up.SetObject(Capture(node->parent,false,false),frameType->GetRawType());Put(out,"Up",up);}
  return out;
 }
 std::shared_ptr<ExtendedNode>Restore(Host&host,const ObjectPtr&object,unsigned depth=0)const{
  if(!object||!object->GetTypeInfo()||!FrameNameEqual(object->GetTypeInfo()->GetName(),"DAKN_Frame1")||depth>=3)throw std::runtime_error("invalid typed continuation chain");
  auto k=FramePrivateSlot(object,"Program"),pc=FramePrivateSlot(object,"PC");
  if(!k||!k->IsInt()||!pc||!pc->IsInt()||k->GetSInt()<0||k->GetSInt()>=dak::extended::programCount)throw std::runtime_error("invalid continuation program");
  auto out=std::make_shared<ExtendedNode>(host,k->GetSInt());out->pc=pc->GetSInt();
  auto&d=dak::extended::definitions[out->kind];if(out->pc<0||out->pc>int(d.code.size()))throw std::runtime_error("invalid continuation PC");
  for(auto i:d.slots){auto field=FramePrivateSlot(object,"L"+std::to_string(out->kind)+"_"+std::to_string(i));if(!field)throw std::runtime_error("missing continuation local");out->values[i]=*field;}
  auto up=FramePrivateSlot(object,"Up");if(up&&up->IsObject()&&up->GetObject())out->parent=Restore(host,up->GetObject(),depth+1);
  return out;
 }
};

}
