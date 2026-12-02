#include "ExtendedInterpreter.h"
#include "Interpreter.h"
#include "VMSemantics.h"
#include <bit>
#include <cstdint>
#include <cstring>
#include <string>
namespace {
struct Value{std::uint64_t tag{},payload{};};
using Callback=int(void*,int,const char*,const char*,const Value*,int,Value*);
dak::VMSemantics semantics;
struct Host {
 using Value=::Value;Callback*cb;void*context;int deferPC,badMode;bool badRead{},aborted{};
 bool Aborted()const{return aborted;}
 Value Default(const char*t){if(!_stricmp(t,"bool"))return {5,0};if(!_stricmp(t,"int"))return {3,0};if(!_stricmp(t,"float"))return {4,0};return {};}
 Value Self(){Value out;cb(context,6,nullptr,nullptr,nullptr,0,&out);return out;}
 Value Boolean(bool b){return {5,std::uint64_t(b)};}
 bool Truth(Value v){return semantics.Truth(v);}
 Value Literal(const dak::Operand&a){switch(a.kind){case dak::Kind::Int:return {3,std::uint64_t(std::int64_t(a.index))};case dak::Kind::Float:return {4,std::bit_cast<std::uint32_t>(a.real)};case dak::Kind::Bool:return Boolean(a.index!=0);case dak::Kind::String:return {2,reinterpret_cast<std::uint64_t>(a.text)};default:return {};}}
 bool BeforeInstruction(int pc){
  Value out;Value arg{3,std::uint64_t(pc)};if(!cb(context,9,nullptr,nullptr,&arg,1,&out))return false;
  auto const&ins=dak::program[pc];
  if(ins.opcode==23&&!std::strcmp(ins.args[0].text,"Show"))return false;
  return pc!=deferPC;
 }
 bool ReadField(const char*n,const char*t,Value&out){if(badMode==2&&!_stricmp(n,"LastRef")){out={};badRead=true;return true;}return cb(context,0,n,t,nullptr,0,&out)!=0;}
 bool WriteField(const char*n,const char*t,Value v){Value out;return cb(context,1,n,t,&v,1,&out)!=0;}
 bool Cast(Value v,const char*t,Value&out){return cb(context,2,nullptr,t,&v,1,&out)!=0;}
 bool Compare(int op,Value a,Value b,Value&out){
  if(a.tag!=b.tag){if(op==15&&(!a.tag||!b.tag)){out=Boolean(semantics.None(a)&&semantics.None(b));return true;}return false;}
  int result=semantics.Compare(a,b);out=Boolean(op==15?result==0:op==16?result<0:op==17?result<=0:op==18?result>0:result>=0);return true;
 }
 bool Call(bool isStatic,const char*type,const char*n,Value base,const Value*args,int count,const char*,Value&out){
  Value packed[10]{base};for(int i=0;i<count;++i)packed[i+1]=args[i];
  if(badMode==1&&!std::strcmp(n,"GetBaseObject")){Value ignored;cb(context,4,n,isStatic?type:nullptr,packed,count+1,&ignored);}
  auto status=cb(context,4,n,isStatic?type:nullptr,packed,count+1,&out);aborted=status==2;return status!=0;
 }
 bool GetProperty(Value v,const char*n,Value&out){return cb(context,5,n,nullptr,&v,1,&out)!=0;}
};
}
extern "C" __declspec(dllexport) int Run(Callback*callback,void*context,Value reference,int deferPC,int badMode,int*resumePC,Value*outLocals,int capacity){
 if(!callback||capacity<int(dak::symbols.size()))return -1;
 if(!semantics.truth||!semantics.compare||!semantics.none)return -2;
 Host host{callback,context,deferPC,badMode};dak::Interpreter frame(host);frame.locals[dak::referenceParameter]=reference;
 auto outcome=frame.Run();*resumePC=frame.pc;for(std::size_t i=0;i<frame.locals.size();++i)outLocals[i]=frame.locals[i];return int(outcome);
}
extern "C" __declspec(dllexport) int SetSemantics(void*truth,void*compare,void*none){
 semantics={reinterpret_cast<void*>(0x1234),reinterpret_cast<dak::VMSemantics::TruthFn*>(truth),reinterpret_cast<dak::VMSemantics::CompareFn*>(compare),reinterpret_cast<dak::VMSemantics::NoneFn*>(none)};return truth&&compare&&none;
}
extern "C" __declspec(dllexport) int ExportInstruction(int pc,int*opcode,int*count,int*kinds,int*indices,const char**texts,float*reals){
 if(pc<0||pc>=int(dak::program.size()))return 0;
 auto const&ins=dak::program[pc];*opcode=ins.opcode;*count=ins.count;
 for(int i=0;i<ins.count;++i){kinds[i]=int(ins.args[i].kind);indices[i]=ins.args[i].index;texts[i]=ins.args[i].text;reals[i]=ins.args[i].real;}return 1;
}
extern "C" __declspec(dllexport) int ExportSymbol(int index,const char**name,const char**type,int*role){
 if(index<0||index>=int(dak::symbols.size()))return 0;
 *name=dak::symbols[index].name;*type=dak::symbols[index].type;*role=int(dak::symbols[index].role);return 1;
}

