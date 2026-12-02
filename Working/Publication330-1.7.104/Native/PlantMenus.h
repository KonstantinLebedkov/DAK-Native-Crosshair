#pragma once
#include "GameHost.h"
#include "StrictEngine.h"
#include "NativeScheduler.h"
#include "PlantPolicy.h"
#include <atomic>
#include <map>
namespace dak::game {
// UI/container sinks retain scalar identities only. All game access is on owner.
// No event delivery, VM native marshalling, Frame1 or script continuation here.
struct PlantMenusFixture;
class PlantMenus final:public RE::BSTEventSink<RE::MenuOpenCloseEvent>,public RE::BSTEventSink<RE::TESContainerChangedEvent>{
 friend struct PlantMenusFixture;
 using Clock=std::chrono::steady_clock;using ID=RE::FormID;
 struct Session {std::uint64_t id{},epoch{};ID container{},filter{},oldSeed{};Clock::time_point openedAt{Clock::now()},closedAt{};bool closed{},prepared{},preparing{},valid{},committing{};unsigned checked{};std::vector<ID>allowed;ID decisionSeed{};bool decided{},decisionUnknown{};unsigned decisionCheck{};std::uint64_t decisionRevision{},decisionSerial{};std::atomic_bool added{},finished{};std::atomic_uint64_t revision{};};
 Runtime&runtime;dak::strict::State&state;dak::strict::Scheduler&scheduler;
 std::map<std::uint64_t,std::shared_ptr<Session>>sessions;std::atomic<std::shared_ptr<Session>>active;
 std::atomic<std::shared_ptr<const std::vector<std::shared_ptr<Session>>>> watched;
 std::uint64_t next{},finalized{};bool installed{};
 template<class F>void At(Clock::time_point when,F job,std::function<bool()> allowed={}){scheduler.At(when,[job=std::move(job)]()mutable{try{job();}catch(const std::exception&e){spdlog::error("plant_menu native step aborted: {}; no effect replay",e.what());}catch(...){spdlog::error("plant_menu native step aborted; no effect replay");}},std::move(allowed));}
 bool Alive(const Session&s)const{return s.epoch==runtime.epoch&&!runtime.loading&&!runtime.lifecycle;}
 auto Find(std::uint64_t id){return sessions.find(id);}
 void Later(std::uint64_t id,unsigned ms,void(PlantMenus::*fn)(std::uint64_t)){At(Clock::now()+std::chrono::milliseconds(ms),[this,id,fn]{(this->*fn)(id);});}
 void PublishWatched(){auto copy=std::make_shared<std::vector<std::shared_ptr<Session>>>();for(auto const&[id,s]:sessions)copy->push_back(s);watched.store(std::move(copy));}
 void Retire(std::uint64_t id){auto a=active.load();if(a&&a->id==id)active.store({});auto it=sessions.find(id);if(it!=sessions.end())it->second->finished=true;sessions.erase(id);PublishWatched();}
 static std::vector<ID> Types(RE::TESObjectREFR*container){std::vector<ID>types;if(container)for(auto const&[form,count]:container->GetInventoryCounts([](RE::TESBoundObject&){return true;},true))if(form&&count>0)types.push_back(form->GetFormID());return types;}
 void Prepare(std::uint64_t id){
  auto i=Find(id);if(i==sessions.end())return;auto s=i->second;if(!Alive(*s)){Retire(id);return;}
  if(!Owner())return;
  bool available=false;ID plantFilter{};
  {dak::ExecutionDomain::TryWrite guard(runtime.domain);
   if(guard&&state.ready){auto it=state.containers.find(s->container);
    if(it==state.containers.end()&&!state.indexing)available=true;
    if(it!=state.containers.end())try{
     auto list=state.Resolve<RE::BGSListForm>(it->second.At("flPlanterPlantableItem"));
     available=true;plantFilter=list?list->GetFormID():0;
    }catch(const dak::strict::Deferred&){}catch(const dak::strict::Missing&){available=true;}
   }
  }
  if(!available){
   // Metadata acquisition is independent of the three inventory observations.
   if((!s->closed&&Clock::now()<s->openedAt+std::chrono::seconds(1))||(s->closed&&Clock::now()<s->closedAt+std::chrono::seconds(1))){Later(id,16,&PlantMenus::Prepare);return;}
   spdlog::warn("plant_menu id={} ignored reason=unconfirmed_planter_metadata",id);Retire(id);return;
  }
  s->preparing=true;
  scheduler.Pure([this,id,epoch=s->epoch,plantFilter,menuFilter=s->filter]{
   bool valid=dak::plant::PlantingMenu(menuFilter,plantFilter);
   At(Clock::now(),[this,id,epoch,plantFilter,valid]{Allowed(id,epoch,plantFilter,valid);});
  });
 }
 void Allowed(std::uint64_t id,std::uint64_t epoch,ID filter,bool valid){
  auto it=Find(id);if(it==sessions.end()||it->second->epoch!=epoch||!Alive(*it->second))return;
  if(!valid){Retire(id);return;}
  it->second->valid=true;
  auto list=RE::TESForm::LookupByID<RE::BGSListForm>(filter);if(!list){Retire(id);return;}
  std::vector<ID>allowed;list->ForEachForm([&](RE::TESForm*f){if(f)allowed.push_back(f->GetFormID());return RE::BSContainer::ForEachResult::kContinue;});
  scheduler.Pure([this,id,epoch,allowed=std::move(allowed)]()mutable{
   dak::plant::Distinct(allowed);At(Clock::now(),[this,id,epoch,allowed=std::move(allowed)]()mutable{
    auto it=Find(id);if(it==sessions.end()||it->second->epoch!=epoch||!Alive(*it->second))return;
    auto&s=*it->second;s.prepared=true;s.valid=true;s.allowed=std::move(allowed);
    spdlog::info("plant_menu id={} opened container={:08X} native=true",id,s.container);
   });
  });
 }

