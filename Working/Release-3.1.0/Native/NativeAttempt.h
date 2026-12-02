#pragma once
#include <RE/Skyrim.h>
#include <array>
#include <optional>
#include <stdexcept>
namespace dak::game {
struct NativeAttempt {
 enum class Phase {NoEntry,Prepared,EnteredUnknown,Completed,FailedAbort,FailedRetry,Pending,ResultTypeFault};
 Phase phase{Phase::NoEntry};int program{-1},pc{-1};std::uint64_t completedCalls{};
 RE::BSFixedString method;RE::BSTSmartPointer<RE::BSScript::IFunction>function;
 RE::BSScript::Variable receiver,result;std::array<RE::BSScript::Variable,9>args{};
 RE::BSScript::Variable originalReceiver,partialResult;std::array<RE::BSScript::Variable,9>originalArgs{};bool hasInputs{},hasPartial{};
 int count{};std::optional<RE::BSScript::IFunction::CallResult>engineResult;
 int ResultCode()const{return engineResult?int(*engineResult):-1;}
 void Position(int k,int p){program=k;pc=p;phase=Phase::NoEntry;engineResult.reset();hasInputs=false;hasPartial=false;}
 void Snapshot(const char*name,const RE::BSScript::Variable&base,const RE::BSScript::Variable*values,int n){
  if(n<0||n>9)throw std::runtime_error("native operand count refused before entry");
  method=name;originalReceiver=base;count=n;for(int i=0;i<n;++i)originalArgs[i]=values[i];hasInputs=true;
 }
 void Prepare(const char*name,const RE::BSTSmartPointer<RE::BSScript::IFunction>&fn,const RE::BSScript::Variable&base,const RE::BSScript::Variable*values,int n){
  method=name;function=fn;receiver=base;count=n;for(int i=0;i<n;++i)args[i]=values[i];phase=Phase::Prepared;
 }
 void Enter(){phase=Phase::EnteredUnknown;}
 void Return(bool marshal,const RE::BSScript::Variable&value){
  Observe(marshal?RE::BSScript::IFunction::CallResult::kCompleted:RE::BSScript::IFunction::CallResult::kFailedAbort,value);
 }
 void Observe(RE::BSScript::IFunction::CallResult code,const RE::BSScript::Variable&value){
  using C=RE::BSScript::IFunction::CallResult;engineResult=code;
  if(code!=C::kCompleted){partialResult=value;hasPartial=true;}
  if(code==C::kFailedAbort){phase=Phase::FailedAbort;return;}
  if(code==C::kFailedRetry){phase=Phase::FailedRetry;return;}
  if(code==C::kInProgress||code==C::kSetupForVM){phase=Phase::Pending;return;}
  if(code!=C::kCompleted){phase=Phase::EnteredUnknown;return;}
  result=value;phase=Phase::Completed;++completedCalls;
 }
};
inline bool CanonicalNativeResult(const RE::BSScript::TypeInfo&expected,RE::BSScript::Variable&value){
 if(value.GetType()==expected)return true;
 // PackHandle(nullptr) uses raw None. Canonicalization is valid only for an
 // empty raw None and a declared object/array, never a live incompatible value
 // or a differently typed None (Actor.None is not ObjectReference.None).
 if(value.GetType().GetRawType()==RE::BSScript::TypeInfo::RawType::kNone&&(expected.IsObject()||expected.IsArray())){
  value=RE::BSScript::Variable(expected);return true;
 }
 return false;
}
}
