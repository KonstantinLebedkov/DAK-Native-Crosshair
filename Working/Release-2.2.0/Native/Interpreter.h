#pragma once
#include "Program.h"
#include <array>
#include <utility>
namespace dak {
enum class Outcome { Complete, ResumeVM, NativeAborted };
// This is the native production path, not a second handwritten handler.
// A continuation starts at the exact unexecuted instruction, with actual locals.
template<class Host>struct Interpreter {
 using Value=typename Host::Value;
 Host&host;std::array<Value,symbols.size()> locals{};int pc=0;
 explicit Interpreter(Host&h):host(h){for(std::size_t i=0;i<symbols.size();++i)if(symbols[i].role==Role::Local||symbols[i].role==Role::Parameter)locals[i]=host.Default(symbols[i].type);}
 bool Read(const Operand&a,Value&out){
  if(a.kind!=Kind::Symbol){out=host.Literal(a);return a.kind!=Kind::Name;}
  auto&s=symbols[a.index];
  if(s.role==Role::Field)return host.ReadField(s.name,s.type,out);
  if(s.role==Role::Self){out=host.Self();return true;}
  out=locals[a.index];return true;
 }
 bool Write(const Operand&a,Value value){
  if(a.kind!=Kind::Symbol)return false;
  auto&s=symbols[a.index];
  if(s.role==Role::Field)return host.WriteField(s.name,s.type,std::move(value));
  if(s.role==Role::Self)return false;
  locals[a.index]=std::move(value);return true;
 }
 Outcome Run(){
  for(unsigned steps=0;steps<256&&pc>=0&&pc<int(program.size());++steps){
   if(!host.BeforeInstruction(pc))return Outcome::ResumeVM;
   auto const&ins=program[pc];auto const&a=ins.args;int next=pc+1;Value x,y,result;
   switch(ins.opcode){
    case 0:break;
    case 13:if(!Read(a[1],x)||!Write(a[0],std::move(x)))return Outcome::ResumeVM;break;
    case 14:if(!Read(a[1],x)||!host.Cast(x,symbols[a[0].index].type,result)||!Write(a[0],std::move(result)))return Outcome::ResumeVM;break;
    case 10:if(!Read(a[1],x))return Outcome::ResumeVM;result=host.Boolean(!host.Truth(x));if(!Write(a[0],std::move(result)))return Outcome::ResumeVM;break;
    case 15:case 18:
     if(!Read(a[1],x)||!Read(a[2],y)||!host.Compare(ins.opcode,x,y,result)||!Write(a[0],std::move(result)))return Outcome::ResumeVM;break;
    case 20:next=pc+a[0].index;break;
    case 21:case 22:if(!Read(a[0],x))return Outcome::ResumeVM;if(host.Truth(x)==(ins.opcode==21))next=pc+a[1].index;break;
    case 23:case 25:{
     const bool isStatic=ins.opcode==25;
     if(!isStatic&&!Read(a[1],x))return Outcome::ResumeVM;
     std::array<Value,9> args{};const int n=ins.count-3;
     if(n<0||n>int(args.size()))return Outcome::ResumeVM;
     for(int i=0;i<n;++i)if(!Read(a[i+3],args[i]))return Outcome::ResumeVM;
     // Reject malformed destinations BEFORE attempting any effectful call.
     if(a[2].kind!=Kind::Symbol||symbols[a[2].index].role!=Role::Local)return Outcome::ResumeVM;
     if(!host.Call(isStatic,isStatic?a[0].text:nullptr,isStatic?a[1].text:a[0].text,x,args.data(),n,symbols[a[2].index].type,result))return Outcome::ResumeVM;
     if(host.Aborted())return Outcome::NativeAborted;
     locals[a[2].index]=std::move(result);break;
    }
    case 28:if(!Read(a[1],x)||!host.GetProperty(x,a[0].text,result)||!Write(a[2],std::move(result)))return Outcome::ResumeVM;break;
    case 26:pc=int(program.size());return Outcome::Complete;
    default:return Outcome::ResumeVM;
   }
   pc=next;
  }
  return pc==int(program.size())?Outcome::Complete:Outcome::ResumeVM;
 }
};
}
