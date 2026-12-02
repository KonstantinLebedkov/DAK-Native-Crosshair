#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace dak {
// Skyrim 1.7.104 engine code at RVA 0x1493680: DWORD(state+8), count low9 bits,
// offset high23 bits as BYTES relative to state. SDK offset:9 is truncated.
inline std::uint32_t PackedNamedState(const void*state){std::uint32_t bits{};std::memcpy(&bits,static_cast<const std::byte*>(state)+8,4);return bits;}
template<class Function,class Predicate> bool AnyNamedStateFunction(const void*state,Predicate&&predicate){
 const auto bits=PackedNamedState(state);const auto count=bits&0x1ffu;
 for(std::uint32_t i=0;i<count;++i){
  Function*function{};std::memcpy(&function,static_cast<const std::byte*>(state)+(bits>>9)+sizeof(void*)*i,sizeof(function));
  if(function&&predicate(function))return true;
 }
 return false;
}
}
