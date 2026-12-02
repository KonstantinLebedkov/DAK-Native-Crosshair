#include "PlantMenus.h"
#include "SDKFrameFixture.h"
#include <condition_variable>
using namespace dak::game;
namespace dak::game {
struct PlantMenusFixture {
 static std::uint64_t Open(PlantMenus&menu,RE::FormID container=77){
  auto s=std::make_shared<PlantMenus::Session>();s->id=++menu.next;s->epoch=menu.runtime.epoch;s->container=container;s->filter=88;s->prepared=s->valid=s->closed=true;s->closedAt=PlantMenus::Clock::now();s->allowed={11,22};menu.sessions[s->id]=s;menu.active.store(s);menu.PublishWatched();return s->id;
 }
 static std::uint64_t Revision(PlantMenus&m,std::uint64_t id){return m.sessions.at(id)->revision;}
 static bool Added(PlantMenus&m,std::uint64_t id){return m.sessions.at(id)->added;}
 static bool Has(PlantMenus&m,std::uint64_t id){return m.sessions.contains(id);}
 static void Cancel(PlantMenus&m,std::uint64_t id){m.Decide(id,0,m.runtime.epoch,Revision(m,id),false,{{11},true});}
 static void Wait(PlantMenus&m,std::uint64_t id){m.Decide(id,0,m.runtime.epoch,Revision(m,id),true,{{11,22},true});}
 static void CacheDecision(PlantMenus&m,std::uint64_t id){auto&s=*m.sessions.at(id);s.checked=7;s.added=true;s.decided=true;s.decisionSeed=22;s.decisionCheck=2;s.decisionSerial=1;}
 static void NewerCommitted(PlantMenus&m,std::uint64_t id){m.finalized=id;}
};
}
int main()try{
 engineServices();Runtime runtime;runtime.loading=false;runtime.ready=true;dak::strict::State state;state.nativeSeed=22;
 std::mutex mutex;std::condition_variable ready;std::deque<std::function<void()>>jobs;
 dak::strict::Scheduler scheduler([&](auto job){{std::lock_guard lock(mutex);jobs.push_back(std::move(job));}ready.notify_one();},[]{return false;},[]{return false;});
 PlantMenus menu(runtime,state,scheduler);
 auto pump=[&]{std::function<void()>job;{std::unique_lock lock(mutex);check(ready.wait_for(lock,std::chrono::seconds(3),[&]{return !jobs.empty();}),"owner callback posted from actual metadata worker");job=std::move(jobs.front());jobs.pop_front();}job();};
 RE::MenuOpenCloseEvent unrelated;unrelated.menuName="InventoryMenu";unrelated.opening=true;
 check(menu.ProcessEvent(&unrelated,nullptr)==RE::BSEventNotifyControl::kContinue,"unrelated native menu passes through without engine reads");
 auto a=PlantMenusFixture::Open(menu);RE::TESContainerChangedEvent change{};change.oldContainer=0x14;change.newContainer=77;change.baseObj=11;change.itemCount=5;
 menu.ProcessEvent(&change,nullptr);check(PlantMenusFixture::Added(menu,a)&&PlantMenusFixture::Revision(menu,a)==1,"real native container event records a multi-quantity seed transfer");
 change.oldContainer=77;change.newContainer=0x14;menu.ProcessEvent(&change,nullptr);check(PlantMenusFixture::Added(menu,a)&&PlantMenusFixture::Revision(menu,a)==2,"refund retains selection evidence and advances revision");
 change.oldContainer=1;change.newContainer=2;menu.ProcessEvent(&change,nullptr);check(PlantMenusFixture::Revision(menu,a)==2,"unrelated container ignored");
 PlantMenusFixture::Wait(menu,a);pump();check(PlantMenusFixture::Has(menu,a)&&state.nativeSeed==22,"ambiguous early snapshot retains transaction and previous seed");
 auto saved=menu.Save();check(saved.size()==1&&saved[0].added==1&&(saved[0].checked&1),"actual service serializes pending identity/addition/check progress");
 auto b=PlantMenusFixture::Open(menu,78);PlantMenusFixture::Cancel(menu,b);pump();check(!PlantMenusFixture::Has(menu,b)&&state.nativeSeed==22,"actual asynchronous cancellation preserves native LastSeed");
 auto c=PlantMenusFixture::Open(menu,79);PlantMenusFixture::Cancel(menu,c);menu.Boundary();pump();check(!PlantMenusFixture::Has(menu,c)&&state.nativeSeed==22,"worker result cannot cross a cancelled world");
 menu.Restore(saved);check(menu.Save().size()==1,"pending save restores before metadata classification");menu.Boundary();
 // Flush already posted restore callback: finds no session, performs no engine access.
 pump();
 auto d=PlantMenusFixture::Open(menu,80);PlantMenusFixture::Wait(menu,d);auto e=PlantMenusFixture::Open(menu,81);PlantMenusFixture::NewerCommitted(menu,e);pump();check(!PlantMenusFixture::Has(menu,d),"older result cannot overwrite newer completed operation");
 menu.Boundary();auto pending=PlantMenusFixture::Open(menu,82);PlantMenusFixture::CacheDecision(menu,pending);auto held=menu.Save();check(held.size()==1&&held[0].checked==7&&held[0].decisionSeed==22&&held[0].decision==1,"commit waiting for field fence survives save with all observations consumed");menu.Boundary();menu.Restore(held);check(menu.Save()[0].decisionSeed==22,"restore retains exact pre-effect decision rather than losing it");menu.Boundary();pump();
 std::cout<<"PASS production PlantMenus native ingress, worker/main handoff, cancel/refund evidence, pending save restore, stale world and newer-operation guards; no Skyrim execution\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
