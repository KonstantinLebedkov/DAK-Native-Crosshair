#pragma once
#include "ExtendedPrograms.h"
#include "TimeSlice.h"
#include <vector>
#include <memory>
namespace dak::extended {
enum class Step {More,Complete,VM,Child,Abort};
template<class Host>struct Frame {
 using Value=typename Host::Value;
 int kind{},pc{};std::vector<Value>values;Value result{};std::shared_ptr<Frame>parent;
 int childKind{};std::vector<Value>childArgs;
 explicit Frame(Host&h,int k):kind(k),values(definitions[k].symbols.size()){
  auto&d=definitions[k];for(std::size_t i=0;i<values.size();++i)if(d.symbols[i].role==Role::Local||d.symbols[i].role==Role::Parameter)values[i]=h.Default(d.symbols[i].type);
 }
 bool Read(Host&h,const Operand&a,Value&out){auto&d=definitions[kind];
  if(a.kind!=Kind::Symbol){if(a.kind==Kind::Name)return false;out=h.Literal(a);return true;}
  auto&s=d.symbols[a.index];if(s.role==Role::Field)return h.ReadField(s.name,s.type,out);if(s.role==Role::Self){out=h.Self();return true;}out=values[a.index];return true;
 }
 bool Write(Host&h,const Operand&a,Value value){auto&d=definitions[kind];if(a.kind!=Kind::Symbol)return false;auto&s=d.symbols[a.index];if(s.role==Role::Self)return false;if(s.role==Role::Field)return h.WriteField(s.name,s.type,std::move(value));values[a.index]=std::move(value);return true;}
 Step Next(Host&h){auto&d=definitions[kind];if(pc==int(d.code.size()))return Step::Complete;if(pc<0||pc>int(d.code.size())||!h.BeforeExtended(kind,pc))return Step::VM;
  auto&ins=d.code[pc];auto&a=ins.args;int next=pc+1;Value x,y,r;
  switch(ins.opcode){
   case 0:break;
   case 13:if(!Read(h,a[1],x)||!Write(h,a[0],std::move(x)))return Step::VM;break;
   case 14:if(!Read(h,a[1],x)||!h.Cast(x,d.symbols[a[0].index].type,r)||!Write(h,a[0],std::move(r)))return Step::VM;break;
   case 10:if(!Read(h,a[1],x)||!Write(h,a[0],h.Boolean(!h.Truth(x))))return Step::VM;break;
   case 1:case 3:if(!Read(h,a[1],x)||!Read(h,a[2],y)||!h.Integer(ins.opcode,x,y,r)||!Write(h,a[0],std::move(r)))return Step::VM;break;
   case 15:case 16:case 17:case 18:case 19:if(!Read(h,a[1],x)||!Read(h,a[2],y)||!h.Compare(ins.opcode,x,y,r)||!Write(h,a[0],std::move(r)))return Step::VM;break;
   case 20:next=pc+a[0].index;break;
   case 21:case 22:if(!Read(h,a[0],x))return Step::VM;if(h.Truth(x)==(ins.opcode==21))next=pc+a[1].index;break;
   case 28:if(!Read(h,a[1],x)||!h.GetProperty(x,a[0].text,r)||!Write(h,a[2],std::move(r)))return Step::VM;break;
   case 30:if(!Read(h,a[1],x)||!h.CreateArray(d.symbols[a[0].index].type,x,r))return Step::VM;if(h.Aborted())return Step::Abort;if(!Write(h,a[0],std::move(r)))return Step::VM;break;
   case 33:if(!Read(h,a[0],x)||!Read(h,a[1],y)||!Read(h,a[2],r)||!h.ArraySet(x,y,std::move(r)))return Step::VM;break;
   case 23:case 25:{bool global=ins.opcode==25;if(!global&&!Read(h,a[1],x))return Step::VM;
    std::vector<Value>args(ins.count-3);for(std::size_t i=0;i<args.size();++i)if(!Read(h,a[i+3],args[i]))return Step::VM;
    if(a[2].kind!=Kind::Symbol||d.symbols[a[2].index].role!=Role::Local)return Step::VM;
    const char*name=global?a[1].text:a[0].text;int own=!global?h.Own(x,name,int(args.size())):-1;
    if(own==-2)return Step::VM;
    if(own>=0){childKind=own;childArgs=std::move(args);return Step::Child;}
    if(!h.Call(global,global?a[0].text:nullptr,name,x,args.data(),int(args.size()),d.symbols[a[2].index].type,r))return Step::VM;
    if(h.Aborted())return Step::Abort;values[a[2].index]=std::move(r);break;
   }
   case 26:if(!Read(h,a[0],result))return Step::VM;pc=int(d.code.size());return Step::Complete;
   default:return Step::VM;
  }pc=next;return Step::More;
 }
};
template<class Host>struct Tree {
 using Node=Frame<Host>;Host&host;std::shared_ptr<Node>top;bool yielded{},aborted{};
 Tree(Host&h,int k):host(h),top(std::make_shared<Node>(h,k)){}
 Tree(Host&h,std::shared_ptr<Node>node):host(h),top(std::move(node)){}
 // Time yield uses the existing protected Frame1 transport outside crosshair.
 void Run(unsigned budget=4096){yielded=false;dak::TimeSlice slice;
  for(unsigned n=0;n<budget;++n){if(n&& !slice.More()){yielded=true;return;}auto state=top->Next(host);
   if(state==Step::More)continue;
   if(state==Step::Child){auto child=std::make_shared<Node>(host,top->childKind);for(std::size_t i=0;i<top->childArgs.size();++i)child->values[i]=top->childArgs[i];child->parent=top;++top->pc;top=std::move(child);continue;}
   if(state==Step::Complete){if(top->parent){top=top->parent;continue;}return;}
   if(state==Step::Abort)aborted=true;return;
  }yielded=true;
 }
 bool Done()const{return top->pc==int(definitions[top->kind].code.size())&&!top->parent;}
};
}