 void Observe(std::uint64_t id,unsigned check){
  auto it=Find(id);if(it==sessions.end())return;auto s=it->second;
  if(!Alive(*s)||id<=finalized){Retire(id);return;}
  if(s->committing)return;
  if(s->prepared&&!s->valid){Retire(id);return;}
  auto container=RE::TESForm::LookupByID<RE::TESObjectREFR>(s->container);
  auto revision=s->revision.load();
  dak::plant::Snapshot snapshot;snapshot.readable=container!=nullptr;
  if(container)snapshot.types=Types(container);
  if(s->revision!=revision)snapshot.readable=false;
  auto added=s->added.load();auto epoch=s->epoch;
  scheduler.Pure([this,id,check,epoch,revision,added,snapshot=std::move(snapshot)]()mutable{
   dak::plant::Distinct(snapshot.types);
   At(Clock::now(),[this,id,check,epoch,revision,added,snapshot=std::move(snapshot)]()mutable{
    Decide(id,check,epoch,revision,added,std::move(snapshot));
   });
  });
 }
 void Decide(std::uint64_t id,unsigned check,std::uint64_t epoch,std::uint64_t revision,bool added,dak::plant::Snapshot snapshot){
  auto it=Find(id);if(it==sessions.end())return;auto s=it->second;
  if(s->epoch!=epoch||!Alive(*s)||id<=finalized){Retire(id);return;}
  if(!s->prepared){At(Clock::now()+std::chrono::milliseconds(16),[this,id,check,epoch,revision,added,snapshot=std::move(snapshot)]()mutable{Decide(id,check,epoch,revision,added,std::move(snapshot));});return;}
  if(!s->valid){Retire(id);return;}
  if(s->revision!=revision)snapshot.readable=false;
  auto allowed=s->allowed;auto oldSeed=s->oldSeed;
  scheduler.Pure([this,id,check,epoch,revision,added,oldSeed,allowed=std::move(allowed),snapshot=std::move(snapshot)]{
   auto decision=dak::plant::Decide(snapshot,allowed,added,oldSeed,check);
   At(Clock::now(),[this,id,check,epoch,revision,decision]{Apply(id,check,epoch,revision,decision);});
  });
 }
 void Apply(std::uint64_t id,unsigned check,std::uint64_t epoch,std::uint64_t revision,dak::plant::Choice decision){
  auto it=Find(id);if(it==sessions.end())return;auto s=it->second;
  if(s->epoch!=epoch||!Alive(*s)||id<=finalized){Retire(id);return;}
  if(s->revision!=revision)decision={check==2?dak::plant::Result::Unknown:dak::plant::Result::Wait,0};
  s->checked|=1u<<check;
  if(decision.result==dak::plant::Result::Cancel){spdlog::info("plant_menu id={} complete result=cancel_or_unchanged previous_seed_preserved=true",id);Retire(id);return;}
  if(decision.result==dak::plant::Result::Wait)return;
  s->decided=true;s->decisionSeed=decision.seed;s->decisionUnknown=decision.result==dak::plant::Result::Unknown;s->decisionRevision=revision;s->decisionCheck=check;
  Commit(id,s->decisionSeed,s->decisionUnknown,revision,check,++s->decisionSerial);
 }

