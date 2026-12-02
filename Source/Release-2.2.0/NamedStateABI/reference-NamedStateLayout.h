#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace slac_init {
// AE 104323/1427670: mov eax,[state+8]; shr offset,9; add offset,state.
// Full 23-bit BYTE offset; SDK declares only nine offset bits.
template<class Function> inline Function* PackedStateFunction(const void* state,std::uint32_t index){
 std::uint32_t packed{};std::memcpy(&packed,static_cast<const std::byte*>(state)+8,4);
 Function* result{};std::memcpy(&result,static_cast<const std::byte*>(state)+(packed>>9)+sizeof(void*)*index,sizeof(result));return result;
}
}
