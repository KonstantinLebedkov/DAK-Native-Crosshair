#pragma once
#include <array>
#include <vector>
#include <memory>
#include <utility>
namespace dak {
// Normal DAK event packets have zero or one argument. Malformed producers
// still retain every argument for the original VM binder/error path.
template<class Value,std::size_t Capacity=1,class Allocator=std::allocator<Value>>class InlineValues {
 std::array<Value,Capacity>local{};std::vector<Value,Allocator>heap;std::size_t count{};bool spilled{};
public:
 InlineValues()=default;
 InlineValues(const InlineValues&)=default;InlineValues&operator=(const InlineValues&)=default;
 InlineValues(InlineValues&&other):local(std::move(other.local)),heap(std::move(other.heap)),count(std::exchange(other.count,0)),spilled(std::exchange(other.spilled,false)){}
 InlineValues&operator=(InlineValues&&other){
  if(this!=&other){local=std::move(other.local);heap=std::move(other.heap);count=std::exchange(other.count,0);spilled=std::exchange(other.spilled,false);}return *this;
 }
 void reserve(std::size_t n){
  if(n<=Capacity)return;
  if(spilled){heap.reserve(n);return;}
  std::vector<Value,Allocator>next;next.reserve(n);for(std::size_t i=0;i<count;++i)next.push_back(local[i]);
  heap=std::move(next);spilled=true;
 }
 void push_back(const Value&v){if(!spilled&&count==Capacity)reserve(count+1);if(spilled)heap.push_back(v);else local[count]=v;++count;}
 std::size_t size()const{return count;}
 template<class Iterator>void assign(Iterator first,Iterator last){InlineValues next;for(;first!=last;++first)next.push_back(*first);*this=std::move(next);}
 Value&operator[](std::size_t i){return spilled?heap[i]:local[i];}
 const Value&operator[](std::size_t i)const{return spilled?heap[i]:local[i];}
 std::vector<Value>Copy()const{std::vector<Value>out;out.reserve(count);for(std::size_t i=0;i<count;++i)out.push_back((*this)[i]);return out;}
};
}
