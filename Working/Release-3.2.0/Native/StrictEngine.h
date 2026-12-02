#pragma once
#include <RE/Skyrim.h>
#include <RE/S/SendHUDMessage.h>
#include <SKSE/SKSE.h>
#include <deque>
#include <map>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <optional>
#include "ExecutionDomain.h"
#include "TimeSlice.h"
#include <array>
#include <vector>
#include "StrictProgram.h"
#include "NativeScalar.h"
#undef GetObject
namespace dak::strict {
using Object=RE::BSScript::Object;
using ObjectPtr=RE::BSTSmartPointer<Object>;
using Ref=RE::NiPointer<RE::TESObjectREFR>;
struct Missing final:std::exception {};
inline bool Equal(std::string_view a,std::string_view b){if(a.size()!=b.size())return false;for(std::size_t i=0;i<a.size();++i){auto x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return false;}return true;}
struct Compare {using is_transparent=void;bool operator()(std::string_view a,std::string_view b)const{for(std::size_t i=0;i<(std::min)(a.size(),b.size());++i){auto x=a[i],y=b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return x<y;}return a.size()<b.size();}};
// Live storage only. No getter execution or VM API is permitted here.
struct Slots {
 ObjectPtr object;
 std::map<std::string,RE::BSScript::Variable*,Compare> properties;
 RE::BSScript::Variable& At(std::string_view name)const{
  auto i=properties.find(name);if(i==properties.end()||!object->IsValid()||!object->IsInitialized())throw Missing{};return *i->second;
 }
};
// Variable::GetObject returns a refcounted copy and can enter VM handle policy.
// Crosshair must not use it. Under the exclusive execution fence the owning
// live slot keeps this raw object pointer alive for this bounded read.
inline Object* PeekObject(const RE::BSScript::Variable&v){
 static_assert(sizeof(RE::BSScript::Variable)==16);Object*p{};
 std::memcpy(&p,reinterpret_cast<const std::byte*>(&v)+8,sizeof(p));return p;
}
struct State {
 Slots root;
 std::atomic<RE::FormID> nativeSeed{},nativeSeedReferenceID{};Ref nativeSeedRef;
 std::map<Object*,std::pair<RE::FormID,RE::VMHandle>> forms;
 std::map<RE::FormID,Slots> soil,containers;
 Ref last;RE::BGSRefAlias* receiver{};RE::VMHandle emptyHandle{~RE::VMHandle{0}};std::uint64_t epoch{1},generation{};bool ready{},indexing{};
 template<class T=RE::TESForm>T* Resolve(const RE::BSScript::Variable&v)const{
  if(v.IsNoneObject()||v.GetType().GetRawType()==RE::BSScript::TypeInfo::RawType::kNone)return nullptr;
  if(!v.IsObject())throw Missing{};
  auto object=PeekObject(v);if(!object||!object->IsValid()||object->handle==emptyHandle)return nullptr;
  auto i=forms.find(object);if(i==forms.end()||i->second.second!=object->handle)throw Deferred{};
  auto f=RE::TESForm::LookupByID(i->second.first);if(!f)return nullptr;
  if constexpr(std::is_same_v<T,RE::TESForm>)return f;else return f->As<T>();
 }
 template<class T>T* Property(std::string_view n)const{return Resolve<T>(root.At(n));}
 void Clear(){ready=false;receiver=nullptr;root={};forms.clear();soil.clear();containers.clear();last.reset();nativeSeed=0;nativeSeedReferenceID=0;nativeSeedRef.reset();++epoch;}
};
struct Backend {
 using Ref=dak::strict::Ref;using Form=RE::TESForm*;using Alias=RE::BGSRefAlias*;using Actor=RE::PlayerCharacter*;
 State&state;
 Ref LastRef(){return state.last;}void LastRef(Ref r){state.last=std::move(r);}
 Form Base(const Ref&r){return r?r->GetBaseObject():nullptr;}
 Form PlanterBase(){return state.Property<RE::TESForm>("BYOHPlanterSoil");}
 Form LastSeed(){return RE::TESForm::LookupByID(state.nativeSeed.load());}
 Ref LastSeedRef(){return state.nativeSeedRef;}
 Alias SeedAlias(){
  if(!state.receiver||!state.receiver->owningQuest)throw Missing{};
  for(auto a:state.receiver->owningQuest->aliases)if(a&&Equal(a->aliasName.c_str(),"Seed"))return a->GetVMTypeID()==RE::BGSRefAlias::VMTYPEID?static_cast<RE::BGSRefAlias*>(a):nullptr;
  return nullptr;
 }
 void ForceSeedAlias(Alias a,const Ref&r){if(a&&r)a->ForceRefTo(r.get());}
 static bool Greater(float a,float b){return ScalarCompare(a,b)>0;}
 static bool NotEqual(float a,float b){return ScalarCompare(a,b)!=0;}
 float ShowMessages(){auto g=state.Property<RE::TESGlobal>("DAK_PlanterShowMessages");return g?g->value:0.0f;}
 Actor Player(){return RE::PlayerCharacter::GetSingleton();}
 int SeedCount(Actor player,Form seed){
  if(!player||!seed)return 0;
  // The engine GetItemCount evaluator shared by console/conditions. Only its
  // zero/nonzero result is observed, so no float-to-int conversion is needed.
  using Count=bool(RE::TESObjectREFR*,RE::TESForm*,void*,double*);
  static REL::Relocation<Count*> count{REL::ID(21435)};
  double result{};if(!count(player,seed,nullptr,&result))throw Missing{};
  return result==0.0?0:1;
 }
 static void Set(RE::TESGlobal*g,float v){if(g&&!(g->formFlags&RE::TESGlobal::RecordFlags::kConstant))g->value=v;}
 void NoSeeds(float v){Set(state.Property<RE::TESGlobal>("DAK_NoSeeds"),v);}
 float ReadyToHarvest(){auto g=state.Property<RE::TESGlobal>("DAK_ReadyToHarvest");return g?g->value:0.0f;}
 void ReadyToHarvest(float v){Set(state.Property<RE::TESGlobal>("DAK_ReadyToHarvest"),v);}
 Ref Container(const Ref&r){
  if(!r)return {};auto i=state.soil.find(r->GetFormID());if(i==state.soil.end()){if(state.indexing)throw Deferred{};return {};}
  Ref container(state.Resolve<RE::TESObjectREFR>(i->second.At("PlanterContainer")));
  if(!container)return {};
  auto script=state.containers.find(container->GetFormID());
  if(script==state.containers.end()){if(state.indexing)throw Deferred{};return {};}
  if(!script->second.object->IsValid())return {};
  return container;
 }
 Ref PlantedFlora(const Ref&r){
  if(!r)return {};auto i=state.containers.find(r->GetFormID());if(i==state.containers.end()){if(state.indexing)throw Deferred{};return {};}
  return Ref(state.Resolve<RE::TESObjectREFR>(i->second.At("plantedFloraRef")));
 }
 Delivery Show(Message kind,std::uint64_t id,std::uint64_t epoch){
  auto message=state.Property<RE::BGSMessage>(kind==Message::NoMoreSeeds?"DAK_NoMoreSeeds":"DAK_LastSeedInfo");
  if(!message)return Delivery::Immediate;
  if(message->flags.any(RE::BGSMessage::MessageFlag::kMessageBox,RE::BGSMessage::MessageFlag::kInitialDelay))throw Missing{};
  RE::BSString description;message->GetDescription(description,nullptr);
  RE::BSString formatted;
  using Valid=bool(const char*);using Format=void(RE::BSString*,const char*,...);
  static REL::Relocation<Valid*> valid{REL::ID(21021)};
  static REL::Relocation<Format*> format{REL::ID(11043)};
  auto source=description.c_str()?description.c_str():"";
  if(valid(source)){format(&formatted,source,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0,0.0);description=std::move(formatted);}
  // Same native alias/quest-instance formatter and HUD publisher as the
  // notification branch of vanilla Message.Show; no Papyrus wrapper is called.
  if(auto q=message->ownerQuest){
   using Expand=void(RE::BSString&,RE::TESQuest*,std::uint32_t);
   static REL::Relocation<Expand*> expand{REL::ID(23897)};
   expand(description,q,q->currentInstanceID);
  }
  if(description.c_str()&&description.c_str()[0])RE::SendHUDMessage::ShowHUDMessage(description.c_str(),nullptr,true);
  (void)id;(void)epoch;return Delivery::Immediate;
 }
};
class Engine final:public RE::BSTEventSink<SKSE::CrosshairRefEvent>{
 struct Work {
  Backend backend;Program<Backend> program;std::uint64_t unknownSince{},indexGeneration{};
  Work(State&s,Ref r,std::uint64_t id):backend{s},program(backend,std::move(r),id,s.epoch){}
 };
 State&state;ExecutionDomain&domain;
 std::mutex ingressMutex;std::deque<Ref> ingress;
 std::array<std::optional<Work>,256>slots;std::array<unsigned,256>free{};unsigned freeCount=256;std::vector<unsigned>work;
 std::atomic_uint ingressCount{},retryCount{},workCount{};
 std::uint64_t next{};bool sourceAttached{};bool(*owner)();
 std::atomic_uint64_t received{},completed{},faults{},cancelled{};
 std::atomic_bool accepting{};std::atomic_uint64_t ingressEpoch{1};
 void(*notify)(){};
public:
 Engine(State&s,ExecutionDomain&d,bool(*isOwner)()):state(s),domain(d),owner(isOwner){work.reserve(256);for(unsigned i=0;i<256;++i)free[i]=255-i;}
 void SetAccepting(bool value){accepting=value;}
 void SetWake(void(*f)()){notify=f;}
 bool NeedsPoll(){return ingressCount.load()!=0||retryCount.load()!=0;}
 struct Counts {std::uint64_t received,completed,faults,cancelled;std::size_t pending;};
 Counts Statistics(){return {received.load(),completed.load(),faults.load(),cancelled.load(),std::size_t(ingressCount.load())+workCount.load()};}
 RE::BSEventNotifyControl ProcessEvent(const SKSE::CrosshairRefEvent*e,RE::BSTEventSource<SKSE::CrosshairRefEvent>*)override{
  auto world=ingressEpoch.load();bool added=false;try{if(e&&accepting){std::lock_guard lock(ingressMutex);if(accepting&&world==ingressEpoch){ingress.emplace_back(e->crosshairRef);++received;++ingressCount;added=true;}}if(added&&notify)notify();}catch(...){++faults;}
  return RE::BSEventNotifyControl::kContinue;
 }
 void Attach(){if(!sourceAttached)if(auto source=SKSE::GetCrosshairRefEventSource()){source->AddEventSink(this);sourceAttached=true;}accepting=sourceAttached;}
 void Boundary(){
  accepting=false;std::deque<Ref>release;
  {std::lock_guard lock(ingressMutex);++ingressEpoch;release.swap(ingress);ingressCount=0;}
  for(auto index:work){slots[index]->program.Cancel();slots[index].reset();free[freeCount++]=index;}
  cancelled+=work.size()+release.size();work.clear();workCount=0;retryCount=0;state.Clear();
 }
 void Pump(std::uint64_t activeMs){
  dak::TimeSlice slice;if(!owner()||!state.ready)return;
  ExecutionDomain::TryWrite guard(domain);if(!guard)return;
  while(freeCount&&slice.More()){
   Ref reference;{
    std::lock_guard lock(ingressMutex);if(ingress.empty())break;reference=std::move(ingress.front());ingress.pop_front();--ingressCount;
   }
   auto index=free[--freeCount];slots[index].emplace(state,std::move(reference),++next);work.push_back(index);++workCount;++retryCount;
  }
  unsigned budget=16;
  for(auto i=work.begin();i!=work.end()&&budget&&slice.More();){auto index=*i;auto&w=*slots[index];
   bool deferred=w.program.status==Status::Deferred;
   if(deferred&&w.indexGeneration!=state.generation){w.program.status=Status::Ready;++retryCount;deferred=false;}
   w.indexGeneration=state.generation;
   if(w.program.status==Status::Ready){--budget;w.program.Run(128,[&]{return slice.More();});}
   auto status=w.program.status;
   if(status==Status::Deferred&&!deferred)--retryCount;
   bool remove=status==Status::Complete;
   if(remove)++completed;
   else if(status==Status::Unknown){
    if(!w.unknownSince){w.unknownSince=activeMs?activeMs:1;++faults;}
    if(activeMs>w.unknownSince&&activeMs-w.unknownSince>=10000){++cancelled;remove=true;}
   }
   if(remove){if(status!=Status::Deferred)--retryCount;slots[index].reset();free[freeCount++]=index;--workCount;i=work.erase(i);}else ++i;
  }
 }
};
}
