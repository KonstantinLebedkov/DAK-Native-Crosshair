#include "ExecutionDomain.h"
#include "FieldAccess.h"
#include "LiteralGetter.h"
#include <Windows.h>
#include <array>
#include <future>
#include <latch>
#include <iostream>
#include <stdexcept>
#include <cstring>
void check(bool value){if(!value)throw std::runtime_error("extended ownership/getter failure");}
int main(){try{
 dak::ExecutionDomain domain;
 {
  dak::ExecutionDomain::Read outer(domain),nested(domain);check(domain.ReadingHere());
  {dak::ExecutionDomain::TryWrite no(domain);check(!no);}
  {dak::ExecutionDomain::TryWrite own(domain,true);check(own&&domain.WritingHere()&&!domain.ReadingHere());}
  check(domain.ReadingHere()&&!domain.WritingHere());
  // Own paused native can take only its tiny snapshot while no OTHER VM
  // slice is executing; it cannot upgrade past another worker reader.
  std::latch acquired(1),release(1);std::thread worker([&]{dak::ExecutionDomain::Read other(domain);acquired.count_down();release.wait();});
  acquired.wait();{dak::ExecutionDomain::TryWrite denied(domain,true);check(!denied&&domain.ReadingHere());}release.count_down();worker.join();
  int field=7,out{};check(dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out,true)&&out==7);
  check(dak::WriteField<int>(domain,[]{return true;},[&]{return &field;},9,true)&&field==9);
  check(domain.ReadingHere());
 }
 check(!domain.ReadingHere());{dak::ExecutionDomain::TryWrite final(domain);check(bool(final));}
 alignas(4) const char text[]="Dynamic Activation Key - MCM";
 for(unsigned nops:{0u,1u,7u}){
  std::array<unsigned char,32>bits{};unsigned at=0;
  auto put=[&](std::uint64_t value,unsigned count){for(unsigned i=0;i<count;++i){bits[at/8]|=static_cast<unsigned char>(((value>>i)&1)<<(at%8));++at;}};
  for(unsigned i=0;i<nops;++i)put(0,6);
  put(26,6);put(2,3);put(reinterpret_cast<std::uintptr_t>(text)>>2,62);
  check(dak::LiteralStringGetter(bits.data(),at)==text);
  check(!dak::LiteralStringGetter(bits.data(),at-1));
  auto bad=bits;unsigned tag=6*nops+6;bad[tag/8]^=1<<(tag%8);
  check(!dak::LiteralStringGetter(bad.data(),at));
  check(!dak::LiteralStringGetter(bits.data(),at+6));
 }
 std::cout<<"PASS paused native restores nested readers, rejects other active workers, original mode cannot upgrade; production pure string-getter semantic decoder/NOP/literal/type/trailing controls\n";return 0;
}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
