#include <RE/Skyrim.h>
#include <Windows.h>
#include "NamedStateLayout.h"
#include <vector>
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <iterator>
#define CHECK(x) do{if(!(x)){std::cerr<<"failed line "<<__LINE__<<" "#x;std::exit(1);}}while(false)
int main(int argc,char**argv){
 CHECK(argc==2);std::ifstream input(argv[1],std::ios::binary);std::vector<unsigned char> fixture((std::istreambuf_iterator<char>(input)),{});CHECK(fixture.size()==12);
 using S=RE::BSScript::ObjectTypeInfo::NamedStateInfo;
 // Exact engine basic block 1427670..142767C; wrapper preserves RBX/RBP,
 // supplies state in RBP, and returns resulting RBX. No engine functions called.
 const unsigned char code[]={0x53,0x55,0x48,0x89,0xcd,0x8b,0x45,0x08,0x8b,0xd8,0x48,0xc1,0xeb,0x09,0x48,0x03,0xdd,0x48,0x89,0xd8,0x5d,0x5b,0xc3};
 CHECK(std::memcmp(code+5,fixture.data(),fixture.size())==0);
 auto mem=VirtualAlloc(nullptr,sizeof(code),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(mem);std::memcpy(mem,code,sizeof(code));DWORD old;CHECK(VirtualProtect(mem,sizeof(code),PAGE_EXECUTE_READ,&old));FlushInstructionCache(GetCurrentProcess(),mem,sizeof(code));
 auto oracle=reinterpret_cast<void*(*)(void*)>(mem);unsigned cases=0,negative=0;
 for(unsigned offset:{16u,24u,400u,504u,512u,520u,912u,1424u,4096u,65536u,8388600u}){
  std::vector<std::uint64_t> buffer((offset+4096+7)/8);auto state=reinterpret_cast<S*>(buffer.data());
  for(unsigned count:{1u,2u,511u}){
   auto packed=(offset<<9)|count;std::memcpy(reinterpret_cast<char*>(state)+8,&packed,4);
   auto correct=reinterpret_cast<char*>(state)+offset;CHECK(oracle(state)==correct);
   for(unsigned i=0;i<count;++i){void*value=reinterpret_cast<void*>(std::uintptr_t(0x12340000+i*16));std::memcpy(correct+i*8,&value,8);CHECK(slac_init::PackedStateFunction<void>(state,i)==value);++cases;}
   if(offset>=512){CHECK(reinterpret_cast<void*>(state->GetFuncIter())!=correct);++negative;}else CHECK(reinterpret_cast<void*>(state->GetFuncIter())==correct);
  }
 }
 VirtualFree(mem,0,MEM_RELEASE);
 // Crash-shaped regression: offset 1424 truncated by SDK to 400, where
 // property-name data is interpreted as IFunction*. Never dereference poison.
 std::vector<std::uint64_t> bytes(256);auto s=reinterpret_cast<S*>(bytes.data());std::uint32_t packed=(1424u<<9)|1;std::memcpy(reinterpret_cast<char*>(s)+8,&packed,4);
 const char*poison="groupArousalPC_ST";std::memcpy(reinterpret_cast<char*>(s)+400,&poison,8);int real=7;int*ptr=&real;std::memcpy(reinterpret_cast<char*>(s)+1424,&ptr,8);
 void* legacy{};std::memcpy(&legacy,s->GetFuncIter(),8);CHECK(legacy==poison);CHECK(slac_init::PackedStateFunction<int>(s,0)==ptr);
 std::cout<<"PASS packed engine/SDK layout: "<<cases<<" slots, "<<negative<<" truncation negative controls, crash-shaped property-string fixture\n";
}
