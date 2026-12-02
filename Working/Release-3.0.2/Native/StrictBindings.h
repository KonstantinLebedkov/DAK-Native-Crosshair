#pragma once
#include "StrictEngine.h"
#include <set>
namespace dak::strict {
// This adapter runs only for binding/init/load, not from event reception,
// Program, Backend or a native continuation. It builds pointer/slot metadata;
// it does not cache LastSeed, globals or planter values.
class Bindings {
 struct Notice {ObjectPtr object;RE::VMHandle handle;};
 State&state;ExecutionDomain&domain;
 std::mutex mutex;std::deque<Notice> notices;std::set<Object*> queued;
 std::atomic_uint64_t bindingEpoch{1};std::atomic_bool bootstrap{};
 RE::BGSRefAlias*pendingReceiver{};ObjectPtr pendingRoot;
 static bool Is(const ObjectPtr&o,std::string_view n){
  for(auto t=o->GetTypeInfo();t;t=t->GetParent())if(Equal(t->GetName(),n))return true;return false;
 }
 static Slots Capture(ObjectPtr object){
  Slots result;result.object=std::move(object);
  for(auto t=result.object->GetTypeInfo();t;t=t->GetParent()){
   auto props=t->GetPropertyIter();
   for(std::uint32_t i=0;i<t->GetNumProperties();++i){
    auto&p=props[i];auto name=std::string_view(p.name.c_str());
    if(!Equal(name,"BYOHPlanterSoil")&&!Equal(name,"LastSeed")&&!Equal(name,"LastSeedRef")&&!Equal(name,"DAK_NoSeeds")&&!Equal(name,"DAK_ReadyToHarvest")&&!Equal(name,"DAK_PlanterShowMessages")&&!Equal(name,"DAK_NoMoreSeeds")&&!Equal(name,"DAK_LastSeedInfo")&&!Equal(name,"PlanterContainer")&&!Equal(name,"plantedFloraRef"))continue;
    if(p.info.autoVarIndex==UINT32_MAX)continue;
    if(auto slot=result.object->GetProperty(p.name))result.properties.try_emplace(p.name.c_str(),slot);
   }
  }return result;
 }
 void Queue(ObjectPtr o,RE::VMHandle h,std::uint64_t expected=0){std::lock_guard lock(mutex);if(expected&&bindingEpoch.load()!=expected)return;if(queued.insert(o.get()).second)notices.push_back({std::move(o),h});if(notify)notify();}
public:
 std::function<void(std::function<void()>)> pure;
 void(*notify)(){};
 static bool RelevantType(RE::BSScript::ObjectTypeInfo*t){for(;t;t=t->GetParent())if(Equal(t->GetName(),"DAK_AddonsCollectionQuestScript")||Equal(t->GetName(),"BYOHPlanterSoilScript")||Equal(t->GetName(),"BYOHPlanterContainerScript"))return true;return false;}
 bool Pending(){std::lock_guard lock(mutex);return !notices.empty()||bool(pendingRoot)||bootstrap.load();}
 Bindings(State&s,ExecutionDomain&d):state(s),domain(d){}
 void NoticeBound(ObjectPtr object,RE::VMHandle handle,std::uint64_t expected=0)noexcept{
  if(!object||(!Is(object,"DAK_AddonsCollectionQuestScript")&&!Is(object,"BYOHPlanterSoilScript")&&!Is(object,"BYOHPlanterContainerScript")))return;
  try{Queue(std::move(object),handle,expected);}catch(...){}
 }
 // Invoked by native AttachNative from init/load, outside crosshair.
 bool Attach(RE::BSScript::Internal::VirtualMachine&vm,RE::BGSRefAlias*alias){
  if(!alias)return false;auto policy=vm.GetObjectHandlePolicy();
  ObjectPtr root;auto handle=policy->GetHandleForObject(RE::BGSRefAlias::VMTYPEID,alias);
  if(!vm.FindBoundObject(handle,"DAK_AddonsCollectionQuestScript",root)||!root)return false;
  {std::lock_guard lock(mutex);if(pendingRoot==root)return true;pendingReceiver=alias;pendingRoot=root;}
  // The locked snapshot must use the owner/VM binding context. Filtering is
  // pure metadata work and runs on the native worker with retained type roots.
  std::vector<Notice> snapshot;
  {RE::BSSpinLockGuard lock(vm.attachedScriptsLock);for(auto const&[h,list]:vm.attachedScripts)for(auto const&o:list)if(o.get())snapshot.push_back({ObjectPtr(o.get()),h});}
  auto world=bindingEpoch.load();bootstrap=true;state.indexing=true;
  auto filter=[this,world,snapshot=std::move(snapshot)]{
   {ExecutionDomain::Read guard(domain);for(auto const&notice:snapshot)if(bindingEpoch.load()==world)NoticeBound(notice.object,notice.handle,world);}
   if(bindingEpoch.load()==world){bootstrap=false;if(notify)notify();}
  };
  if(pure)pure(std::move(filter));else filter();return true;
 }
 void Clear(){std::deque<Notice> release;ObjectPtr root;{std::lock_guard lock(mutex);++bindingEpoch;bootstrap=false;release.swap(notices);queued.clear();root=std::move(pendingRoot);pendingReceiver=nullptr;}}
 void Pump(RE::BSScript::Internal::VirtualMachine&vm){
  std::deque<Notice> batch;ObjectPtr root;RE::BGSRefAlias*receiver{};
  {std::lock_guard lock(mutex);if(notices.empty()&&!pendingRoot){auto indexing=bootstrap.load();if(state.indexing!=indexing){state.indexing=indexing;++state.generation;}return;}
   batch.swap(notices);queued.clear();root=std::move(pendingRoot);receiver=std::exchange(pendingReceiver,nullptr);
  }
  // Only metadata and native handle resolution happen here. Never dispatch.
  // Pump is an independent binding service; crosshair cannot request VM work.
  ExecutionDomain::TryWrite access(domain);if(!access){
   std::lock_guard lock(mutex);batch.insert(batch.end(),std::make_move_iterator(notices.begin()),std::make_move_iterator(notices.end()));notices=std::move(batch);queued.clear();for(auto const&notice:notices)queued.insert(notice.object.get());
   if(root){pendingRoot=std::move(root);pendingReceiver=receiver;}return;
  }
  state.emptyHandle=vm.GetObjectHandlePolicy()->EmptyHandle();
  if(root){state.root=Capture(std::move(root));state.receiver=receiver;
   for(auto const&[n,v]:state.root.properties)if(v->IsObject())if(auto o=v->GetObject())batch.push_back({o,o->GetHandle()});
  }
  // Resolve outside engine metadata/attached-script locks. Mapping contains
  // FormIDs, not unowned native pointers. Live object slots retain their roots.
  unsigned budget=96;auto deadline=std::chrono::steady_clock::now()+std::chrono::microseconds(500);
  while(!batch.empty()&&budget--&&std::chrono::steady_clock::now()<deadline){auto notice=std::move(batch.front());batch.pop_front();
   auto&o=notice.object;if(!o||!o->IsValid())continue;
   if(Is(o,"DAK_AddonsCollectionQuestScript")){
    if(state.root.object==o)for(auto const&[n,v]:state.root.properties)if(v->IsObject())if(auto child=v->GetObject())Queue(child,child->GetHandle());
    continue;
   }
   RE::VMTypeID type{};bool native=false;
   for(auto t=o->GetTypeInfo();t;t=t->GetParent())if(vm.GetTypeIDForScriptObject(t->GetName(),type)){native=true;break;}
   if(!native||type>=139)continue;
   auto policy=vm.GetObjectHandlePolicy();if(!policy->IsHandleObjectAvailable(notice.handle))continue;
   auto form=static_cast<RE::TESForm*>(policy->GetObjectForHandle(type,notice.handle));if(!form)continue;
   state.forms[o.get()]={form->GetFormID(),notice.handle};
   Slots*slots=nullptr;
   if(Is(o,"BYOHPlanterSoilScript"))slots=&state.soil.insert_or_assign(form->GetFormID(),Capture(o)).first->second;
   if(Is(o,"BYOHPlanterContainerScript"))slots=&state.containers.insert_or_assign(form->GetFormID(),Capture(o)).first->second;
   // Native property wrappers need not appear in attachedScripts themselves.
   if(slots)for(auto const&[n,v]:slots->properties)if(v->IsObject())if(auto child=v->GetObject())Queue(child,child->GetHandle());
  }
  while(!batch.empty()){auto notice=std::move(batch.front());batch.pop_front();Queue(std::move(notice.object),notice.handle);}
  std::set<Object*> retained;
  auto keep=[&](const Slots&s){for(auto const&[n,v]:s.properties)if(v->IsObject())if(auto o=v->GetObject())retained.insert(o.get());};
  keep(state.root);for(auto const&[id,s]:state.soil)keep(s);for(auto const&[id,s]:state.containers)keep(s);
  std::erase_if(state.forms,[&](auto const&entry){return !retained.contains(entry.first);});
  state.indexing=Pending();++state.generation;state.ready=bool(state.receiver&&state.root.object);
 }
};
}