namespace {
struct ExtendedDriverHost:Host {
 bool BeforeExtended(int kind,int pc){Value values[2]{{3,std::uint64_t(pc)},{3,std::uint64_t(kind)}};Value out;return cb(context,9,nullptr,nullptr,values,2,&out)!=0;}
 int Own(Value base,const char*name,int count){int kind=!_stricmp(name,"SetAllPerksState")?4:!_stricmp(name,"SetPerkState")?5:-1;if(kind<0)return -1;Value out;Value args[]{base,{3,std::uint64_t(count)}};return cb(context,10,name,nullptr,args,2,&out)?kind:-2;}
 bool Integer(int op,Value a,Value b,Value&out){Value args[]{a,b};return cb(context,7,op==1?"add":"sub",nullptr,args,2,&out)!=0;}
 bool CreateArray(const char*type,Value size,Value&out){return cb(context,8,"create",type,&size,1,&out)!=0;}
 bool ArraySet(Value array,Value index,Value value){Value args[]{array,index,value},out;return cb(context,8,"set",nullptr,args,3,&out)!=0;}
};
}
namespace {
int EmitExtended(dak::extended::Tree<ExtendedDriverHost>&tree,Callback*callback,void*context){
 Value result=tree.top->result,out;callback(context,13,nullptr,nullptr,&result,1,&out);
 unsigned depth=0;for(auto node=tree.top;node;node=node->parent,++depth){std::vector<Value>values{{3,std::uint64_t(node->kind)},{3,std::uint64_t(node->pc)}};values.insert(values.end(),node->values.begin(),node->values.end());auto label=std::to_string(depth);callback(context,12,dak::extended::definitions[node->kind].name,label.c_str(),values.data(),int(values.size()),&out);}
 return tree.aborted?3:tree.Done()?0:tree.yielded?2:1;
}
}
extern "C" __declspec(dllexport) int RunExtended(Callback*callback,void*context,int kind,const Value*args,int count,unsigned budget){
 if(!callback||kind<0||kind>=7||count!=dak::extended::definitions[kind].parameters||!semantics.truth)return -1;
 ExtendedDriverHost host;host.cb=callback;host.context=context;host.deferPC=-1;host.badMode=0;
 dak::extended::Tree tree(host,kind);for(int i=0;i<count;++i)tree.top->values[i]=args[i];tree.Run(budget);
 return EmitExtended(tree,callback,context);
}
extern "C" __declspec(dllexport) int ContinueExtended(Callback*callback,void*context,const Value*flat,const int*sizes,int levels,unsigned budget){
 if(!callback||levels<1||levels>3||!semantics.truth)return -1;
 ExtendedDriverHost host;host.cb=callback;host.context=context;host.deferPC=-1;host.badMode=0;
 dak::extended::Tree tree(host,0);std::vector<std::shared_ptr<dak::extended::Frame<ExtendedDriverHost>>>frames;int at=0;
 for(int i=0;i<levels;++i){int k=int(flat[at].payload),pc=int(flat[at+1].payload);if(k<0||k>=7||sizes[i]!=int(dak::extended::definitions[k].symbols.size())+2)return -1;auto f=std::make_shared<dak::extended::Frame<ExtendedDriverHost>>(host,k);f->pc=pc;for(int j=0;j<sizes[i]-2;++j)f->values[j]=flat[at+j+2];at+=sizes[i];frames.push_back(f);}
 for(int i=0;i<levels-1;++i)frames[i]->parent=frames[i+1];tree.top=frames[0];tree.Run(budget);return EmitExtended(tree,callback,context);
}
extern "C" __declspec(dllexport) int ExportExtended(int kind,int pc,int*opcode,int*count,int*kinds,int*indices,const char**texts,float*reals){
 if(kind<0||kind>=7||pc<0||pc>=int(dak::extended::definitions[kind].code.size()))return 0;auto&ins=dak::extended::definitions[kind].code[pc];*opcode=ins.opcode;*count=ins.count;
 for(int i=0;i<ins.count;++i){kinds[i]=int(ins.args[i].kind);indices[i]=ins.args[i].index;texts[i]=ins.args[i].text;reals[i]=ins.args[i].real;}return 1;
}
