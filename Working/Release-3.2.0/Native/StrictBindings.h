#pragma once
#include "StrictEngine.h"
#include "BindingCleanup.h"
#include "TimeSlice.h"
#include <set>
#include <list>
namespace dak::strict {
// Indexing is separate from crosshair. No VM bootstrap is initiated by a crosshair continuation.
class Bindings {
 struct Notice {ObjectPtr object;RE::VMHandle handle;};
 State&state;ExecutionDomain&domain;
 std::mutex mutex;std::list<Notice>notices,backlog;std::set<Object*>queued;
 std::atomic_uint64_t bindingEpoch{1},revision{1};std::atomic_bool bootstrap{},bootstrapRetry{};
 RE::BGSRefAlias*pendingReceiver{};ObjectPtr pendingRoot;
 std::mutex resultMutex;std::shared_ptr<CleanupResult>inbox;
 std::atomic_bool resultReady{};unsigned phase=6;std::size_t commit{};
 std::shared_ptr<CleanupSnapshot>snapshot;std::shared_ptr<CleanupResult>result;
 std::optional<RE::FormID>slotCursor;Object*formCursor{};bool dirty{};
 static bool Is(const ObjectPtr&o,std::string_view n){
  for(auto t=o->GetTypeInfo();t;t=t->GetParent())if(Equal(t->GetName(),n))return true;return false;
 }
 static Slots Capture(ObjectPtr object){
  Slots result;result.object=std::move(object);
  for(auto t=result.object->GetTypeInfo();t;t=t->GetParent()){
   auto props=t->GetPropertyIter();
   for(std::uint32_t i=0;i<t->GetNumProperties();++i){
    auto&p=props[i];auto name=std::string_view(p.name.c_str());
    if(!Equal(name,"BYOHPlanterSoil")&&!Equal(name,"LastSeed")&&!Equal(name,"LastSeedRef")&&!Equal(name,"DAK_NoSeeds")&&!Equal(name,"DAK_ReadyToHarvest")&&!Equal(name,"DAK_PlanterShowMessages")&&!Equal(name,"DAK_NoMoreSeeds")&&!Equal(name,"DAK_LastSeedInfo")&&!Equal(name,"PlanterContainer")&&!Equal(name,"plantedFloraRef")&&!Equal(name,"plantedItem")&&!Equal(name,"flPlanterPlantableItem")&&!Equal(name,"TGFKhajiitEnabler")&&!Equal(name,"DAK_SomethingPlanted"))continue;
    if(p.info.autoVarIndex==UINT32_MAX)continue;
    if(auto slot=result.object->GetProperty(p.name))result.properties.try_emplace(p.name.c_str(),slot);
   }
  }return result;
 }

