#pragma once
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <array>
#include <atomic>
#include <span>
#include <string_view>
#include "ExecutionDomain.h"
#include "FieldAccess.h"
#include "VMSemantics.h"
#include "NamedStateLayout.h"
#include "LiteralGetter.h"
#include "NativeCall.h"
#include "NativeAttempt.h"
#include "Interpreter.h"
#undef GetObject
namespace dak::game {
using VM=RE::BSScript::Internal::VirtualMachine;
using Value=RE::BSScript::Variable;
using ObjectPtr=RE::BSTSmartPointer<RE::BSScript::Object>;
using Type=RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo>;
using Function=RE::BSTSmartPointer<RE::BSScript::IFunction>;
struct Method {Type type;Function function;explicit operator bool()const{return type&&function;}};
inline bool NameIs(std::string_view a,std::string_view b){if(a.size()!=b.size())return false;for(std::size_t i=0;i<a.size();++i){auto x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return false;}return true;}
inline bool Owner(){auto main=RE::Main::GetSingleton();return main&&dak::OwnerThread(main->threadID,GetCurrentThreadId());}
inline bool Empty(const Value&v){return v.GetType().GetRawType()==RE::BSScript::TypeInfo::RawType::kNone||((v.IsObject()||v.IsNoneObject())&&!v.GetObject());}
inline bool Named(const RE::BSScript::TypeInfo&t,std::string_view name){
 if(NameIs(name,"none"))return t.GetRawType()==RE::BSScript::TypeInfo::RawType::kNone;
 if(NameIs(name,"bool"))return t.IsBool();if(NameIs(name,"int"))return t.IsInt();if(NameIs(name,"float"))return t.IsFloat();if(NameIs(name,"string"))return t.IsString();
 return t.IsObject()&&t.GetTypeInfo()&&NameIs(t.GetTypeInfo()->GetName(),name);
}
struct Runtime {
 ExecutionDomain domain;std::atomic_bool ready{},loading{true};std::atomic_uint64_t epoch{1};std::atomic_uint32_t lifecycle{};
 std::atomic_uint64_t allCrosshair{},dakIngress{},nativeComplete{},vmResume{},originalDAK{},getBaseCalls{},nativeFailures{},propertyDefers{},fieldDefers{},wrongOwner{},unresolved{},dispatchFailures{};
};
inline RE::TESObjectREFR*(*liveLastRef)(){};
inline void(*liveFieldChanged)(ObjectPtr){};
struct Host {
 using Value=dak::game::Value;
 Runtime&runtime;VM*vm;ObjectPtr subject;std::uint64_t epoch;
 bool vmOwnedAccess{};bool failedNative{};std::uint64_t baseCalls{};std::uint32_t nativeContext{};const char*reason="unspecified";
 NativeAttempt*attempt{};
 Host(Runtime&r,VM*v,ObjectPtr object,std::uint64_t e):runtime(r),vm(v),subject(std::move(object)),epoch(e){}
 bool Aborted()const{return failedNative;}
 VMSemantics Semantics()const{
  static REL::Relocation<VMSemantics::TruthFn*>truth{REL::ID(105219)};
  static REL::Relocation<VMSemantics::CompareFn*>compare{REL::ID(105220)};
  static REL::Relocation<VMSemantics::NoneFn*>none{REL::ID(105228)};
  static_assert(offsetof(RE::BSScript::Internal::CodeTasklet,vm)==offsetof(VMSemantics::Context,vm));
  return {vm,truth.get(),compare.get(),none.get()};
 }
 bool Alive()const{return runtime.ready&&!runtime.loading&&!runtime.lifecycle&&runtime.epoch==epoch;}
 bool BeforeInstruction(int pc){
  if(attempt)attempt->Position(-1,pc);
  if(!Alive()){reason="lifecycle changed";return false;}
  auto const&ins=program[pc];
  if(ins.opcode==23&&NameIs(ins.args[0].text,"Show")){reason="Message.Show owns a latent VM continuation";return false;}
  return true;
 }
 Type FindType(const char*name){Type type;vm->GetScriptObjectType1(name,type);return type;}
 Value Default(const char*name){
  using Raw=RE::BSScript::TypeInfo::RawType;
  if(NameIs(name,"None"))return {};
  if(NameIs(name,"Bool"))return Value(RE::BSScript::TypeInfo(Raw::kBool));
  if(NameIs(name,"Int"))return Value(RE::BSScript::TypeInfo(Raw::kInt));
  if(NameIs(name,"Float"))return Value(RE::BSScript::TypeInfo(Raw::kFloat));
  if(NameIs(name,"String"))return Value(RE::BSScript::TypeInfo(Raw::kString));
  // Object locals begin empty. They are typed on their original CAST/assignment
  // or by the actual VM continuation binder; no ephemeral raw type root lives
  // in an otherwise unused local across operations.
  return {};
 }
 Value Boolean(bool value){Value out;out.SetBool(value);return out;}
 Value Self(){Value out;out.SetObject(subject);return out;}
 Value Literal(const Operand&a){
  Value out;switch(a.kind){case Kind::None:break;case Kind::Int:out.SetSInt(a.index);break;case Kind::Float:out.SetFloat(a.real);break;case Kind::Bool:out.SetBool(a.index!=0);break;case Kind::String:out.SetString(a.text);break;default:throw std::runtime_error("not a value literal");}return out;
 }
 bool Truth(const Value&v){
  return Semantics().Truth(v);
 }
 bool ReadField(const char*name,const char*,Value&out){
  if(NameIs(name,"LastRef")&&liveLastRef){out.Pack(liveLastRef());return true;}
  // Intern the name and retain the subject BEFORE entering the tiny variable
  // access region. No native marshaller or VM API is called while it is held.
  RE::BSFixedString key(name);
  bool ok=dak::ReadField(runtime.domain,[&]{return Alive()&&subject->IsConstructed()&&subject->IsInitialized()&&subject->IsValid();},[&]{return subject->GetVariable(key);},out,vmOwnedAccess);
  if(!ok){++runtime.fieldDefers;reason="field snapshot busy, absent or world changed";}
  return ok;
 }
 bool WriteField(const char*name,const char*,Value value){
  RE::BSFixedString key(name);
  bool ok=dak::WriteField(runtime.domain,[&]{return Alive()&&subject->IsConstructed()&&subject->IsInitialized()&&subject->IsValid();},[&]{return subject->GetVariable(key);},std::move(value),vmOwnedAccess);
  if(!ok){++runtime.fieldDefers;reason="field write busy, absent or world changed";}else if(liveFieldChanged)liveFieldChanged(subject);
  return ok;
 }
 bool Cast(const Value&value,const char*name,Value&out){
  if(runtime.domain.WritingHere())throw std::runtime_error("native conversion under field barrier");
  if(NameIs(name,"Bool")){out=Boolean(Truth(value));return true;}
  if(NameIs(name,"Int")){
   if(value.IsBool()){out.SetSInt(value.GetBool()?1:0);return true;}
   if(value.IsInt()){out=value;return true;}return false;
  }
  if(NameIs(name,"Float")){
   if(value.IsInt()){out.SetFloat(float(value.GetSInt()));return true;}
   if(value.IsBool()){out.SetFloat(value.GetBool()?1.0f:0.0f);return true;}
   if(value.IsFloat()){out=value;return true;}return false;
  }
  if(NameIs(name,"None")){out.SetNone();return Empty(value);}
  auto type=FindType(name);if(!type){reason="cast type unavailable";return false;}
  if(!Empty(value)&&!value.IsObject()){reason="unexpected original cast operand";return false;}
  out=Value(RE::BSScript::TypeInfo(type->GetRawType()));if(Empty(value))return true;
  if(value.GetType().GetRawType()==type->GetRawType()){out=value;return true;}
  auto source=value.GetObject();ObjectPtr result;
  if(vm->CastObject(source,type,result)&&result)out.SetObject(std::move(result),type->GetRawType());
  // An unavailable script cast is a typed None, exactly as the original CAST.
  return true;
 }
 bool Compare(int op,const Value&a,const Value&b,Value&out){
  auto semantics=Semantics();
  if(a.GetType()!=b.GetType()){
   using Raw=RE::BSScript::TypeInfo::RawType;
   if(op==15&&(a.GetType().GetRawType()==Raw::kNone||b.GetType().GetRawType()==Raw::kNone)){out=Boolean(semantics.None(a)&&semantics.None(b));return true;}
   reason="preserve original VM comparison type error";return false;
  }
  const int comparison=semantics.Compare(a,b);
  out=Boolean(op==15?comparison==0:op==16?comparison<0:op==17?comparison<=0:op==18?comparison>0:comparison>=0);return true;
 }
 Method Resolve(const char*className,const char*name,bool isStatic,int count){
  auto type=FindType(className);if(!type)return {};
  RE::BSSpinLockGuard lock(vm->typeInfoLock);
  for(auto current=type.get();current;current=current->GetParent()){
   auto functions=current->GetMemberFuncIter();
   for(std::uint32_t i=0;i<current->GetNumMemberFuncs();++i){auto f=functions[i].func;
    if(!f||!NameIs(f->GetName(),name))continue;
    if(!f->GetIsNative()||f->GetIsStatic()!=isStatic||f->GetParamCount()!=std::uint32_t(count))return {};
    auto native=static_cast<RE::BSScript::NF_util::NativeFunctionBase*>(f.get());
    if(native->GetIsLatent()||!native->HasStub())return {};
    Type owner(current);return {owner,f};
   }
   if(isStatic){
    auto globals=current->GetGlobalFuncIter();
    for(std::uint32_t i=0;i<current->GetNumGlobalFuncs();++i){auto f=globals[i].func;
     if(!f||!NameIs(f->GetName(),name))continue;
     if(!f->GetIsNative()||!f->GetIsStatic()||f->GetParamCount()!=std::uint32_t(count))return {};
     auto native=static_cast<RE::BSScript::NF_util::NativeFunctionBase*>(f.get());
     if(native->GetIsLatent()||!native->HasStub())return {};
     Type owner(current);return {owner,f};
    }
   }
  }
  return {};
 }
 bool Call(bool isStatic,const char*className,const char*name,const Value&base,const Value*args,int count,const char*returnType,Value&out){
  if(NameIs(name,"RegisterforCrosshairRef")){reason="removed crosshair registration instruction";return false;}
  if(attempt)attempt->Snapshot(name,base,args,count);
  if(!Owner()||runtime.domain.WritingHere()){reason="native call is not outside the owner field barrier";return false;}
  ObjectPtr receiver;
  if(!isStatic){
   if(!base.IsObject()||!(receiver=base.GetObject())){reason="None native receiver; preserve original VM error";return false;}
   auto policy=vm->GetObjectHandlePolicy();if(!policy||!policy->IsHandleObjectAvailable(receiver->GetHandle())){reason="unavailable native receiver; preserve VM error";return false;}
   Type type;RE::BSFixedString state;
   {ExecutionDomain::TryWrite access(runtime.domain,vmOwnedAccess);if(!access||!Alive()){reason="native method state snapshot busy";return false;}type.reset(receiver->GetTypeInfo());state=receiver->currentState;}
   if(!type)return false;
   {RE::BSSpinLockGuard metadata(vm->typeInfoLock);
   for(auto current=type.get();current;current=current->GetParent()){auto states=current->GetNamedStateIter();for(std::uint32_t i=0;i<current->GetNumNamedStates();++i)if(states[i].name==state&&dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&states[i],[&](auto*f){return NameIs(f->GetName(),name);})){reason="effective named-state native method requires VM";return false;}}}
   className=type->GetName();
  }
  auto method=Resolve(className,name,isStatic,count);if(!method){reason="registered non-latent native interface unavailable";return false;}
  if(!Named(method.function->GetReturnType(),returnType)){reason="native result interface does not match original call";return false;}
  std::array<Value,9>parameters{};
  for(int i=0;i<count;++i){RE::BSFixedString parameterName;RE::BSScript::TypeInfo type;method.function->GetParam(i,parameterName,type);
   if(type.IsObject()){if(!Cast(args[i],type.GetTypeInfo()->GetName(),parameters[i]))return false;}
   else {if(args[i].GetType()!=type){reason="native parameter type mismatch";return false;}parameters[i]=args[i];}
  }
  out=Value(method.function->GetReturnType());
  if(attempt)attempt->Prepare(name,method.function,base,parameters.data(),count);
  asfn::NativeCallFrame frame(method.function,method.type,base,std::span<const Value>(parameters.data(),count),nativeContext);Value self=base;
  if(NameIs(name,"GetBaseObject")){++baseCalls;++runtime.getBaseCalls;}
  // After this point a foreign stub may already have acted. AE NativeFunction
  // Call returns kFailedAbort(4) on false marshalling result (ID104651).
  // Abort this logical handler, without replay or later effects.
  bool ok=false;
  try{if(attempt)attempt->Enter();ok=static_cast<RE::BSScript::NF_util::NativeFunctionBase*>(method.function.get())->MarshallAndDispatch(self,*vm,nativeContext,out,frame.Get());if(attempt)attempt->Return(ok,out);}
  catch(...){failedNative=true;++runtime.nativeFailures;spdlog::error("DAK registered native threw after dispatch began: {}.{}; handler aborted, no replay",className,name);return true;}
  if(ok&&!CanonicalNativeResult(method.function->GetReturnType(),out)){
   if(attempt)attempt->phase=NativeAttempt::Phase::ResultTypeFault;
   failedNative=true;++runtime.nativeFailures;reason="completed native returned incompatible type; retained, not defaulted";return true;
  }
  if(!ok){failedNative=true;++runtime.nativeFailures;spdlog::error("DAK registered native dispatch failed: {}.{}; handler aborted, no replay",className,name);}
  return true;
 }
 bool GetProperty(const Value&base,const char*name,Value&out){
  if(!base.IsObject()){reason="property receiver None; preserve original VM error";return false;}
  auto object=base.GetObject();if(!object){reason="property receiver None; preserve original VM error";return false;}
  RE::BSFixedString key(name);Value snapshot;bool automatic=false,found=false;Function getter;
  {
   ExecutionDomain::TryWrite access(runtime.domain,vmOwnedAccess);
   if(!access||!Alive()||!object->IsConstructed()||!object->IsInitialized()||!object->IsValid()){++runtime.fieldDefers;reason="property snapshot busy";return false;}
   for(auto type=object->GetTypeInfo();type&&!found;type=type->GetParent()){
    auto properties=type->GetPropertyIter();for(std::uint32_t i=0;i<type->GetNumProperties();++i)if(properties[i].name==key){found=true;automatic=properties[i].info.autoVarIndex!=UINT32_MAX&&properties[i].info.permissions.underlying()!=2u;if(!automatic&&properties[i].info.permissions.underlying()!=2u)getter=properties[i].info.getFunction;break;}
   }
   if(automatic)if(auto field=object->GetProperty(key))snapshot=*field;else automatic=false;
  }
  if(!automatic&&getter&&!getter->GetIsNative()&&getter->GetParamCount()==0&&getter->GetReturnType().IsString()){
   static REL::Relocation<std::uintptr_t>scriptTable{RE::VTABLE_BSScript__Internal__ScriptFunction[0]};
   if(*reinterpret_cast<const std::uintptr_t*>(getter.get())==scriptTable.address()){
    auto f=static_cast<RE::BSScript::Internal::ScriptFunction*>(getter.get());
    if(auto literal=dak::LiteralStringGetter(f->instructions.instructions,f->instructions.numInstructionBits)){out.SetString(literal);return true;}
   }
  }
  if(!automatic){++runtime.propertyDefers;reason="custom/missing property getter requires original VM continuation";return false;}
  out=std::move(snapshot);return true;
 }
};
}
