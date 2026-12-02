#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace dak {
// These are scalar rvalue helpers from the engine, not VM execution entry
// points. Their only tasklet-context read is vm at +0x18; no stack is created.
// The exact ABI and semantics are exercised against captured engine code.
struct VMSemantics {
 using TruthFn=bool(const void*,const void*);
 using CompareFn=std::int32_t(const void*,const void*,const void*);
 using NoneFn=bool(const void*);
 struct Context {std::array<std::byte,0x18>reserved{};void*vm{};};
 static_assert(offsetof(Context,vm)==0x18);
 void*vm{};TruthFn*truth{};CompareFn*compare{};NoneFn*none{};
 template<class Value>bool Truth(const Value&v)const{Context context{{},vm};return truth(&context,&v);}
 template<class Value>int Compare(const Value&a,const Value&b)const{Context context{{},vm};return compare(&context,&a,&b);}
 template<class Value>bool None(const Value&v)const{return none(&v);}
};
}
