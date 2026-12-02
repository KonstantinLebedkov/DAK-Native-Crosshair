#include <Windows.h>
#include <MinHook.h>
#include "ReaderHook.h"
#include <array>
#include <fstream>
#include <cstring>
#include <iostream>
#include <stdexcept>
void check(bool v){if(!v)throw std::runtime_error("reader hook ABI/chain failure");}
dak::ExecutionDomain domain;
bool Add(void*t,void*r,void**p){return MH_CreateHook(t,r,p)==MH_OK&&MH_EnableHook(t)==MH_OK;}
int originals{},others{};bool succeeds=true;float budgetSeen{};
struct Name{const char*value;};struct Value{std::uint64_t a,b;};struct Box{std::uint64_t a;};
void*subject=reinterpret_cast<void*>(0x123456789abcULL);Name name{"DAK"};Box object{};Value output{};
using Budget=dak::ReaderHook<void(void*,float),1>;
__declspec(noinline) void Update(void*v,float budget){check(v==subject&&domain.ReadingHere());budgetSeen=budget;++originals;}
using Execute=dak::ReaderHook<void(void*),2>;
__declspec(noinline) void Tasklet(void*v){check(v==subject&&domain.ReadingHere());++originals;}
using Init=dak::ReaderHook<bool(void*,Box&,void*,bool),3>;
__declspec(noinline) bool Initialize(void*v,Box&o,void*p,bool b){check(v==subject&&&o==&object&&p==&output&&b&&domain.ReadingHere());o.a=0xfedcba9876543210ULL;++originals;return succeeds;}
using Bind=dak::ReaderHook<void(void*,Box&,std::uint64_t,bool),4>;
__declspec(noinline) void Binding(void*v,Box&o,std::uint64_t h,bool conditional){check(v==subject&&&o==&object&&h==0xfedcba9876543210ULL&&conditional&&domain.ReadingHere());++originals;}
using Var1=dak::ReaderHook<bool(const void*,const Box&,std::uint32_t,Value&),5>;
__declspec(noinline) bool Variable1(const void*v,const Box&o,std::uint32_t i,Value&out){check(v==subject&&&o==&object&&i==0x76543210&&&out==&output&&domain.ReadingHere());out.a=0x1111222233334444ULL;++originals;return succeeds;}
using Var2=dak::ReaderHook<bool(const void*,std::uint64_t,const Name&,std::int32_t,Value&),6>;
__declspec(noinline) bool Variable2(const void*v,std::uint64_t h,const Name&n,std::int32_t i,Value&out){check(v==subject&&h==0xfedcba9876543210ULL&&&n==&name&&i==-37&&&out==&output&&domain.ReadingHere());out.b=0x8877665544332211ULL;++originals;return succeeds;}
using Create=dak::ReaderHook<bool(void*,const Name&,std::uint32_t,Box&),7>;
__declspec(noinline) bool Creation(void*v,const Name&n,std::uint32_t i,Box&o){check(v==subject&&&n==&name&&i==17&&&o==&object&&domain.ReadingHere());++originals;return succeeds;}
using Save=dak::ReaderHook<bool(void*,void*,void*,bool),8>;
__declspec(noinline) bool Saving(void*v,void*s,void*r,bool reset){check(v==subject&&s==&object&&r==&output&&reset&&domain.ReadingHere());++originals;return succeeds;}
using Load=dak::ReaderHook<bool(void*,void*,void*,bool*,bool*),9>;
__declspec(noinline) bool Loading(void*v,void*s,void*r,bool*status,bool*invalid){check(v==subject&&s==&object&&r==&output&&status&&invalid&&status!=invalid&&domain.ReadingHere());*status=!succeeds;*invalid=succeeds;++originals;return succeeds;}

