#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <cstdio>
#include <intrin.h>
#include "Source/EngineSemantics.h"
#include "VMSemantics.h"
namespace {
struct Value{std::uint64_t type,payload;};
struct Operand{std::uint32_t kind,index;std::uint64_t extra;};
struct Stream{std::uint32_t next;};
struct State{const Value*left{};const Value*right{};Value result{};unsigned writes{},errors{},badContext{};};
thread_local State state;
unsigned char*image{};std::once_flag initialized;
const char emptyText[]="";const char*emptyString=emptyText;
std::uint64_t EmptyHandle(const void*){return 0;}
void*policyVtable[4]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(&EmptyHandle)};
struct Policy{void**vtable=policyVtable;}policy;
[[noreturn]] void Trap(){std::fprintf(stderr,"fixture trap returnOffset=%llx image=%p\n",static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(_ReturnAddress())-reinterpret_cast<std::uintptr_t>(image)),image);std::fflush(stderr);TerminateProcess(GetCurrentProcess(),0xBAD);for(;;){}}
void NoCleanup(void*){}
const char*const*StringValue(const Value*v){return v->payload?reinterpret_cast<const char*const*>(&v->payload):&emptyString;}
const char*const*EmptyString(){return &emptyString;}
bool Decode(Operand*out,Stream*stream,unsigned,unsigned){*out={3,stream->next++,0};return true;}
bool Resolve(void*,const Operand*arg,Value*out){if(arg->index==1)*out=*state.left;else if(arg->index==2)*out=*state.right;else {state.badContext++;return false;}return true;}
void Store(void*,const Operand*arg,const Value*out,std::uint64_t,bool,unsigned){if(arg->index!=0)state.badContext++;state.result=*out;++state.writes;}
void Format(void*,const char*,unsigned,char*buffer,unsigned){*buffer='\0';}
void Error(void*,const char*,unsigned){++state.errors;}
void Commit(std::uint32_t rva,std::size_t size){auto begin=rva&~std::uint32_t(4095);auto end=(rva+size+4095)&~std::size_t(4095);if(!VirtualAlloc(image+begin,end-begin,MEM_COMMIT,PAGE_EXECUTE_READWRITE))Trap();}
void Jump(std::uint32_t rva,void*target){Commit(rva,12);unsigned char stub[12]{0x48,0xB8};std::memcpy(stub+2,&target,8);stub[10]=0xFF;stub[11]=0xE0;std::memcpy(image+rva,stub,12);}
void Setup(){
 image=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x4000000,MEM_RESERVE,PAGE_NOACCESS));if(!image)Trap();
 for(auto&b:dak::fixture::functions){Commit(b.rva,b.size);std::memcpy(image+b.rva,b.bytes,b.size);}
 for(auto&b:dak::fixture::data){Commit(b.rva,b.size);std::memcpy(image+b.rva,b.bytes,b.size);}
 // Variable::GetObject has a Skyrim-specific TLS static-initialization guard.
 // The host test EXE has a different TLS layout. Supply the already initialized
 // zero None sentinel by skipping ONLY that guard/preamble, not the scalar type
 // check or payload selection. Production calls the unmodified live engine.
 std::memset(image+0x1424782,0x90,0x14247a5-0x1424782);

 for(auto target:dak::fixture::bridges){void*address=reinterpret_cast<void*>(&Trap);
  switch(target){case 0x14245f0:address=reinterpret_cast<void*>(&StringValue);break;case 0x1798e0:address=reinterpret_cast<void*>(&EmptyString);break;
   case 0x14259f0:address=reinterpret_cast<void*>(&NoCleanup);break;case 0x1436390:address=reinterpret_cast<void*>(&Decode);break;case 0x14694b0:address=reinterpret_cast<void*>(&Resolve);break;
   case 0x14685b0:address=reinterpret_cast<void*>(&Store);break;case 0x142eb00:address=reinterpret_cast<void*>(&Format);break;case 0x142dd80:address=reinterpret_cast<void*>(&Error);break;
  }Jump(target,address);
 }
 *reinterpret_cast<void**>(image+dak::fixture::policyPointer)=&policy;
 *reinterpret_cast<void**>(image+0x174f4b8)=reinterpret_cast<void*>(&GetCurrentThreadId);
 *reinterpret_cast<void**>(image+0x174f4c0)=reinterpret_cast<void*>(&Sleep);
 *reinterpret_cast<void**>(image+0x1750148)=reinterpret_cast<void*>(&_stricmp);
 FlushInstructionCache(GetCurrentProcess(),image,0x4000000);
}
}
extern "C" __declspec(dllexport) void* GetFunction(int which){std::call_once(initialized,Setup);if(which<0||which>3)return nullptr;return image+dak::fixture::functions[which].rva;}
extern "C" __declspec(dllexport) unsigned EpsilonBits(){return dak::fixture::epsilonBits;}
extern "C" __declspec(dllexport) int RunEqualOpcode(const Value*left,const Value*right,Value*out,unsigned*writes,unsigned*errors){
 std::call_once(initialized,Setup);state={left,right};Stream stream{};
 struct Tasklet{void*virtualTable{};std::uint64_t referenceCount{};void*stack{};void*vm{};void*logger{};unsigned char rest[0x50-0x28]{};}context;
 context.stack=&state;context.vm=&state;context.logger=&state;
 using Fn=void(void*,Stream*);reinterpret_cast<Fn*>(image+0x1465e50)(&context,&stream);
 *out=state.result;*writes=state.writes;*errors=state.errors;return int(state.badContext);
}
