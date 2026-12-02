#include <Windows.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#define CHECK(x) do{if(!(x))throw std::runtime_error(#x);}while(false)
std::vector<unsigned char>Read(const char*path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
template<class T>void Put(std::byte*p,std::size_t at,T value){std::memcpy(p+at,&value,sizeof(T));}
int main(int argc,char**argv){try{
 CHECK(argc==3);auto accessor=Read(argv[1]),locator=Read(argv[2]);CHECK(accessor.size()>42&&accessor[37]==0xE8&&!locator.empty());
 auto code=static_cast<std::byte*>(VirtualAlloc(nullptr,8192,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));CHECK(code);
 std::memcpy(code,accessor.data(),accessor.size());std::memcpy(code+4096,locator.data(),locator.size());
 // Relocate the sole direct call into the unchanged, import-free real locator.
 std::int32_t relative=4096-(37+5);std::memcpy(code+38,&relative,4);FlushInstructionCache(GetCurrentProcess(),code,8192);
 using Access=void*(*)(void*,void*,std::uint32_t,std::uint32_t);auto actual=reinterpret_cast<Access>(code);
 unsigned cases=0;
 for(unsigned offset:{4u,8u,16u,32u})for(unsigned slots:{1u,2u,5u,8u}){
  alignas(16)std::array<std::byte,0xA0>stack{};alignas(16)std::array<std::byte,512>page{};
  Put<std::uint32_t>(page.data(),0,508);Put<std::uint32_t>(stack.data(),0x18,0x80000003u);Put<void*>(stack.data(),0x20,page.data());Put<std::uint32_t>(stack.data(),0x50,1);
  auto frame=page.data()+offset;Put<void*>(frame,0,stack.data());Put<std::uint32_t>(frame,0x38,slots);
  for(unsigned i=0;i<slots;++i){auto expected=frame+0x40+i*0x10;Put<std::uint64_t>(expected,8,0xABCD0000+i);auto found=actual(stack.data(),frame,i,0);CHECK(found==expected);CHECK(found!=frame+0x3C+i*0x10);CHECK(found!=frame+0x44+i*0x10);++cases;}
 }
 VirtualFree(code,0,MEM_RELEASE);std::cout<<"actual engine native-frame ABI slots="<<cases<<" independent +/-4 byte negative controls passed\n";return 0;
}catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
