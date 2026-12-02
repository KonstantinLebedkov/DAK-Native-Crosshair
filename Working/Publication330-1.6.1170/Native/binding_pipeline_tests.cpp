#include "StrictBindings.h"
#include "SDKFrameFixture.h"
#include <thread>
struct Policy {
 RE::VMHandle GetHandleForObject(RE::VMTypeID,const void*){return 7;}
 RE::VMHandle EmptyHandle(){return ~RE::VMHandle{0};}
 bool IsHandleObjectAvailable(RE::VMHandle){return false;}
 void*GetObjectForHandle(RE::VMTypeID,RE::VMHandle){return nullptr;}
};
struct Machine {
 struct Table:std::map<RE::VMHandle,std::vector<ObjectPtr>>{
  unsigned visits{};std::thread::id visitor;bool fail{};
  auto begin(){if(std::exchange(fail,false))throw std::bad_alloc();++visits;visitor=std::this_thread::get_id();return std::map<RE::VMHandle,std::vector<ObjectPtr>>::begin();}
 };
 Policy policy;RE::BSSpinLock attachedScriptsLock;
 Table attachedScripts;ObjectPtr root;
 Policy*GetObjectHandlePolicy(){return &policy;}
 bool FindBoundObject(RE::VMHandle,const char*,ObjectPtr&out){out=root;return true;}
 template<class Name>bool GetTypeIDForScriptObject(const Name&,RE::VMTypeID&){return false;}
};
int main()try{
 engineServices();FixtureVM fixture(0);Machine vm;
 vm.root=fixture.object(fixture.type("DAK_AddonsCollectionQuestScript"));
 for(unsigned i=0;i<400;++i)vm.attachedScripts[i].push_back(fixture.object(fixture.type("BYOHPlanterSoilScript")));
 for(unsigned i=400;i<5400;++i)vm.attachedScripts[i].push_back(fixture.object(fixture.type("OtherModScript")));
 dak::strict::State state;dak::ExecutionDomain domain;dak::strict::Bindings binding(state,domain);
 std::deque<std::function<void()>>jobs;
 binding.pure=[&](auto job){jobs.push_back(std::move(job));};
 auto alias=reinterpret_cast<RE::BGSRefAlias*>(std::uintptr_t(0x1234));
 check(binding.Attach(vm,alias)&&jobs.size()==1&&vm.attachedScripts.visits==0,"Attach only schedules full snapshot; no synchronous table walk");
 auto runJob=[&]{auto job=std::move(jobs.front());jobs.pop_front();std::thread worker([job=std::move(job)]{try{job();}catch(...){}});worker.join();};
 auto pins=incs;runJob();check(incs-pins==400,"bootstrap pins only 400 relevant objects, not 5000 unrelated scripts");check(vm.attachedScripts.visits==1&&vm.attachedScripts.visitor!=std::this_thread::get_id(),"actual map snapshot executed on worker");binding.Pump(vm);check(binding.Pending(),"400 notices retain backlog after first bounded pump");
 unsigned passes=0;while((binding.Pending()||!jobs.empty())&&passes++<10000){
  if(!jobs.empty())runJob();binding.Pump(vm);
 }
 check(passes<10000&&state.ready&&!state.indexing,"bounded backlog and async cleanup finish");
 check(state.root.object==vm.root&&state.receiver==alias,"root/receiver retained across bootstrap");

 auto keep=fixture.object(fixture.type("ObjectReference")),drop=fixture.object(fixture.type("ObjectReference"));
 Value live(fixture.fieldType("ObjectReference"));live.SetObject(keep);
 state.root.properties.emplace("LastSeed",&live);state.forms[keep.get()]={1,1};state.forms[drop.get()]={2,2};
 binding.NoticeBound(vm.root,7);
 for(unsigned i=0;i<10000&&jobs.empty();++i)binding.Pump(vm);
 check(!jobs.empty(),"real binding cleanup submitted immutable snapshot");
 live.SetObject(drop);binding.NoticeBound(vm.root,7);runJob();
 binding.Pump(vm);check(state.forms.contains(drop.get()),"stale result cannot prune newly referenced form");
 passes=0;while((binding.Pending()||!jobs.empty())&&passes++<10000){if(!jobs.empty())runJob();binding.Pump(vm);}
 check(passes<10000&&state.forms.contains(drop.get())&&!state.forms.contains(keep.get()),"new snapshot commits correct pruning after revision change");
 vm.attachedScripts.fail=true;check(binding.Attach(vm,alias),"faulted bootstrap scheduled");runJob();binding.Pump(vm);
 check(!jobs.empty()&&binding.Pending()&&state.indexing,"failed metadata capture retains indexing and schedules retry");runJob();
 check(binding.Attach(vm,alias)&&!jobs.empty(),"new load can reindex same root");
 binding.Clear();state.Clear();while(!jobs.empty())runJob();
 check(!binding.Pending()&&!state.ready,"old bootstrap cannot revive a cleared world");
 std::cout<<"PASS production Bindings with actual SDK objects: asynchronous snapshot, >96 backlog, deferred cleanup, root preservation, old-world job rejection\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