 void Queue(ObjectPtr o,RE::VMHandle h,std::uint64_t expected=0){
  bool added=false;{
   std::lock_guard lock(mutex);if(expected&&bindingEpoch.load()!=expected)return;
   ++revision;auto [i,inserted]=queued.insert(o.get());
   if(inserted){try{notices.push_back({std::move(o),h});added=true;}catch(...){queued.erase(i);throw;}}
  }if(added&&notify)notify();
 }
 void Keep(const Slots&s){for(auto const&[n,v]:s.properties)if(v->IsObject())if(auto o=PeekObject(*v))snapshot->retained.push_back(reinterpret_cast<std::uintptr_t>(o));}
 void ResetCleanup(){
  // Only plain identity vectors are released on the metadata executor.
  if(snapshot||result){auto oldSnapshot=std::move(snapshot);auto oldResult=std::move(result);
   if(pure)pure([a=std::move(oldSnapshot),b=std::move(oldResult)]{});
  }phase=6;slotCursor.reset();formCursor=nullptr;commit=0;
 }
 void Clean(dak::TimeSlice&slice){
  if(phase==4){
   if(!resultReady.load())return;
   {std::lock_guard lock(resultMutex);result=std::move(inbox);resultReady=false;}
   if(!result||!CurrentCleanup(*result,bindingEpoch.load(),revision.load())){ResetCleanup();dirty=true;}
   else{phase=5;commit=0;}
  }
  if(phase==6){if(!dirty)return;dirty=false;snapshot=std::make_shared<CleanupSnapshot>();snapshot->epoch=bindingEpoch;snapshot->revision=revision;phase=0;}
  if(phase!=4&&phase!=6&&((snapshot&&snapshot->revision!=revision.load())||(result&&!CurrentCleanup(*result,bindingEpoch.load(),revision.load())))){ResetCleanup();dirty=true;return;}
  while(slice.More()){
   if(phase==0){Keep(state.root);phase=1;}
   else if(phase==1||phase==2){auto&slots=phase==1?state.soil:state.containers;auto i=slotCursor?slots.upper_bound(*slotCursor):slots.begin();
    if(i==slots.end()){slotCursor.reset();++phase;continue;}slotCursor=i->first;Keep(i->second);
   }else if(phase==3){auto i=formCursor?state.forms.upper_bound(formCursor):state.forms.begin();
    if(i==state.forms.end()){
     auto data=std::move(snapshot);phase=4;auto epoch=bindingEpoch.load();
     auto compute=[this,data=std::move(data),epoch]{std::shared_ptr<CleanupResult>out;try{out=std::make_shared<CleanupResult>(Prune(*data));}catch(...){}
      {std::lock_guard lock(resultMutex);if(bindingEpoch.load()!=epoch)return;inbox=std::move(out);resultReady=true;}
      if(notify)notify();};
     if(pure)pure(std::move(compute));else compute();return;
    }formCursor=i->first;snapshot->forms.push_back(reinterpret_cast<std::uintptr_t>(i->first));
   }else if(phase==5){
    if(!CurrentCleanup(*result,bindingEpoch.load(),revision.load())){ResetCleanup();dirty=true;return;}
    if(commit==result->remove.size()){ResetCleanup();return;}
    state.forms.erase(reinterpret_cast<Object*>(result->remove[commit++]));
   }else return;
  }
 }
public:
 std::function<void(std::function<void()>)>pure;void(*notify)(){};
 static bool RelevantType(RE::BSScript::ObjectTypeInfo*t){for(;t;t=t->GetParent())if(Equal(t->GetName(),"DAK_AddonsCollectionQuestScript")||Equal(t->GetName(),"BYOHPlanterSoilScript")||Equal(t->GetName(),"BYOHPlanterContainerScript"))return true;return false;}
 bool Pending(){std::lock_guard lock(mutex);return !notices.empty()||!backlog.empty()||bool(pendingRoot)||bootstrap.load()||resultReady.load()||(phase==6&&dirty)||(phase<4||phase==5);}
 Bindings(State&s,ExecutionDomain&d):state(s),domain(d){}
 void NoticeBound(ObjectPtr object,RE::VMHandle handle,std::uint64_t expected=0)noexcept{
  if(!object||!RelevantType(object->GetTypeInfo()))return;try{Queue(std::move(object),handle,expected);}catch(...){}
 }
 template<class Machine>bool Attach(Machine&vm,RE::BGSRefAlias*alias){
  if(!alias)return false;auto policy=vm.GetObjectHandlePolicy();ObjectPtr root;
  auto handle=policy->GetHandleForObject(RE::BGSRefAlias::VMTYPEID,alias);
  if(!vm.FindBoundObject(handle,"DAK_AddonsCollectionQuestScript",root)||!root)return false;
  ObjectPtr release;auto world=bindingEpoch.load();{
   std::lock_guard lock(mutex);if(pendingRoot==root)return true;
   release=std::move(pendingRoot);pendingReceiver=alias;pendingRoot=std::move(root);++revision;bootstrap=true;
  }
  if(!state.indexing){state.indexing=true;++state.generation;}
  StartBootstrap(vm,world);if(notify)notify();return true;
 }
private:
 struct BootstrapEnd {
  Bindings&owner;std::uint64_t world;bool success{};
  ~BootstrapEnd(){bool wake=false;{
   std::lock_guard lock(owner.mutex);if(owner.bindingEpoch.load()==world){
    if(success)owner.bootstrap=false;else owner.bootstrapRetry=true;wake=true;
   }
  }if(wake&&owner.notify)owner.notify();}
 };
 template<class Machine>void StartBootstrap(Machine&vm,std::uint64_t world){
  // VM table capture/pinning is protected by its native lock, on metadata worker.
  // This job never accesses live fields/forms or dispatches script execution.
  auto capture=[this,&vm,world]{BootstrapEnd finish{*this,world};
   std::vector<Notice>copy;
   {RE::BSSpinLockGuard lock(vm.attachedScriptsLock);if(bindingEpoch.load()!=world)return;
    for(auto const&[h,list]:vm.attachedScripts){if(bindingEpoch.load()!=world)break;for(auto const&o:list)if(o.get()&&RelevantType(o->GetTypeInfo()))copy.push_back({ObjectPtr(o.get()),h});}
   }
   for(auto&n:copy){if(bindingEpoch.load()!=world)return;
    // Bound metadata read sections; never fence the whole filter loop.
    {ExecutionDomain::Read guard(domain);NoticeBound(std::move(n.object),n.handle,world);}
   }
   finish.success=true;
  };
  try{if(pure)pure(std::move(capture));else capture();}
  catch(...){if(bindingEpoch.load()==world)bootstrapRetry=true;if(notify)notify();}
 }
public:

