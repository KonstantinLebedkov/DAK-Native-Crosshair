#include "StrictEngine.h"
#include "SDKFrameFixture.h"
#include <Windows.h>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <spdlog/async.h>
#include <spdlog/sinks/base_sink.h>
#include <future>
using namespace dak::strict;
thread_local bool ownerThread=true;
bool owner(){return ownerThread;}
struct Sink:spdlog::sinks::base_sink<std::mutex>{
 std::promise<std::thread::id> written;
 void sink_it_(const spdlog::details::log_msg&)override{written.set_value(std::this_thread::get_id());}
 void flush_()override{}
};
int main(int argc,char**argv)try{
 check(argc==2,"oracle argument");std::ifstream f(argv[1],std::ios::binary);
 std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
 check(!bytes.empty(),"current engine scalar fixture exists");
 auto memory=VirtualAlloc(nullptr,bytes.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);check(memory,"allocate fixture");std::memcpy(memory,bytes.data(),bytes.size());DWORD old{};
 check(VirtualProtect(memory,bytes.size(),PAGE_EXECUTE_READ,&old),"W^X fixture");FlushInstructionCache(GetCurrentProcess(),memory,bytes.size());
 auto oracle=reinterpret_cast<int(*)(float,float)>(memory);
 float epsilon=std::bit_cast<float>(0x38d1b717u);
 std::vector<float> values{0,-0.0f,1,-1,epsilon,-epsilon,std::nextafter(epsilon,0.0f),std::nextafter(epsilon,1.0f),1+epsilon,1-epsilon,std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),2,-2};
 unsigned cases{};
 for(float a:values)for(float b:values){check(ScalarCompare(a,b)==oracle(a,b),"actual 1.7.104 float branch parity");++cases;}
 std::mt19937 random(300);
 for(unsigned i=0;i<10000;++i){auto a=std::bit_cast<float>(std::uint32_t(random()));auto b=std::bit_cast<float>(std::uint32_t(random()));check(ScalarCompare(a,b)==oracle(a,b),"random engine scalar parity");++cases;}
 check(Backend::Greater(epsilon,0)==false&&Backend::NotEqual(epsilon,0)==false,"exact C++ negative control");
 check(!Backend::NotEqual(std::numeric_limits<float>::quiet_NaN(),0),"NaN compare is unordered/equal in original");
 VirtualFree(memory,0,MEM_RELEASE);
 alignas(RE::TESGlobal)std::byte storage[sizeof(RE::TESGlobal)]{};
 auto global=reinterpret_cast<RE::TESGlobal*>(storage);global->value=7;Backend::Set(global,1);check(global->value==1,"direct global write");
 global->formFlags=RE::TESGlobal::RecordFlags::kConstant;Backend::Set(global,0);check(global->value==1,"constant globals preserved");
 engineServices();
 {FixtureVM fixture(0);auto object=fixture.object(fixture.type("ObjectReference"));
  Value boxed(fixture.fieldType("ObjectReference"));boxed.SetObject(object);
  auto operations=incs+decs;
  check(PeekObject(boxed)==object.get()&&incs+decs==operations,"actual SDK Variable raw slot view has no VM refcount calls");
  {auto copy=boxed.GetObject();check(copy==object&&incs+decs>operations,"GetObject negative control invokes VM object refcount");}
  State live;live.root.object=object;live.root.properties.emplace("LastSeed",&boxed);
  bool deferred=false;try{live.Property<RE::TESForm>("lAsTsEeD");}catch(const Deferred&){deferred=true;}check(deferred,"unknown binding mapping defers before native lookup");
  boxed.SetNone();check(live.Property<RE::TESForm>("LastSeed")==nullptr,"live slot changes are observed, not cached admission");
 }
 State state;dak::ExecutionDomain domain;Engine engine(state,domain,owner);engine.SetAccepting(true);state.ready=true;
 SKSE::CrosshairRefEvent event{};
 std::thread foreign([&]{ownerThread=false;for(int i=0;i<3;++i)check(engine.ProcessEvent(&event,nullptr)==RE::BSEventNotifyControl::kContinue,"native fanout retained");engine.Pump(1);});foreign.join();
 auto counts=engine.Statistics();check(counts.received==3&&counts.completed==0&&counts.pending==3,"foreign event source queues without owner work");
 engine.Pump(2);counts=engine.Statistics();check(counts.completed==3&&counts.pending==0,"actual production owner pump handles repeated None without VM");
 {dak::ExecutionDomain::Read reading(domain);engine.ProcessEvent(&event,nullptr);engine.Pump(3);check(engine.Statistics().pending==1,"read fence defers production pump");}
 engine.Pump(4);check(engine.Statistics().completed==4,"production deferred ingress progresses without replay");

 for(int i=0;i<1000;++i)engine.ProcessEvent(&event,nullptr);
 for(int i=0;i<10000&&engine.Statistics().pending;++i)engine.Pump(100+i);
 check(engine.Statistics().pending==0&&engine.Statistics().completed==1004,"fixed Work pool drains >256 events without dropping repeats");
 engine.ProcessEvent(&event,nullptr);auto epoch=state.epoch;engine.Boundary();check(state.epoch==epoch+1&&!state.ready&&engine.Statistics().pending==0,"world boundary releases pending production roots");
 auto sink=std::make_shared<Sink>();auto done=sink->written.get_future();spdlog::init_thread_pool(8,1);
 auto logger=std::make_shared<spdlog::async_logger>("native-test",sink,spdlog::thread_pool(),spdlog::async_overflow_policy::overrun_oldest);
 auto caller=std::this_thread::get_id();logger->info("native diagnostic");check(done.wait_for(std::chrono::seconds(5))==std::future_status::ready&&done.get()!=caller,"diagnostic sink executes asynchronously");
 logger.reset();spdlog::shutdown();
 check(Equal("sEeD","Seed")&&Compare{}("a","B"),"metadata case contract");
 std::cout<<"PASS production native ingress/owner/fence/world lifecycle, constant global rule, async log thread; "<<cases<<" actual Skyrim 1.7.104 scalar oracle cases. No live Skyrim execution.\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
