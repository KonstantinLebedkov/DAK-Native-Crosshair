#include <Windows.h>
#include <MinHook.h>
#include "BoundaryBridge.h"
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#define CHECK(x) do{if(!(x))throw std::runtime_error(#x);}while(false)
using ABI=asfn::BoundaryABI<void,void,void,void>;
ABI::Load*prior{};ABI::Load*otherPrior{};
int originals{},others{},after{},before{},finished{};bool succeeds=true;
volatile bool rejectBoundary=true;
void*subject=reinterpret_cast<void*>(0x1234);void*storage=reinterpret_cast<void*>(0x2345);void*reader=reinterpret_cast<void*>(0x3456);
__declspec(noinline) bool EngineLoad(void*a,void*b,void*c,bool*d,bool*e){CHECK(a==subject&&b==storage&&c==reader);CHECK(d&&e&&d!=e);++originals;*d=!succeeds;*e=succeeds;return succeeds;}
bool Wrapper(void*a,void*b,void*c,bool*d,bool*e){return asfn::LoadBoundary(prior,a,b,c,d,e,[]{++after;});}
bool Other(void*a,void*b,void*c,bool*d,bool*e){++others;return otherPrior(a,b,c,d,e);}
bool EngineSave(void*a,void*b,void*c,bool d){CHECK(a==subject&&b==storage&&c==reader&&d);++originals;return succeeds;}
int main(int argc,char**argv){try{
 CHECK(argc==5);CHECK(MH_Initialize()==MH_OK);auto module=LoadLibraryA(argv[1]);CHECK(module);
 using Install=int(*)(void*,void*,void**);using Remove=int(*)(void*);
 auto install=reinterpret_cast<Install>(GetProcAddress(module,"Install"));auto remove=reinterpret_cast<Remove>(GetProcAddress(module,"Remove"));CHECK(install&&remove);
 // Decode/relocate captured real SendEvent/SaveGame/LoadGame prologues, never
 // execute engine bytes outside Skyrim. Independent fixture proves ABI forwarding.
 for(int a=2;a<5;++a){std::ifstream file(argv[a],std::ios::binary);std::array<unsigned char,64>bytes{};file.read(reinterpret_cast<char*>(bytes.data()),64);CHECK(file.gcount()==64);auto p=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);CHECK(p);std::memcpy(p,bytes.data(),64);void*original{};CHECK(MH_CreateHook(p,reinterpret_cast<void*>(&Wrapper),&original)==MH_OK);CHECK(MH_EnableHook(p)==MH_OK);CHECK(MH_DisableHook(p)==MH_OK);CHECK(MH_RemoveHook(p)==MH_OK);CHECK(!std::memcmp(p,bytes.data(),64));VirtualFree(p,0,MEM_RELEASE);}
 for(bool first:{false,true}){
  auto target=reinterpret_cast<void*>(&EngineLoad);auto add=[&]{CHECK(MH_CreateHook(target,reinterpret_cast<void*>(&Wrapper),reinterpret_cast<void**>(&prior))==MH_OK);CHECK(MH_EnableHook(target)==MH_OK);};auto del=[&]{CHECK(MH_DisableHook(target)==MH_OK);CHECK(MH_RemoveHook(target)==MH_OK);};
  if(first){CHECK(install(target,reinterpret_cast<void*>(&Other),reinterpret_cast<void**>(&otherPrior))==0);add();}else{add();CHECK(install(target,reinterpret_cast<void*>(&Other),reinterpret_cast<void**>(&otherPrior))==0);}
  for(bool result:{false,true}){succeeds=result;bool status=result,invalid=!result;auto o=originals,n=others,a=after;ABI::Load* volatile entry=&EngineLoad;CHECK(entry(subject,storage,reader,&status,&invalid)==result);CHECK(status==!result&&invalid==result);CHECK(originals==o+1&&others==n+1&&after==a+(result?1:0));}
  if(first){del();CHECK(remove(target)==0);}else{CHECK(remove(target)==0);del();}
 }
 for(bool result:{false,true}){succeeds=result;auto o=originals;CHECK(asfn::SaveBoundary(&EngineSave,subject,storage,reader,true,[]{++before;},[]{++finished;})==result);CHECK(originals==o+1&&before==finished);}
 bool rejected=false;auto o=originals;try{asfn::SaveBoundary(&EngineSave,subject,storage,reader,true,[]{if(rejectBoundary)throw std::runtime_error("unfrozen");},[]{});}catch(...){rejected=true;}CHECK(rejected&&originals==o);
 std::cout<<"actual 5-argument load ABI, bool returns, independent hook chains, 3 real prologues, invalid-save path passed\n";return 0;
}catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
