#pragma once
#include <cstddef>
#include <cstdint>
namespace dak {
// Semantics, not byte identity: NOP*; RETURN string-literal, no remaining code.
// Engine packed stream uses6opcode/3operand-tag/62compressed-pointer bits.
inline const char* LiteralStringGetter(const void*code,std::uint32_t bits){
 if(!code||bits<71||bits>4096)return nullptr;std::uint32_t p=0;bool ok=true;
 auto read=[&](unsigned n){std::uint64_t value{};if(p+n>bits){ok=false;return value;}auto bytes=static_cast<const unsigned char*>(code);for(unsigned i=0;i<n;++i)value|=std::uint64_t((bytes[(p+i)/8]>>((p+i)%8))&1)<<i;p+=n;return value;};
 while(p+6<=bits){auto op=read(6);if(op==0)continue;if(op!=26||read(3)!=2)return nullptr;auto pointer=read(62)<<2;if(!ok||p!=bits||!pointer)return nullptr;return reinterpret_cast<const char*>(pointer);}
 return nullptr;
}
}
