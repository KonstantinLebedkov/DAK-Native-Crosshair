#include <RE/Skyrim.h>
#include <Windows.h>
#include "NamedStateLayout.h"
#include <vector>
#include <array>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>
void check(bool ok){if(!ok)throw std::runtime_error("named state ABI/control flow failure");}
int main(int argc,char**argv){try{
 check(argc==2);std::ifstream input(argv[1],std::ios::binary);std::vector<unsigned char>fixture((std::istreambuf_iterator<char>(input)),{});check(fixture.size()==12);
 using S=RE::BSScript::ObjectTypeInfo::NamedStateInfo;
 static_assert(sizeof(S)==16);static_assert(sizeof(S::Func)==sizeof(void*));
 const unsigned char code[]={0x53,0x55,0x48,0x89,0xcd,0x8b,0x45,0x08,0x8b,0xd8,0x48,0xc1,0xeb,0x09,0x48,0x03,0xdd,0x48,0x89,0xd8,0x5d,0x5b,0xc3};
 check(std::memcmp(code+5,fixture.data(),fixture.size())==0);
 auto mem=VirtualAlloc(nullptr,sizeof(code),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);check(mem);std::memcpy(mem,code,sizeof(code));DWORD previous;check(VirtualProtect(mem,sizeof(code),PAGE_EXECUTE_READ,&previous));FlushInstructionCache(GetCurrentProcess(),mem,sizeof(code));auto oracle=reinterpret_cast<void*(*)(void*)>(mem);
 unsigned slots=0,negative=0,flow=0;
 for(unsigned offset:{16u,400u,504u,511u,512u,520u,1024u,1424u,4096u,65536u,8388607u}){
  std::vector<std::uint64_t>buffer((offset+4096+7)/8);auto state=reinterpret_cast<S*>(buffer.data());
  for(unsigned count:{1u,2u,511u}){
   std::uint32_t bits=(offset<<9)|count;std::memcpy(reinterpret_cast<char*>(state)+8,&bits,4);auto correct=reinterpret_cast<char*>(state)+offset;
   check(oracle(state)==correct&&state->GetNumFuncs()==count&&dak::PackedNamedState(state)==bits);
   for(unsigned i=0;i<count;++i){void*value=reinterpret_cast<void*>(std::uintptr_t(0x12340000+i*16));std::memcpy(correct+i*8,&value,8);}
   unsigned seen=0;check(!dak::AnyNamedStateFunction<void>(state,[&](void*f){check(f==reinterpret_cast<void*>(std::uintptr_t(0x12340000+seen*16)));++seen;++slots;return false;}));check(seen==count);
   seen=0;check(dak::AnyNamedStateFunction<void>(state,[&](void*){return ++seen==count;}));check(seen==count);++flow;
   if(offset>=512){check(reinterpret_cast<void*>(state->GetFuncIter())!=correct);++negative;}else check(reinterpret_cast<void*>(state->GetFuncIter())==correct);
  }
 }
 // Same crash shape as the known external regression: wrong SDK offset lands
 // on a property-name pointer; do not dereference poison or claim a DAK crash.
 std::vector<std::uint64_t>buffer(256);auto state=reinterpret_cast<S*>(buffer.data());std::uint32_t bits=(1424u<<9)|3u;std::memcpy(reinterpret_cast<char*>(state)+8,&bits,4);
 const char*poison="groupArousalPC_ST";std::memcpy(reinterpret_cast<char*>(state)+400,&poison,8);void*legacy{};std::memcpy(&legacy,state->GetFuncIter(),8);check(legacy==poison);
 int marker{};void*values[3]{nullptr,&marker,const_cast<char*>(poison)};std::memcpy(reinterpret_cast<char*>(state)+1424,values,sizeof(values));unsigned seen=0;
 check(dak::AnyNamedStateFunction<void>(state,[&](void*f){++seen;check(f==&marker);return true;}));check(seen==1);++flow;
 // Zero functions must not touch a bogus far-away function table.
 std::array<std::uint64_t,2>empty{};bits=8388607u<<9;std::memcpy(reinterpret_cast<char*>(empty.data())+8,&bits,4);unsigned emptyCalls=0;check(!dak::AnyNamedStateFunction<void>(empty.data(),[&](void*){++emptyCalls;return false;}));check(emptyCalls==0);++flow;
 VirtualFree(mem,0,MEM_RELEASE);
 std::cout<<"PASS actual SDK/engine packed state: "<<slots<<" pointer slots, "<<negative<<" truncation negative controls, "<<flow<<" production decoder control flow cases; 511/512/1024 and crash-shaped poison, zero/null/early stop; no game crash claimed\n";
 return 0;
}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