using LoadFn=bool(void*,void*,void*,bool*,bool*);LoadFn*otherLoad{};
bool OtherLoad(void*v,void*s,void*r,bool*a,bool*b){++others;return otherLoad(v,s,r,a,b);}
template<class H,class F>void install(F f){check(H::Install(domain,reinterpret_cast<void*>(f),Add));}
template<class F>void remove(F f){check(MH_DisableHook(reinterpret_cast<void*>(f))==MH_OK);check(MH_RemoveHook(reinterpret_cast<void*>(f))==MH_OK);}
int main(int argc,char**argv){try{
 check(argc>=3);check(MH_Initialize()==MH_OK);
 // Actual engine prologues are decoded/relocated/restored. Their game bodies
 // are never executed outside Skyrim. Forwarding is tested with live fixtures.
 for(int i=2;i<argc;++i){std::ifstream in(argv[i],std::ios::binary);std::array<unsigned char,64>bytes{};in.read(reinterpret_cast<char*>(bytes.data()),64);check(in.gcount()==64);void*p=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);check(p);std::memcpy(p,bytes.data(),64);void*prior{};check(MH_CreateHook(p,reinterpret_cast<void*>(&OtherLoad),&prior)==MH_OK);check(MH_EnableHook(p)==MH_OK);check(MH_DisableHook(p)==MH_OK);check(MH_RemoveHook(p)==MH_OK);check(!std::memcmp(p,bytes.data(),64));VirtualFree(p,0,MEM_RELEASE);}
 install<Budget>(&Update);install<Execute>(&Tasklet);install<Init>(&Initialize);install<Bind>(&Binding);install<Var1>(&Variable1);install<Var2>(&Variable2);install<Create>(&Creation);install<Save>(&Saving);install<Load>(&Loading);
 for(bool result:{false,true}){succeeds=result;
  decltype(&Update) volatile update=&Update;update(subject,1.25f);check(budgetSeen==1.25f);
  decltype(&Tasklet) volatile tasklet=&Tasklet;tasklet(subject);
  decltype(&Initialize) volatile init=&Initialize;check(init(subject,object,&output,true)==result&&object.a==0xfedcba9876543210ULL);
  decltype(&Binding) volatile bind=&Binding;bind(subject,object,0xfedcba9876543210ULL,true);
  decltype(&Variable1) volatile var1=&Variable1;check(var1(subject,object,0x76543210,output)==result&&output.a==0x1111222233334444ULL);
  decltype(&Variable2) volatile var2=&Variable2;check(var2(subject,0xfedcba9876543210ULL,name,-37,output)==result&&output.b==0x8877665544332211ULL);
  decltype(&Creation) volatile create=&Creation;check(create(subject,name,17,object)==result);
  decltype(&Saving) volatile save=&Saving;check(save(subject,&object,&output,true)==result);
  bool status=false,invalid=true;decltype(&Loading) volatile load=&Loading;check(load(subject,&object,&output,&status,&invalid)==result&&status==!result&&invalid==result);
  check(!domain.ReadingHere());
 }
 remove(&Update);remove(&Tasklet);remove(&Initialize);remove(&Binding);remove(&Variable1);remove(&Variable2);remove(&Creation);remove(&Saving);remove(&Loading);
 auto module=LoadLibraryA(argv[1]);check(module);using Install=int(*)(void*,void*,void**);using Remove=int(*)(void*);
 auto independent=reinterpret_cast<Install>(GetProcAddress(module,"Install"));auto independentRemove=reinterpret_cast<Remove>(GetProcAddress(module,"Remove"));check(independent&&independentRemove);
 for(bool first:{false,true}){
  void*target=reinterpret_cast<void*>(&Loading);
  if(first){check(independent(target,reinterpret_cast<void*>(&OtherLoad),reinterpret_cast<void**>(&otherLoad))==0);install<Load>(&Loading);}
  else {install<Load>(&Loading);check(independent(target,reinterpret_cast<void*>(&OtherLoad),reinterpret_cast<void**>(&otherLoad))==0);}
  succeeds=true;bool a=true,b=false;auto count=originals,seen=others;decltype(&Loading) volatile load=&Loading;
  check(load(subject,&object,&output,&a,&b)&&!a&&b&&originals==count+1&&others==seen+1);
  if(first){remove(&Loading);check(independentRemove(target)==0);}else{check(independentRemove(target)==0);remove(&Loading);}
 }
 std::cout<<"PASS actual production ReaderHook: tasklet + XMM1 budget + binding/init/property-style refs + 64-bit handles + 5-arg load/4-arg save; independent MinHook DLL chain both orders; "<<argc-2<<" actual engine prologues relocated\n";return 0;
}catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
