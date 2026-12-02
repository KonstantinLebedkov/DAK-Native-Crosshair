#pragma once
#include <RE/Skyrim.h>
#include "FrameTransport.h"
#include "FrameSchemaFixture.h"
#include <fstream>
#include <iostream>
#include <map>
#include <vector>
#include <array>
#include <algorithm>
#include <cstring>
#include <cctype>
using Value=RE::BSScript::Variable;
using ObjectPtr=RE::BSTSmartPointer<RE::BSScript::Object>;
using Type=RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo>;
using Info=RE::BSScript::ObjectTypeInfo;
using Raw=RE::BSScript::TypeInfo::RawType;
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
std::string lower(std::string s){for(auto&c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
std::string spelling(std::string s,int mode){if(mode==1)return lower(s);if(mode==2)for(std::size_t i=0;i<s.size();++i)s[i]=char(i%2?std::tolower(static_cast<unsigned char>(s[i])):std::toupper(static_cast<unsigned char>(s[i])));return s;}
// Only engine services are supplied. Metadata, iterators, Variable/TypeInfo,
// smart pointers and Object::GetVariable execute the actual linked SDK.
std::map<std::string,std::unique_ptr<std::byte[]>>pool;
const char*intern(std::string s){auto&b=pool[lower(s)];if(!b){b=std::make_unique<std::byte[]>(24+s.size()+1);auto e=reinterpret_cast<RE::BSStringPool::Entry*>(b.get());e->_flags=0x7fff;e->_length=std::uint32_t(s.size());std::memcpy(b.get()+24,s.c_str(),s.size()+1);}return reinterpret_cast<const char*>(b.get()+24);}
void*StringCtor(void*self,const char*text){auto p=intern(text?text:"");std::memcpy(self,&p,8);return self;}
void StringRelease(const char*&text){text=nullptr;}
unsigned incs{},decs{};
void ObjectAdd(RE::BSScript::Object*o){++o->refCountAndHandleLock;++incs;}
std::uint32_t ObjectDrop(RE::BSScript::Object*o){++decs;return --o->refCountAndHandleLock;}
void ObjectDtor(RE::BSScript::Object*){std::abort();}
RE::VMHandle ObjectHandle(const RE::BSScript::Object*o){return o->handle;}
unsigned scrapAllocs{},scrapFrees{};
RE::MemoryManager*MemorySingleton(){alignas(RE::MemoryManager)static std::byte memory[sizeof(RE::MemoryManager)]{};return reinterpret_cast<RE::MemoryManager*>(memory);}
RE::ScrapHeap*ThreadScrap(RE::MemoryManager*){alignas(RE::ScrapHeap)static std::byte memory[sizeof(RE::ScrapHeap)]{};return reinterpret_cast<RE::ScrapHeap*>(memory);}
void*ScrapAlloc(RE::ScrapHeap*,std::size_t size,std::size_t alignment){auto p=_aligned_malloc(size,alignment);if(!p)throw std::bad_alloc();++scrapAllocs;return p;}
void ScrapFree(RE::ScrapHeap*,void*p){++scrapFrees;_aligned_free(p);}
template<class T>void number(std::ofstream&out,T n){out.write(reinterpret_cast<const char*>(&n),sizeof(n));}
void engineServices(){
 check(REL::Module::mock(REL::Version(1,6,1170,0),REL::Module::Runtime::AE,L"DAKTransportFixture",0),"Module mock");
 std::ofstream f("frame-test-addresses.bin",std::ios::binary);
 number(f,2u);for(auto n:{1u,6u,1170u,0u})number(f,n);std::string name="SkyrimSE.exe";number(f,unsigned(name.size()));f.write(name.data(),name.size());number(f,8u);number(f,10u);
 for(auto [id,addr]:std::array<std::pair<std::uint64_t,std::uintptr_t>,10>{{{104247,reinterpret_cast<std::uintptr_t>(&ObjectHandle)},{11141,reinterpret_cast<std::uintptr_t>(&MemorySingleton)},{68088,reinterpret_cast<std::uintptr_t>(&ThreadScrap)},{68144,reinterpret_cast<std::uintptr_t>(&ScrapAlloc)},{68146,reinterpret_cast<std::uintptr_t>(&ScrapFree)},{69161,reinterpret_cast<std::uintptr_t>(&StringCtor)},{69192,reinterpret_cast<std::uintptr_t>(&StringRelease)},{104246,reinterpret_cast<std::uintptr_t>(&ObjectDtor)},{104252,reinterpret_cast<std::uintptr_t>(&ObjectAdd)},{104253,reinterpret_cast<std::uintptr_t>(&ObjectDrop)}}}){number(f,std::uint8_t(0));number(f,id);number(f,std::uint64_t(addr));}
 f.close();check(REL::IDDB::inject(L"frame-test-addresses.bin",REL::IDDB::Format::SSEv2,REL::Version(1,6,1170,0)),"IDDB injection");
}
struct FixtureVM {
 struct Class {std::unique_ptr<std::byte[]>memory,data;Info*info{};};
 std::map<std::string,Class>classes;std::vector<std::pair<std::unique_ptr<std::byte[]>,unsigned>>objects;std::vector<std::unique_ptr<std::byte[]>>arrays;bool refuse{};
 Info*type(std::string name){auto&c=classes[lower(name)];if(!c.info){c.memory=std::make_unique<std::byte[]>(sizeof(Info));c.info=reinterpret_cast<Info*>(c.memory.get());*reinterpret_cast<std::uint32_t*>(c.memory.get())=100;new(&c.info->name)RE::BSFixedString(name);c.info->linkedValid=Info::LinkValidState::kLinkedValid;}return c.info;}
 RE::BSScript::TypeInfo fieldType(std::string name){
  auto key=lower(name);if(key=="none")return RE::BSScript::TypeInfo(Raw::kNone);if(key=="int")return RE::BSScript::TypeInfo(Raw::kInt);if(key=="bool")return RE::BSScript::TypeInfo(Raw::kBool);if(key=="float")return RE::BSScript::TypeInfo(Raw::kFloat);if(key=="string")return RE::BSScript::TypeInfo(Raw::kString);
  bool array=key.ends_with("[]");if(array)name.resize(name.size()-2);return RE::BSScript::TypeInfo(static_cast<Raw>(reinterpret_cast<std::uintptr_t>(type(name))+std::uintptr_t(array)));
 }
 explicit FixtureVM(int mode){
  intern(spelling("DAKN_Frame1",mode));for(auto&f:frameFields){intern(spelling(f.name,mode));intern(spelling(f.backing,mode));}
  auto t=type("DAKN_Frame1");auto n=std::size(frameFields);t->variableCount=std::uint32_t(n);t->propertyCount=std::uint32_t(n);
  auto&data=classes["dakn_frame1"].data;data=std::make_unique<std::byte[]>(n*(sizeof(Info::VariableInfo)+sizeof(Info::PropertyInfo)));t->data=data.get();
  auto vars=t->GetVariableIter();auto props=t->GetPropertyIter();
  for(std::size_t i=0;i<n;++i){auto&f=frameFields[i];new(&vars[f.index].name)RE::BSFixedString(f.backing);vars[f.index].type=fieldType(f.type);new(&props[i].name)RE::BSFixedString(f.name);props[i].info.type=fieldType(f.type);props[i].info.autoVarIndex=f.index;}
 }
 bool GetScriptObjectType1(const char*name,Type&out){out.reset(type(name));return true;}
 bool CreateObject2(const char*,ObjectPtr&out){if(refuse)return false;out=object(type("DAKN_Frame1"));return true;}
 ObjectPtr object(Info*t){
  auto n=t->GetTotalNumVariables();auto data=std::make_unique<std::byte[]>(sizeof(RE::BSScript::Object)+16*n);auto o=reinterpret_cast<RE::BSScript::Object*>(data.get());o->constructed=o->initialized=o->valid=1;o->refCountAndHandleLock=100;new(&o->type)Type(t);
  for(unsigned i=0;i<n;++i)new(o->variables+i)Value(t->GetVariableIter()[i].type);
  objects.emplace_back(std::move(data),n);return ObjectPtr(o);
 }
 Value array(){
  auto data=std::make_unique<std::byte[]>(32+100*16);auto a=reinterpret_cast<RE::BSScript::Array*>(data.get());*reinterpret_cast<std::uint32_t*>(data.get())=100;
  auto element=fieldType("ObjectReference");std::memcpy(data.get()+8,&element,8);std::uint32_t length=100;std::memcpy(data.get()+16,&length,4);
  auto values=reinterpret_cast<Value*>(data.get()+32);for(int i=0;i<100;++i)new(values+i)Value(element);values[2].SetObject(object(type("ObjectReference")),type("ObjectReference")->GetRawType());
  Value out;out.SetArray(RE::BSTSmartPointer<RE::BSScript::Array>(a));arrays.push_back(std::move(data));return out;
 }
 ~FixtureVM(){for(auto&[data,n]:objects){auto o=reinterpret_cast<RE::BSScript::Object*>(data.get());for(unsigned i=0;i<n;++i)o->variables[i].~Variable();o->type.reset();}for(auto&data:arrays)for(int i=0;i<100;++i)reinterpret_cast<Value*>(data.get()+32)[i].~Variable();}
};
struct SDKHost {using Value=::Value;FixtureVM&vm;Value Default(const char*name){return Value(vm.fieldType(name));}};
