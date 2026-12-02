#pragma once
#include <RE/Skyrim.h>
#include <algorithm>
#include <memory>
#include <span>
namespace asfn {
static_assert(sizeof(RE::BSScript::StackFrame)==0x40);
static_assert(sizeof(RE::BSScript::Variable)==0x10);
static_assert(offsetof(RE::BSScript::MemoryPage,buf)==4);
static_assert(offsetof(RE::BSScript::Stack,pages)==0x18);
static_assert(offsetof(RE::BSScript::Stack,frames)==0x58);
static_assert(offsetof(RE::BSScript::Stack,top)==0x60);
// An argument frame for the public NativeFunctionBase marshalling interface.
// It is not installed in the VM scheduler or allRunningStacks. Its page is
// owned locally and contains ordinary retained VM Variables. GetPageForFrame
// and GetStackFrameVariable use the same public page layout as real frames.
class NativeCallFrame {
 RE::BSScript::Stack stack{};
 RE::BSScript::StackFrame*frame{};
 RE::BSScript::Variable*values{};
 std::uint32_t count{};
public:
 NativeCallFrame(RE::BSTSmartPointer<RE::BSScript::IFunction>function,
                 RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo>type,
                 RE::BSScript::Variable const&base,std::span<const RE::BSScript::Variable>args,std::uint32_t context){
  count=std::max(function->GetStackFrameSize(),static_cast<std::uint32_t>(args.size()));
  auto bytes=std::uint64_t(sizeof(RE::BSScript::StackFrame))+std::uint64_t(count)*sizeof(RE::BSScript::Variable)+16;
  if(bytes>UINT32_MAX)throw std::runtime_error("native argument frame exceeds engine page format");
  auto page=RE::calloc<RE::BSScript::MemoryPage>(1,static_cast<std::size_t>(bytes)+4);if(!page)throw std::bad_alloc();page->pageSize=static_cast<std::uint32_t>(bytes);
  auto&entry=stack.pages.emplace_back();entry.page.reset(page);entry.availableMemoryInBytes=0;
  auto address=(reinterpret_cast<std::uintptr_t>(page->buf)+alignof(RE::BSScript::StackFrame)-1)&~(alignof(RE::BSScript::StackFrame)-1);
  frame=std::construct_at(reinterpret_cast<RE::BSScript::StackFrame*>(address));
  frame->parent=&stack;frame->owningFunction=std::move(function);frame->owningObjectType=std::move(type);frame->self=base;frame->size=count;frame->instructionsValid=true;
  stack.frames=1;stack.top=frame;stack.stackID=context;
  values=reinterpret_cast<RE::BSScript::Variable*>(address+sizeof(RE::BSScript::StackFrame));
  std::uninitialized_value_construct_n(values,count);for(std::size_t i=0;i<args.size();++i)values[i]=args[i];
 }
 ~NativeCallFrame(){stack.frames=0;stack.top=nullptr;if(values)std::destroy_n(values,count);if(frame)std::destroy_at(frame);stack.pages.clear();}
 NativeCallFrame(const NativeCallFrame&)=delete;
 const RE::BSScript::StackFrame&Get()const{return *frame;}
};
}
