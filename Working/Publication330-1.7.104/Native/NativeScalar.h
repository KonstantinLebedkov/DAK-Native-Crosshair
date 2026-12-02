#pragma once
#include <bit>
#include <cstdint>
namespace dak::strict {
// Port of the float branch of Skyrim 1.7.104 ID105220, not a VM call.
// SSE SUBSS rounds before comparing |difference| with the engine epsilon;
// unordered (NaN) and an inclusive epsilon interval compare equal.
inline int ScalarCompare(float a,float b){
 const float difference=a-b;
 const auto bits=std::bit_cast<std::uint32_t>(difference);
 const auto magnitude=bits&0x7fffffffU;
 if(magnitude>0x7f800000U||magnitude<=0x38d1b717U)return 0;
 return bits&0x80000000U?-1:1;
}
}