 void Commit(std::uint64_t id,ID seed,bool unknown,std::uint64_t revision,unsigned check,std::uint64_t serial){
  auto it=Find(id);if(it==sessions.end())return;auto s=it->second;
  if(!Alive(*s)||id<=finalized){Retire(id);return;}
  if(s->committing||s->decisionSerial!=serial)return;
  if(!unknown&&s->revision!=revision){if(check<2){s->decided=false;return;}seed=0;unknown=true;s->decisionSeed=0;s->decisionUnknown=true;}
  dak::ExecutionDomain::TryWrite guard(runtime.domain);
  if(!guard){At(Clock::now()+std::chrono::milliseconds(16),[this,id,seed,unknown,revision,check,serial]{Commit(id,seed,unknown,revision,check,serial);});return;}
  RE::TESGlobal*known{};RE::TESGlobal*none{};RE::TESObjectREFR*marker{};
  try{known=state.Property<RE::TESGlobal>("DAK_SomethingPlanted");none=state.Property<RE::TESGlobal>("DAK_NoSeeds");if(seed)marker=state.Property<RE::TESObjectREFR>("TGFKhajiitEnabler");}
  catch(...){At(Clock::now()+std::chrono::milliseconds(16),[this,id,seed,unknown,revision,check,serial]{Commit(id,seed,unknown,revision,check,serial);});return;}
  if(!known||!none){spdlog::error("plant_menu id={} commit refused: required global missing",id);Retire(id);return;}
  const char*reason=unknown?"unresolved_after_last_check":"selected";
  auto form=seed?RE::TESForm::LookupByID<RE::TESBoundObject>(seed):nullptr;
  auto alias=dak::strict::Backend{state}.SeedAlias();
  auto backend=dak::strict::Backend{state};int count=0;
  if(seed)try{count=backend.SeedCount(backend.Player(),form);}catch(...){seed=0;unknown=true;reason="inventory_query_failed";}
  s->committing=true;dak::strict::Ref created;
  if(seed&&form&&marker)try{created=marker->PlaceObjectAtMe(form,false);}catch(...){seed=0;unknown=true;reason="reference_creation_failed";spdlog::error("plant_menu id={} reference creation threw; effects not replayed",id);}
  if(seed&&!created){seed=0;form=nullptr;unknown=true;reason="reference_creation_failed";spdlog::error("plant_menu id={} seed reference creation failed; no creation replay",id);}
  if(!Alive(*s)){Retire(id);return;}
  if(alias&&alias->owningQuest){
   // Same native quest clear leaf used by ForceRefIntoAlias before replacement.
   using Clear=void(RE::TESQuest*,RE::BGSBaseAlias*);static REL::Relocation<Clear*> clear{REL::ID(25051)};
   clear(alias->owningQuest,alias);if(created)alias->ForceRefTo(created.get());
  }
  auto old=std::move(state.nativeSeedRef);state.nativeSeedRef=std::move(created);state.nativeSeedReferenceID=state.nativeSeedRef?state.nativeSeedRef->GetFormID():0;state.nativeSeed=seed;
  dak::strict::Backend::Set(known,seed?1.0f:0.0f);
  dak::strict::Backend::Set(none,seed&&count==0?1.0f:0.0f);
  finalized=id;Retire(id);
  if(old)old->SetDelete(true);
  if(unknown)spdlog::warn("plant_menu id={} complete result=unknown reason={} observation={} deadline_ms={} seed=0 alias_cleared={}",id,reason,check+1,dak::plant::delays[check],bool(alias&&alias->owningQuest));
  else spdlog::info("plant_menu id={} complete seed={:08X} reference={:08X} route=native vmReceipt=false",id,seed,state.nativeSeedRef?state.nativeSeedRef->GetFormID():0u);
 }
public:
 PlantMenus(Runtime&r,dak::strict::State&s,dak::strict::Scheduler&j):runtime(r),state(s),scheduler(j){}
 void Attach(){if(installed)return;if(auto ui=RE::UI::GetSingleton()){ui->AddEventSink<RE::MenuOpenCloseEvent>(this);RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink<RE::TESContainerChangedEvent>(this);installed=true;}}
 void Boundary(){for(auto const&[id,s]:sessions)s->finished=true;active.store({});watched.store({});sessions.clear();finalized=++next;}
 RE::BSEventNotifyControl ProcessEvent(const RE::TESContainerChangedEvent*e,RE::BSTEventSource<RE::TESContainerChangedEvent>*)override{
  if(e)if(auto list=watched.load())for(auto const&s:*list)if(e->newContainer==s->container||e->oldContainer==s->container){++s->revision;if(e->newContainer==s->container&&e->oldContainer==0x14&&e->itemCount>0)s->added=true;}
  return RE::BSEventNotifyControl::kContinue;
 }
 RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent*e,RE::BSTEventSource<RE::MenuOpenCloseEvent>*)override try{
  if(!e||!dak::strict::Equal(e->menuName.c_str(),"GiftMenu"))return RE::BSEventNotifyControl::kContinue;
  if(!Owner()||runtime.loading||runtime.lifecycle){spdlog::warn("plant_menu notification ignored: owner/lifecycle unavailable");return RE::BSEventNotifyControl::kContinue;}
  if(e->opening){
   dak::strict::Ref receiver,giver;RE::TESObjectREFR::LookupByHandle(RE::GiftMenu::GetReceiverRefHandle(),receiver);RE::TESObjectREFR::LookupByHandle(RE::GiftMenu::GetGifterRefHandle(),giver);auto filter=RE::GiftMenu::GetFilterList();
   if(!receiver||!giver||giver->GetFormID()!=0x14||!filter)return RE::BSEventNotifyControl::kContinue;
   auto s=std::make_shared<Session>();s->id=++next;s->epoch=runtime.epoch;s->container=receiver->GetFormID();s->filter=filter->GetFormID();
   auto old=Types(receiver.get());if(old.size()==1)s->oldSeed=old.front();sessions[s->id]=s;active.store(s);PublishWatched();
   At(Clock::now(),[this,id=s->id]{Prepare(id);});
  }else if(auto s=active.load()){
   if(!s->closed&&Alive(*s)){s->closed=true;s->closedAt=Clock::now();
    for(unsigned i=0;i<3;++i)At(s->closedAt+std::chrono::milliseconds(dak::plant::delays[i]),[this,id=s->id,i]{Observe(id,i);},[weak=std::weak_ptr<Session>(s)]{auto s=weak.lock();return s&&!s->finished;});
   }
  }
  return RE::BSEventNotifyControl::kContinue;
 }catch(const std::exception&e){spdlog::error("plant_menu notification refused: {}",e.what());return RE::BSEventNotifyControl::kContinue;}catch(...){spdlog::error("plant_menu notification refused");return RE::BSEventNotifyControl::kContinue;}
 std::vector<dak::plant::Saved> Save()const{
  std::vector<dak::plant::Saved>out;auto now=Clock::now();
  for(auto const&[id,s]:sessions)if(s->closed&&!s->committing&&id>finalized){
   auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-s->closedAt).count();
   auto stale=s->decided&&s->decisionRevision!=s->revision.load();
   out.push_back({s->container,s->filter,s->oldSeed,std::uint32_t((std::min)(std::int64_t(1000),elapsed)),s->checked,s->added.load()?1u:0u,s->valid?1u:2u,std::uint32_t(id),stale?0u:s->decisionSeed,s->decided?(stale||s->decisionUnknown?2u:1u):0u,s->decisionCheck,0u});
  }return out;
 }
 void Restore(const std::vector<dak::plant::Saved>&saved){
  for(auto const&v:saved){
   if(!v.container||!v.filter)continue;
   auto s=std::make_shared<Session>();s->id=++next;s->epoch=runtime.epoch;s->container=v.container;s->filter=v.filter;s->oldSeed=v.oldSeed;s->closed=true;s->closedAt=Clock::now()-std::chrono::milliseconds((std::min)(v.elapsed,1000u));s->checked=v.checked&7;s->added=v.added!=0;s->valid=v.closed==1;s->decided=v.decision==1||v.decision==2;s->decisionSeed=v.decisionSeed;s->decisionUnknown=v.decision==2;s->decisionCheck=(std::min)(v.decisionCheck,2u);s->decisionRevision=0;s->decisionSerial=1;
   sessions[s->id]=s;PublishWatched();
   if(s->valid&&s->decided){
    s->prepared=true;At(Clock::now(),[this,id=s->id,seed=s->decisionSeed,unknown=s->decisionUnknown,check=s->decisionCheck]{Commit(id,seed,unknown,0,check,1);});
   }else{
    if(s->valid)At(Clock::now(),[this,id=s->id,epoch=s->epoch,filter=s->filter]{Allowed(id,epoch,filter,true);});
    else At(Clock::now(),[this,id=s->id]{Prepare(id);});
    for(unsigned i=0;i<3;++i)if(!(s->checked&(1u<<i)))At(s->closedAt+std::chrono::milliseconds(dak::plant::delays[i]),[this,id=s->id,i]{Observe(id,i);},[weak=std::weak_ptr<Session>(s)]{auto s=weak.lock();return s&&!s->finished;});
   }
  }
 }
};
}
