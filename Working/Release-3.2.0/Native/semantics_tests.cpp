#include <Windows.h>
#include <bit>
#include <array>
#include <cstdint>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <iostream>
#include "VMSemantics.h"
void check(bool b){if(!b)throw std::runtime_error("actual engine scalar semantics failure");}
struct Value{std::uint64_t type{},payload{};};
struct Object{unsigned char header[0x20]{};std::uint64_t handle{};std::int32_t refCount=2;std::uint32_t pad{};};
Value number(float f){return {4,std::bit_cast<std::uint32_t>(f)};}
int main(int argc,char**argv){try{
 check(argc==2);auto dll=LoadLibraryA(argv[1]);check(dll);
 using Getter=void*(int);auto get=reinterpret_cast<Getter*>(GetProcAddress(dll,"GetFunction"));check(get);
 using Bits=unsigned();auto epsilon=reinterpret_cast<Bits*>(GetProcAddress(dll,"EpsilonBits"));check(epsilon&&epsilon()==0x38d1b717);
 dak::VMSemantics vm{reinterpret_cast<void*>(0x1234),reinterpret_cast<dak::VMSemantics::TruthFn*>(get(0)),reinterpret_cast<dak::VMSemantics::CompareFn*>(get(1)),reinterpret_cast<dak::VMSemantics::NoneFn*>(get(2))};
 float e=std::bit_cast<float>(epsilon());
 std::array<float,15>values{0,-0.0f,1,-1,e,-e,std::nextafter(e,0.0f),std::nextafter(e,1.0f),1+e,1-e,std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),2,-2};
 unsigned cases=0;
 for(float a:values)for(float b:values){float d=a-b;auto magnitude=std::bit_cast<std::uint32_t>(d)&0x7fffffffU;
  int expected=(magnitude>0x7f800000U||magnitude<=epsilon())?0:(std::signbit(d)?-1:1);
  check(vm.Compare(number(a),number(b))==expected);++cases;
 }
 for(float a:values){auto magnitude=std::bit_cast<std::uint32_t>(a)&0x7fffffffU;bool expected=magnitude<=0x7f800000U&&magnitude>=epsilon();check(vm.Truth(number(a))==expected);++cases;}
 check(vm.Compare(number(0.0f),number(e))==0&&vm.Truth(number(e)));
 check(vm.Compare(number(std::numeric_limits<float>::quiet_NaN()),number(0))==0&&!vm.Truth(number(std::numeric_limits<float>::quiet_NaN())));
 Object a,b,c,emptyA,emptyB;a.handle=b.handle=0xfedcba9876543210ULL;c.handle=0x1122334455667788ULL;
 auto object=[](Object*p,std::uint64_t type=0x1000){return Value{type,reinterpret_cast<std::uint64_t>(p)};};
 check(vm.Compare(object(&a),object(&b))==0);check(vm.Compare(object(&a),object(&c))!=0);
 check(vm.Compare(object(&emptyA),object(&emptyB))!=0);check(vm.Compare(object(&emptyA),object(&emptyA))==0);
 check(vm.Truth(object(&emptyA))&&!vm.None(object(&emptyA)));check(!vm.Truth(object(nullptr))&&vm.None(object(nullptr)));check(vm.None(Value{}));
 check(a.refCount==2&&b.refCount==2&&c.refCount==2);
 using Opcode=int(const Value*,const Value*,Value*,unsigned*,unsigned*);auto opcode=reinterpret_cast<Opcode*>(GetProcAddress(dll,"RunEqualOpcode"));check(opcode);
 for(auto [left,right]:std::array<std::pair<Value,Value>,5>{{{number(0),number(e)},{object(&a),object(&b)},{Value{},object(nullptr)},{number(0),Value{}},{Value{3,0},Value{5,0}}}}){
  Value out;unsigned writes{},errors{};check(opcode(&left,&right,&out,&writes,&errors)==0);
  if(left.type!=right.type&&left.type&&right.type)check(errors==1&&writes==0);
  else check(errors==0&&writes==1&&out.type==5);
 }
 // Negative controls: the old exact C++ comparison and box-pointer comparison
 // would disagree with the actual VM code, and are explicitly rejected.
 check((0.0f==e)!=(vm.Compare(number(0),number(e))==0));check((&a==&b)!=(vm.Compare(object(&a),object(&b))==0));
 std::cout<<"PASS "<<cases<<" actual engine float/truth cases, epsilon 0.0001, NaN/Inf, distinct boxes/same native handle, empty-handle boxes, 5 actual CMP_EQ opcode cases/type errors, exact-C++ and pointer-only negative controls; no Skyrim VM/game executed\n";return 0;
}catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
