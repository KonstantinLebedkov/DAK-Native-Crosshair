#include "StrictProgram.h"
#include "StrictIngress.h"
#include <vector>
#include <memory>
#include <string>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <algorithm>
using namespace dak::strict;
void check(bool v,const char*m){if(!v)throw std::runtime_error(m);}
struct Node{int base{};};
struct Host {
 using Ref=std::shared_ptr<Node>;using Form=int;using Alias=int;using Actor=int;
 Ref last,seedRef,container,flora;Form seed{7};float show{},ready{},noSeeds{};int count{2};
 unsigned aliasEffects{},messageEffects{};bool showThrows{},forceThrows{},immediate{};
 std::vector<std::string>trace;std::function<void(std::uint64_t,std::uint64_t)>inlineUI;
 void log(const std::string&x){trace.push_back(x);}
 Ref LastRef(){log("LastRef.read");return last;}void LastRef(Ref r){log("LastRef.write");last=std::move(r);}
 Form Base(Ref r){log("Base.read");return r->base;}Form PlanterBase(){log("PlanterBase.read");return 10;}
 Form LastSeed(){log("LastSeed.read:"+std::to_string(seed));return seed;}
 Alias SeedAlias(){log("SeedAlias.resolve");return 3;}Ref LastSeedRef(){log("LastSeedRef.read");return seedRef;}
 void ForceSeedAlias(Alias,Ref){log("ForceRef.effect");++aliasEffects;if(forceThrows)throw std::runtime_error("after effect");}
 float ShowMessages(){log("ShowMessages.read");return show;}
 Actor Player(){log("Player.get");return 1;}
 int SeedCount(Actor,Form s){log("SeedCount.read:"+std::to_string(s));return count;}
 bool Greater(float a,float b){return a>b;}bool NotEqual(float a,float b){return a!=b;}
 Delivery Show(Message m,std::uint64_t id,std::uint64_t epoch){log(m==Message::NoMoreSeeds?"Show.noMore":"Show.lastSeed");++messageEffects;if(showThrows)throw std::runtime_error("UI publication unknown");if(inlineUI)inlineUI(id,epoch);return immediate?Delivery::Immediate:Delivery::Pending;}
 void NoSeeds(float n){log("NoSeeds.write");noSeeds=n;}
 Ref Container(Ref){log("Container.read");return container;}Ref PlantedFlora(Ref){log("Flora.read");return flora;}
 float ReadyToHarvest(){log("Ready.read");return ready;}void ReadyToHarvest(float n){log("Ready.write");ready=n;}
};
// Independent PSC-shaped reference at CONTROLLED backend boundaries.
void reference(Host&h,Host::Ref r){
 if(r==h.LastRef())return;
 if(r){
  auto base=h.Base(r);auto soil=h.PlanterBase();
  if(base==soil){
   if(h.LastSeed()){
    auto alias=h.SeedAlias();auto seedRef=h.LastSeedRef();h.ForceSeedAlias(alias,seedRef);
    if(h.Greater(h.ShowMessages(),0.0f)){auto player=h.Player();auto seed=h.LastSeed();auto count=h.SeedCount(player,seed);h.Show(count==0?Message::NoMoreSeeds:Message::LastSeedInfo,1,1);}
    auto player=h.Player();auto seed=h.LastSeed();auto count=h.SeedCount(player,seed);h.NoSeeds(count==0?1.0f:0.0f);
   }
   h.LastRef(r);auto cont=h.Container(h.LastRef());
   if(cont&&h.PlantedFlora(cont)){if(h.NotEqual(h.ReadyToHarvest(),1.0f))h.ReadyToHarvest(1.0f);return;}
   if(h.NotEqual(h.ReadyToHarvest(),0.0f))h.ReadyToHarvest(0.0f);return;
  }
 }
 if(h.LastRef())h.LastRef({});
 if(h.NotEqual(h.ReadyToHarvest(),0.0f))h.ReadyToHarvest(0.0f);
}
int main(){try{
 unsigned cases{};
 for(int target=0;target<3;++target)for(bool seed:{false,true})for(bool messages:{false,true})for(bool cont:{false,true})for(bool flora:{false,true})for(float ready:{0.0f,1.0f,2.0f})for(int inventory:{0,2}){
  Host a;a.last=std::make_shared<Node>(Node{20});a.seed=seed?7:0;a.show=messages?1.0f:0.0f;a.ready=ready;a.count=inventory;a.immediate=true;
  if(cont)a.container=std::make_shared<Node>(Node{30});if(flora)a.flora=std::make_shared<Node>(Node{40});
  Host b=a;Host::Ref r=target?std::make_shared<Node>(Node{target==2?10:20}):Host::Ref{};
  Program p(a,r,1,1);auto state=p.Run();if(state==Status::WaitingUI){check(p.AcknowledgeUI(1,1),"native UI acknowledgement");state=p.Run();}
  reference(b,r);check(state==Status::Complete&&a.trace==b.trace&&a.last==b.last&&a.ready==b.ready&&a.noSeeds==b.noSeeds,"policy parity at native backend boundary");++cases;
 }
 {Host h;h.last=std::make_shared<Node>();Program p(h,h.last,1,1);check(p.Run()==Status::Complete&&h.trace==std::vector<std::string>{"LastRef.read"},"same-reference guard preserved");}
 {Host h;h.show=1;auto r=std::make_shared<Node>(Node{10});Program p(h,r,7,9);check(p.Run()==Status::WaitingUI,"UI barrier");
  check(h.last!=r&&h.noSeeds==0&&h.aliasEffects==1,"no suffix before UI");
  h.seed=99;h.count=0;check(!p.AcknowledgeUI(8,9)&&!p.AcknowledgeUI(7,8),"wrong UI ticket/world refused");
  check(p.AcknowledgeUI(7,9)&&p.Run()==Status::Complete&&h.last==r&&h.noSeeds==1&&h.aliasEffects==1,"native suffix resumes without prefix replay");
  check(std::find(h.trace.begin(),h.trace.end(),"SeedCount.read:99")!=h.trace.end(),"LastSeed re-read after UI");
  check(!p.AcknowledgeUI(7,9),"duplicate completion refused");
 }
 {Host h;h.show=1;auto r=std::make_shared<Node>(Node{10});Program p(h,r,1,1);h.inlineUI=[&](auto id,auto epoch){check(p.AcknowledgeUI(id,epoch),"inline UI completion");};check(p.Run()==Status::Complete&&h.aliasEffects==1,"inline completion safe");}
 {Host h;h.show=1;auto r=std::make_shared<Node>(Node{10});Program p(h,r,1,1);check(p.Run()==Status::WaitingUI,"UI pending before world cancellation");p.Cancel();check(!p.AcknowledgeUI(1,1)&&p.Run()==Status::Cancelled&&h.last!=r,"late UI cannot resurrect cancelled native suffix");}
 for(bool dialogFault:{false,true}){Host h;h.show=1;h.showThrows=dialogFault;h.forceThrows=!dialogFault;auto r=std::make_shared<Node>(Node{10});Program p(h,r,1,1);
  check(p.Run()==Status::Unknown,"post-entry unknown retained");auto effects=h.aliasEffects+h.messageEffects;p.Run();
  check(effects==h.aliasEffects+h.messageEffects&&!p.AcknowledgeUI(1,1),"unknown does not replay/accept late UI");p.Cancel();check(p.Run()==Status::Cancelled,"explicit native cancellation");
 }
 {bool owner=false;unsigned calls=0;std::vector<std::uint64_t>ids;std::vector<Host::Ref>refs;
  auto factory=[&](Host::Ref r,std::uint64_t id,std::uint64_t){++calls;ids.push_back(id);refs.push_back(r);if(r&&r->base==99)throw std::runtime_error("possible effect");return Transfer::Complete;};
  auto owning=[&]{return owner;};Ingress<Host::Ref,decltype(owning),decltype(factory)>lane(owning,factory);auto r=std::make_shared<Node>(Node{10});lane.Receive(r);lane.Receive(r);lane.Receive({});lane.Pump();check(calls==0&&lane.Pending()==3,"wrong-thread native deferral without VM");
  owner=true;lane.Pump();check(calls==3&&refs[0]==r&&refs[1]==r&&!refs[2]&&ids[0]!=ids[1]&&lane.Retained()==0,"all events including repeats/None preserved");
  lane.Receive(std::make_shared<Node>(Node{99}));lane.Pump();auto prior=calls;lane.Pump();check(calls==prior&&lane.Retained()==1,"factory unknown retained/no replay");
  lane.Receive(r);lane.WorldBoundary();check(lane.Pending()==0&&lane.Retained()==0,"native world cancellation");
 }
 {struct DeferredHost:Host {bool first=true;float ShowMessages(){if(std::exchange(first,false))throw Deferred{};return Host::ShowMessages();}}h;
  h.show=0;auto r=std::make_shared<Node>(Node{10});Program p(h,r,91,9);
  check(p.Run()==Status::Deferred&&h.aliasEffects==1,"missing index defers after alias without replay");
  p.status=Status::Ready;check(p.Run()==Status::Complete&&h.aliasEffects==1&&h.last==r,"native index publication resumes exact PC");
 }
 {struct FrozenBase:Host {bool first=true;int PlanterBase(){if(std::exchange(first,false))throw Deferred{};return Host::PlanterBase();}}h;
  auto r=std::make_shared<Node>(Node{10});Program p(h,r,92,9);check(p.Run()==Status::Deferred,"base captured before deferred planter metadata");r->base=20;p.status=Status::Ready;check(p.Run()==Status::Complete&&h.last==r&&h.aliasEffects==1,"GetBaseObject result is not resampled after deferral");
 }
 {struct LiveSoil:Host {Ref observed;Ref Container(Ref r){observed=r;return Host::Container(r);}}h;
  auto r=std::make_shared<Node>(Node{10}),other=std::make_shared<Node>(Node{10});Program p(h,r,93,9);p.pc=decltype(p)::PC::WriteLast;p.Step();h.last=other;check(p.Run()==Status::Complete&&h.observed==other,"source LastRef is read again before soil cast");
 }

 for(unsigned cut=0;cut<32;++cut){Host h;h.show=0;auto r=std::make_shared<Node>(Node{10});Host expected=h;reference(expected,r);Program p(h,r,99,1);
  unsigned calls{};p.Run(128,[&]{return calls++<cut;});
  check(!p.effects||p.status==Status::Complete,"deadline cannot split native effect transaction");
  while(p.status==Status::Ready)p.Run();
  check(p.status==Status::Complete&&h.trace==expected.trace&&h.last==expected.last&&h.ready==expected.ready,"every prefix cutoff preserves ordered effects");
 }
 std::cout<<"PASS "<<cases<<" policy cases + same ref/delayed-inline UI/dynamic LastSeed/late-duplicate-world cancellation/post-effect unknown/native ingress owner/repeated-None cases\n";
 std::cout<<"Policy test boundary (separate production integration tests are also required): concrete engine backend, field/state bridge, BGSMessage UI semantics, lifecycle/timeout integration, PEX unregistration, live Skyrim\n";
 return 0;
}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
