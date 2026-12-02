#pragma once
#include "GameHost.h"
#include "ExtendedInterpreter.h"
#include <bit>
namespace dak::game {
struct ExtendedHost:Host {
 using Host::Host;
 bool BeforeExtended(int kind,int pc){if(attempt)attempt->Position(kind,pc);if(!Alive()){reason="world changed";return false;}return true;}
 bool Integer(int op,const Value&a,const Value&b,Value&out){if(!a.IsInt()||!b.IsInt())return false;auto x=std::bit_cast<std::uint32_t>(a.GetSInt()),y=std::bit_cast<std::uint32_t>(b.GetSInt());out.SetSInt(std::bit_cast<std::int32_t>(op==1?x+y:x-y));return true;}
 bool CreateArray(const char*typeName,const Value&size,Value&out){
  if(!Owner()||!size.IsInt()||size.GetSInt()<0||size.GetSInt()>128)return false;
  if(!NameIs(typeName,"ObjectReference[]"))return false;auto type=FindType("ObjectReference");if(!type)return false;
  RE::BSTSmartPointer<RE::BSScript::Array>array;
  if(!vm->CreateArray1(RE::BSScript::TypeInfo(type->GetRawType()),size.GetSInt(),array)||!array){failedNative=true;return true;}
  out.SetArray(std::move(array));return true;
 }
 bool ArraySet(Value&array,const Value&index,Value value){
  if(!array.IsArray()||!index.IsInt())return false;auto data=array.GetArray();if(!data||index.GetSInt()<0||std::uint32_t(index.GetSInt())>=data->size())return false;
  // This array is invocation-owned until return; no shared/published array is
  // mutated. Original program only writes its freshly created local array.
  (*data)[index.GetSInt()]=std::move(value);return true;
 }
 int Own(const Value&base,const char*name,int count){
  int kind=NameIs(name,"SetAllPerksState")?4:NameIs(name,"SetPerkState")?5:-1;if(kind<0)return -1;
  if(!base.IsObject()||base.GetObject()!=subject)return -2;
  ExecutionDomain::TryWrite access(runtime.domain,vmOwnedAccess);if(!access||!Alive()){reason="own method state snapshot busy";return -2;}auto type=subject->GetTypeInfo();
  for(auto current=type;current;current=current->GetParent()){auto states=current->GetNamedStateIter();for(std::uint32_t i=0;i<current->GetNumNamedStates();++i)if(states[i].name==subject->currentState&&dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&states[i],[&](auto*f){return NameIs(f->GetName(),name);})){reason="own named-state override";return -2;}}
  auto funcs=type->GetMemberFuncIter();for(std::uint32_t i=0;i<type->GetNumMemberFuncs();++i)if(auto f=funcs[i].func;f&&NameIs(f->GetName(),name)){
   if(f->GetIsNative()||f->GetIsStatic()||!Named(f->GetReturnType(),"None")||f->GetParamCount()!=std::uint32_t(count))return -2;
   for(int j=0;j<count;++j){RE::BSFixedString key;RE::BSScript::TypeInfo t;f->GetParam(j,key,t);if(!Named(t,j==0?"Perk":"String"))return -2;}return kind;
  }return -2;
 }
};
}