 void Clear(){std::list<Notice>release;ObjectPtr root;std::set<Object*>keys;std::shared_ptr<CleanupResult>old;
  {std::lock_guard lock(mutex);++bindingEpoch;++revision;bootstrap=false;bootstrapRetry=false;release.splice(release.end(),notices);release.splice(release.end(),backlog);keys.swap(queued);root=std::move(pendingRoot);pendingReceiver=nullptr;}
  {std::lock_guard lock(resultMutex);old=std::move(inbox);resultReady=false;}
  ResetCleanup();dirty=false;
 }
 template<class Machine>void Pump(Machine&vm){
  dak::TimeSlice slice;if(bootstrapRetry.exchange(false))StartBootstrap(vm,bindingEpoch.load());
  ExecutionDomain::TryWrite access(domain);if(!access)return;
  ObjectPtr root;RE::BGSRefAlias*receiver{};
  {std::lock_guard lock(mutex);backlog.splice(backlog.end(),notices);root=std::move(pendingRoot);receiver=std::exchange(pendingReceiver,nullptr);}
  bool changed=false;state.emptyHandle=vm.GetObjectHandlePolicy()->EmptyHandle();
  if(root){state.root=Capture(std::move(root));state.receiver=receiver;changed=true;dirty=true;
   for(auto const&[n,v]:state.root.properties)if(v->IsObject())if(auto o=v->GetObject())Queue(o,o->GetHandle());
  }
  unsigned budget=96;
  while(!backlog.empty()&&budget--&&slice.More()){
   auto notice=std::move(backlog.front());backlog.pop_front();
   {std::lock_guard lock(mutex);queued.erase(notice.object.get());}
   auto&o=notice.object;if(!o||!o->IsValid())continue;dirty=true;changed=true;
   if(Is(o,"DAK_AddonsCollectionQuestScript")){
    if(state.root.object==o)for(auto const&[n,v]:state.root.properties)if(v->IsObject())if(auto child=v->GetObject())Queue(child,child->GetHandle());continue;
   }
   RE::VMTypeID type{};bool native=false;
   for(auto t=o->GetTypeInfo();t;t=t->GetParent())if(vm.GetTypeIDForScriptObject(t->GetName(),type)){native=true;break;}
   if(!native||type>=139)continue;auto policy=vm.GetObjectHandlePolicy();if(!policy->IsHandleObjectAvailable(notice.handle))continue;
   auto form=static_cast<RE::TESForm*>(policy->GetObjectForHandle(type,notice.handle));if(!form)continue;
   state.forms[o.get()]={form->GetFormID(),notice.handle};Slots*slots=nullptr;
   if(Is(o,"BYOHPlanterSoilScript"))slots=&state.soil.insert_or_assign(form->GetFormID(),Capture(o)).first->second;
   if(Is(o,"BYOHPlanterContainerScript"))slots=&state.containers.insert_or_assign(form->GetFormID(),Capture(o)).first->second;
   if(slots)for(auto const&[n,v]:slots->properties)if(v->IsObject())if(auto child=v->GetObject())Queue(child,child->GetHandle());
  }
  bool queuePending;{std::lock_guard lock(mutex);queuePending=!notices.empty()||!backlog.empty()||bool(pendingRoot)||bootstrap.load();}
  if(!queuePending)Clean(slice);
  if(state.indexing!=queuePending){state.indexing=queuePending;changed=true;}
  if(changed)++state.generation;state.ready=bool(state.receiver&&state.root.object);
 }
};
}
