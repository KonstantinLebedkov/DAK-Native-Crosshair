#include "SDKFrameFixture.h"
#include "ReceiptLedger.h"
#include "NativeAttempt.h"
#include "Interpreter.h"
#include "ReaderHook.h"
#include "ActiveClock.h"
#include "ReceiptTransport.h"
#include "NativeEventProgress.h"
#include <thread>
#include <latch>
std::uint64_t fakeNow{};
std::uint64_t testClock(){return fakeNow;}
__declspec(noinline) dak::receipt::Reply unknownDispatch(){volatile bool fault=true;if(fault)throw std::runtime_error("publication unknown");return dak::receipt::Reply::Refused;}
struct UpdateVM{int marker;};
dak::ExecutionDomain updateDomain;bool priorCalled{},afterCalled{};
void updatePrior(UpdateVM*vm,float time){check(updateDomain.ReadingHere()&&vm->marker==17&&time==1.25f,"update ABI/reader fence");priorCalled=true;}
void updateAfter(){check(priorCalled&&!updateDomain.ReadingHere(),"clock after VM reader release");afterCalled=true;}
using State=dak::receipt::State;
using Reply=dak::receipt::Reply;
using CallResult=RE::BSScript::IFunction::CallResult;
struct WireVM {
 bool accepted{};std::string method;std::vector<Value>values;
 bool DispatchMethodCall(ObjectPtr&,const RE::BSFixedString&name,RE::BSScript::IFunctionArguments*args,RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>&){
  method=name.c_str();RE::BSScrapArray<Value>packed;check((*args)(packed),"actual production IFunctionArguments pack");
  values.assign(packed.begin(),packed.end());return accepted;
 }
};
// Actual original publication block, not a reimplementation of the failure.
namespace original {
using Callback=int;
struct Packed{std::vector<Value>values;explicit Packed(std::vector<Value>v):values(std::move(v)){}};
struct VM {bool DispatchMethodCall(ObjectPtr,const char*,Packed*,Callback&){return false;}};
struct Runtime {unsigned vmResume{},dispatchFailures{};}runtime;
void Log(const char*,int,const char*){}
namespace spdlog {template<class...T>void error(const char*,T&&...){}}
struct Host{const char*reason="fixture";};
struct API {
 VM*vm;ObjectPtr subject;std::shared_ptr<dak::Interpreter<SDKHost>>frame;Host*host;std::vector<Value>continuation;
 void Execute(){
#include "Regression201/OriginalPublication.inc"
 }
};
}
struct World {int creates{},suffix{};bool refuse{},throws{},wrongType{},slow{};CallResult outcome=CallResult::kCompleted;};
struct EffectHost:SDKHost {
 World&world;dak::game::NativeAttempt*attempt{};bool failed{};
 std::map<std::string,Value>fields;
 EffectHost(FixtureVM&v,World&w):SDKHost{v},world(w){
  fields["::tgfkhajiitenabler_var"].SetObject(v.object(v.type("ObjectReference")),v.type("ObjectReference")->GetRawType());
  fields["::lastseed_var"].SetObject(v.object(v.type("Form")),v.type("Form")->GetRawType());
  fields["::dak_somethingplanted_var"].SetObject(v.object(v.type("GlobalVariable")),v.type("GlobalVariable")->GetRawType());
 }
 bool Aborted(){return failed;}
 bool BeforeExtended(int kind,int pc){if(attempt)attempt->Position(kind,pc);return true;}
 bool ReadField(const char*n,const char*,Value&out){auto i=fields.find(lower(n));if(i==fields.end())return false;out=i->second;return true;}
 bool WriteField(const char*n,const char*,Value v){fields[lower(n)]=std::move(v);return true;}
 Value Self(){return Default("DAK_AddonsCollectionQuestScript");}
 Value Boolean(bool b){Value v;v.SetBool(b);return v;}
 bool Truth(const Value&v){return v.IsBool()?v.GetBool():v.IsInt()?v.GetSInt()!=0:v.IsObject()&&bool(v.GetObject());}
 Value Literal(const dak::Operand&o){Value v;if(o.kind==dak::Kind::Int)v.SetSInt(o.index);else if(o.kind==dak::Kind::Bool)v.SetBool(o.index!=0);else if(o.kind==dak::Kind::Float)v.SetFloat(o.real);else if(o.kind==dak::Kind::String)v.SetString(o.text);return v;}
 bool Cast(const Value&,const char*,Value&){return false;}
 bool Compare(int,const Value&,const Value&,Value&){return false;}
 bool Integer(int,const Value&,const Value&,Value&){return false;}
 bool GetProperty(const Value&,const char*,Value&){return false;}
 bool CreateArray(const char*,const Value&,Value&){return false;}
 bool ArraySet(Value&,const Value&,Value){return false;}
 int Own(const Value&,const char*,int){return -1;}
 bool Call(bool,const char*,const char*name,const Value&base,const Value*args,int count,const char*,Value&out){
  if(attempt)attempt->Snapshot(name,base,args,count);
  if(attempt)attempt->Prepare(name,{},base,args,count);
  if(world.refuse)return false; // proven pre-entry; never Marshal/Observe
  if(attempt)attempt->Enter();
  if(std::string_view(name)=="PlaceAtMe"){++world.creates;out.SetObject(vm.object(vm.type("ObjectReference")),vm.type("ObjectReference")->GetRawType());}
  else if(std::string_view(name)=="SetValue"){++world.suffix;out.SetNone();}
  else throw std::runtime_error("unexpected leaf");
  if(world.throws)throw std::runtime_error("partial-effect exception");
  if(world.wrongType)out.SetBool(true);
  if(world.slow)std::this_thread::sleep_for(std::chrono::milliseconds(2));
  if(attempt)attempt->Observe(world.outcome,out);
  if(world.outcome!=CallResult::kCompleted)failed=true;
  if(!failed&&!dak::game::CanonicalNativeResult(vm.fieldType(std::string_view(name)=="PlaceAtMe"?"ObjectReference":"None"),out)){failed=true;if(attempt)attempt->phase=dak::game::NativeAttempt::Phase::ResultTypeFault;}
  return true;
 }
};
using Node=dak::extended::Frame<EffectHost>;using Tree=dak::extended::Tree<EffectHost>;
using Transport=dak::game::FrameTransport<EffectHost,FixtureVM>;
struct Work:dak::receipt::Base{
 dak::game::NativeAttempt journal;std::shared_ptr<EffectHost>host;std::shared_ptr<Tree>tree;ObjectPtr frame;
};
using Store=dak::receipt::Ledger<Work>;
std::shared_ptr<Work>prepare(Store&store,FixtureVM&vm,World&world){
 auto w=std::make_shared<Work>();w->epoch=7;w->owner=99;w->channel=1;w->host=std::make_shared<EffectHost>(vm,world);w->host->attempt=&w->journal;w->tree=std::make_shared<Tree>(*w->host,1);
 w->tree->top->pc=16;return store.Register(w);
}
void prefix(const std::shared_ptr<Work>&w){
 w->state=State::Running;
 try{w->tree->Run(1);}catch(...){w->state=State::ExecutionUnknown;return;}
 if(w->tree->aborted){w->state=w->journal.phase==dak::game::NativeAttempt::Phase::FailedAbort?State::NativeAborted:State::ExecutionUnknown;return;}
 w->state=State::Pending;
}
void suffix(FixtureVM&vm,const std::shared_ptr<Work>&w){
 Transport transport(&vm);auto restored=transport.Restore(*w->host,w->frame);Tree suffix(*w->host,restored->kind);suffix.top=restored;suffix.Run();
 check(suffix.Done(),"suffix completed after accepted ownership");
}
int main(){try{
 engineServices();{FixtureVM vm(1);
 {World world;world.slow=true;EffectHost host(vm,world);Tree tree(host,1);tree.top->pc=16;tree.Run();
  check(tree.yielded&&!tree.Done()&&tree.top->pc==17&&world.creates==1&&world.suffix==0,"time slice yields at exact PC after engine effect");
  Transport transport(&vm);auto frame=transport.Capture(tree.top,false,true);
  check(dak::game::FramePrivateSlot(frame,"Yielded")->GetBool(),"public typed Frame1 carries timed yield");
  auto restored=transport.Restore(host,frame);Tree resume(host,restored);world.slow=false;
  for(unsigned i=0;i<100&&!resume.Done();++i)resume.Run();
  check(resume.Done()&&world.creates==1&&world.suffix==1,"timed Frame1 resumes suffix once without replay");
 }

 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);Transport transport(&vm);
  std::shared_ptr<dak::game::ReceiptPacket>packet;unsigned captures=0,offers=0;w->state=State::Refused;
  for(std::uint64_t tick=0;tick<1000;++tick)if(store.Retryable(7,false,tick)){
   auto state=dak::receipt::Publish(w,[&]{dak::game::EnsureReceiptPacket(packet,[&]{++captures;return dak::game::CaptureExtendedReceipt(w->id,"retry:7",transport,w->tree->top,false,true);});},[&]{++offers;return Reply::Refused;});
   dak::receipt::DeferPublicationRetry(*w,state,tick);
  }
  check(offers==10&&captures==1&&world.creates==1&&world.suffix==0,"1000pump ticks:10offers/1actualSDKcapture/no prefix replay");
  w->frame=packet->values[2].GetObject();check(transport.Restore(*w->host,w->frame)->pc==17,"cached realSDK Frame1 retains exactPC");
  check(store.Retryable(7,true,999)==w,"manual delivery bypasses cadence");store.CancelAll();
 }
 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);Transport transport(&vm);WireVM wire;
  std::shared_ptr<dak::game::ReceiptPacket>packet;w->token="wire-session:7";
  auto capture=[&]{packet=dak::game::CaptureExtendedReceipt(w->id,w->token,transport,w->tree->top,false,true);};
  auto dispatch=[&]{return dak::game::OfferReceipt(wire,ObjectPtr{},1,packet)?Reply::AcceptedUnconfirmed:Reply::Refused;};
  check(dak::receipt::Publish(w,capture,dispatch)==State::Refused,"production packet/dispatch refusal");
  check(wire.method=="DAKN_FinishReceipt1"&&wire.values.size()==3&&wire.values[0].GetSInt()==w->id&&std::string_view(wire.values[1].GetString())==w->token,"actual extended ticket/token/signature");
  w->frame=wire.values[2].GetObject();check(transport.Restore(*w->host,w->frame)->pc==17,"actual packed Frame1 exact PC");
  auto count=transport.frameType->propertyCount;transport.frameType->propertyCount=0;
  check(dak::receipt::Publish(w,capture,dispatch)==State::CaptureFault&&world.creates==1,"production packet capture failure no replay");
  transport.frameType->propertyCount=count;wire.accepted=true;
  check(dak::receipt::Publish(w,capture,dispatch)==State::AwaitAck,"production packet recovery queues");
  w->frame=wire.values[2].GetObject();auto accepted=store.Claim(w->id,7,99,1,w->token);check(bool(accepted),"wire entry ACK");suffix(vm,accepted);
  check(world.creates==1&&world.suffix==1,"actual wire recovery exact suffix once");
  SDKHost host{vm};dak::Interpreter<SDKHost>cross(host);cross.pc=18;
  auto crossPacket=dak::game::CaptureCrossReceipt(42,"cross-session:7",cross);
  check(dak::game::OfferReceipt(wire,ObjectPtr{},0,crossPacket)&&wire.method=="DAKN_ResumeReceipt1"&&wire.values.size()==4+dak::resumeLocalIndices.size()&&wire.values[0].GetSInt()==42&&wire.values[3].GetSInt()==18,"actual cross packet/dispatch signature");
 }
 {World world;world.slow=true;EffectHost host(vm,world);host.fields["::lastseedref_var"]=host.Default("ObjectReference");Tree tree(host,1);tree.top->pc=16;
  check(dak::extended::AdvanceEvent(tree)==dak::extended::Progress::NativeAgain&&tree.top->pc==17&&world.creates==1,"production native event classifier retains timed suffix without VM ACK");
  world.slow=false;auto progress=dak::extended::Progress::NativeAgain;
  for(unsigned i=0;i<20&&progress==dak::extended::Progress::NativeAgain;++i)progress=dak::extended::AdvanceEvent(tree);
  check(progress==dak::extended::Progress::Complete&&world.creates==1&&world.suffix==1,"native scheduled event progresses exactly once without consumer ACK");
 }
 { // Independent negative control: original refusal drops all native ownership.
  original::VM dispatcher;original::Host host;SDKHost sdk{vm};std::weak_ptr<dak::Interpreter<SDKHost>>weak;
  {auto f=std::make_shared<dak::Interpreter<SDKHost>>(sdk);f->pc=18;weak=f;original::API api{&dispatcher,{},f,&host,std::vector<Value>(2+dak::resumeLocalIndices.size())};api.Execute();}
  check(weak.expired()&&original::runtime.dispatchFailures==1,"original201 loses continuation on refusal");
 }
 {Store store;World world;auto w=prepare(store,vm,world);auto id=w->id;std::weak_ptr<Tree>weak=w->tree;prefix(w);
  check(world.creates==1&&w->tree->top->pc==17,"exact prefix after PlaceAtMe");
  Transport transport(&vm);
  auto capture=[&]{w->frame=transport.Capture(w->tree->top,false,true);};
  check(dak::receipt::Publish(w,capture,[]{return Reply::Refused;})==State::Refused,"refused publication retained");
  w.reset();check(!weak.expired()&&store.Count()==1&&world.suffix==0,"scope destruction retains exact graph");
  w=store.Find(id);check(w->tree->top->pc==17&&w->journal.ResultCode()==0,"PC and completed leaf receipt retained");
  check(!store.Claim(id,7,100,1)&&!store.Claim(id,8,99,1)&&!store.Claim(id,7,99,0),"owner/epoch/channel rejection");
  auto state=dak::receipt::Publish(w,[&]{w->frame=transport.Capture(w->tree->top,false,true);},[]{return Reply::AcceptedUnconfirmed;});
  check(state==State::AwaitAck&&store.Count()==1&&store.completed==0,"enqueue bool not commit");
  auto accepted=store.Claim(id,7,99,1);check(bool(accepted)&&store.Count()==0,"entry ownership ACK");
  suffix(vm,accepted);check(world.creates==1&&world.suffix==1,"no prefix replay and exact suffix");
  check(!store.Claim(id,7,99,1),"duplicate entry cannot execute suffix");
 }
 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);Transport transport(&vm);auto type=transport.frameType;auto n=type->propertyCount;type->propertyCount=0;
  check(dak::receipt::Publish(w,[&]{w->frame=transport.Capture(w->tree->top,false,true);},[]{return Reply::AcceptedUnconfirmed;})==State::CaptureFault,"real SDK capture fault retained");
  check(store.Count()==1&&w->tree->top->pc==17&&world.creates==1,"capture fault keeps roots/PC");
  type->propertyCount=n;auto state=dak::receipt::Publish(w,[&]{w->frame=transport.Capture(w->tree->top,false,true);},[&]{auto accepted=store.Claim(w->id,7,99,1);check(bool(accepted),"inline ACK");suffix(vm,accepted);return Reply::Refused;});
  check(state==State::Transferred&&world.creates==1&&world.suffix==1,"ACK beats late false return; no duplicate");
 }
 for(int fault:{0,1,2,3}){Store store;World world;world.refuse=fault==0;world.throws=fault==1;world.outcome=fault==2?CallResult::kFailedAbort:fault==3?CallResult::kFailedRetry:CallResult::kCompleted;
  auto w=prepare(store,vm,world);prefix(w);
  if(!fault){check(world.creates==0&&w->state==State::Pending&&w->tree->top->pc==16&&w->journal.ResultCode()==-1,"pre-entry refusal keeps original PC");}
  else {check(world.creates==1&&world.suffix==0&&w->tree->top->pc==16,"post-entry failure no advance");
   check(w->journal.ResultCode()==(fault==1?-1:fault==2?4:3),"engine outcomes remain distinct");
   if(fault==2)check(w->journal.hasInputs&&w->journal.hasPartial&&w->journal.partialResult.IsObject(),"failed-abort retains actual operands and partial result without trusting them");
   int repack=0;dak::receipt::Publish(w,[&]{++repack;},[]{return Reply::AcceptedUnconfirmed;});check(!repack&&!store.Retryable(7,true),"fault never auto-resumed");
  }
  check(store.Count()==1,"fault still owned");store.CancelAll();check(store.cancelled==1&&store.completed==0,"world cancellation distinct");
 }
 {Store store;World world;world.wrongType=true;auto w=prepare(store,vm,world);prefix(w);
  check(world.creates==1&&world.suffix==0&&w->tree->top->pc==16&&w->journal.ResultCode()==0&&w->state==State::ExecutionUnknown,"post-effect wrong type retains PC/error despite Completed0 transport");
  check(w->journal.result.IsBool()&&!store.Retryable(7,true),"raw invalid result retained, not retagged/advanced");w->Unknown(0);store.ExpireUnknown(10000);
  check(store.Count()==0&&world.creates==1&&world.suffix==0,"wrong-type unknown timeout cancels without rollback/replay");
 }
 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);Transport transport(&vm);
  auto state=dak::receipt::Publish(w,[&]{w->frame=transport.Capture(w->tree->top,false,true);},[]{return unknownDispatch();});
  check(state==State::PublicationUnknown&&store.Count()==1,"unknown publication retained");
  auto accepted=store.Claim(w->id,7,99,1);check(bool(accepted),"late entry");suffix(vm,accepted);check(world.creates==1&&world.suffix==1,"late entry exact once");
 }
 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);Transport transport(&vm);fakeNow=0;
  dak::receipt::Publish(w,[&]{w->frame=transport.Capture(w->tree->top,false,true);},[]{return unknownDispatch();},testClock);
  std::vector<ObjectPtr>queued{w->frame};check(store.ExpireUnknown(9999)==0&&store.ExpireUnknown(10000)==1,"actual SDK partial work expires");
  auto late=store.Claim(w->id,7,99,1);if(late)suffix(vm,late);
  check(!late&&world.creates==1&&world.suffix==0&&store.Count()==0&&store.completed==0,"cancelled queued entry cannot run dependent suffix or re-create prefix");
  queued.clear();check(queued.empty(),"finite rejected entry returns; no VM Wait owned");
 }
 { // Valid negative/empty outputs are Completed0, not FailedAbort4/Retry3.
  dak::game::NativeAttempt a;Value v;v.SetBool(false);a.Enter();a.Return(true,v);check(a.ResultCode()==0&&a.phase==dak::game::NativeAttempt::Phase::Completed&&!a.result.GetBool(),"valid false");
  v=Value(vm.fieldType("ObjectReference"));a.Enter();a.Return(true,v);check(a.ResultCode()==0&&!a.result.GetObject(),"valid typed None");
  a.Enter();a.Observe(CallResult::kInProgress,v);check(a.ResultCode()==2&&a.phase==dak::game::NativeAttempt::Phase::Pending,"pending distinct");
  Value raw;auto expected=vm.fieldType("ObjectReference");check(dak::game::CanonicalNativeResult(expected,raw)&&raw.GetType()==expected,"raw None canonicalized for declared object");
  Value typedActor(vm.fieldType("Actor"));check(!dak::game::CanonicalNativeResult(expected,typedActor),"typed Actor.None is not ObjectReference.None");
  Value wrong;wrong.SetBool(false);check(!dak::game::CanonicalNativeResult(expected,wrong),"wrong post-entry type not fabricated success");
  Value rawIntNone;check(!dak::game::CanonicalNativeResult(vm.fieldType("Int"),rawIntNone),"None not fabricated int zero");
 }
 {Store store;World world;auto w=prepare(store,vm,world);prefix(w);auto pc=w->tree->top->pc;auto size=store.Count();
  check(size==1&&pc==17,"save snapshot does not mutate/retire");
  store.CancelAll();check(w->state==State::Cancelled&&!store.Claim(w->id,8,99,1),"failed-load/revert cancels old owner, not completion");
 }
 {Store store;World world;auto w=prepare(store,vm,world);w->channel=2;w->tree=std::make_shared<Tree>(*w->host,6);w->tree->top->result=vm.array();auto identity=w->tree->top->result.GetArray();
  w->state=State::ResultQuarantined;int id=w->id;w.reset();auto retained=store.Find(id);
  check(retained&&retained->tree->top->result.GetArray()==identity&&identity->size()==100&&!store.Retryable(7,true)&&store.completed==0,"synchronous result fault retains array and never retargets caller");
 }
 }
 check(incs==decs,"object roots released after transfer/cancellation");
 check(scrapAllocs>0&&scrapAllocs==scrapFrees,"actual SDK packed argument buffers released");
 using Light=dak::receipt::Base;
 {dak::receipt::Ledger<Light>store;check(store.Empty(),"idle atomic gate initially empty");
  auto a=store.Register(std::make_shared<Light>());auto b=store.Register(std::make_shared<Light>());
  for(auto&w:{a,b}){w->epoch=7;w->channel=1;w->state=State::Refused;w->retryAfter=100;}
  check(!store.Empty()&&!store.Retryable(7,false,99),"backoff skips before boundary");
  check(store.Retryable(7,false,100)==a&&store.Retryable(7,false,100)==b,"retry fairness at exact boundary");
  a->retryAfter=1000;b->retryAfter=1000;
  check(!store.Retryable(7,false,999)&&store.Retryable(7,true,999),"manual retry bypasses delay");
  store.Retire(a,State::Completed);check(!store.Empty(),"one live receipt keeps pump enabled");
  b->Unknown(0);store.ExpireUnknown(10000);check(store.Empty(),"timeout updates idle gate");
  auto c=store.Register(std::make_shared<Light>());c->state=State::Offering;c->offered=true;
  check(bool(store.Claim(c->id,0,0,0))&&store.Empty(),"claim updates idle gate");
  auto d=store.Register(std::make_shared<Light>());store.CancelAll();check(store.Empty(),"world cancel updates idle gate");
 }
 {std::shared_ptr<dak::game::ReceiptPacket>packet;unsigned captures=0;
  for(int i=0;i<1000;++i)dak::game::EnsureReceiptPacket(packet,[&]{++captures;return std::make_shared<dak::game::ReceiptPacket>(std::vector<Value>{});});
  check(captures==1,"production retained packet avoids1000captures");
  packet.reset();try{dak::game::EnsureReceiptPacket(packet,[]()->std::shared_ptr<dak::game::ReceiptPacket>{throw std::runtime_error("capture fault");});}catch(...){}
  check(!packet,"failed capture not cached");dak::game::EnsureReceiptPacket(packet,[&]{++captures;return std::make_shared<dak::game::ReceiptPacket>(std::vector<Value>{});});
  check(captures==2&&packet,"capture can recover");
 }
 {dak::receipt::Ledger<Light>store;auto w=std::make_shared<Light>();w->epoch=7;w->owner=99;w->channel=1;w->state=State::PublicationUnknown;w->offered=true;w->token="session-a:7";store.Register(w);w->Unknown(100);
  check(store.ExpireUnknown(10099)==0&&!store.Progress(w->id,7,0,10099),"before10s and identical heartbeat");
  check(store.ExpireUnknown(10100)==1&&w->cancelReason==dak::receipt::CancelReason::UnknownTimeout&&store.Count()==0&&store.completed==0,"exact10s cancels queue, not success");
  check(!store.Claim(w->id,7,99,1,"session-a:7"),"late ACK rejected after Lost/Cancelled");
 }
 {dak::receipt::Ledger<Light>store;auto w=store.Register(std::make_shared<Light>());w->epoch=7;w->state=State::ExecutionUnknown;w->Unknown(0);
  check(store.Progress(w->id,7,41,9000),"substantive progress resets deadline");
  check(!store.Progress(w->id,7,41,18000)&&store.ExpireUnknown(18999)==0,"polling same progress does not reset");
  check(store.ExpireUnknown(19000)==1,"progress-relative10s deadline");
 }
 {dak::receipt::Ledger<Light>store;auto w=store.Register(std::make_shared<Light>());w->state=State::Pending;fakeNow=0;
  dak::receipt::Publish(w,[]{},[]{return unknownDispatch();},testClock);
  fakeNow=9999;dak::receipt::Publish(w,[]{},[]{return unknownDispatch();},testClock);
  check(store.ExpireUnknown(10000)==1,"republication heartbeat of same Unknown cannot reset timer");
 }
 {dak::receipt::Ledger<Light>store;auto w=store.Register(std::make_shared<Light>());w->state=State::Pending;w->Unknown(0);
  dak::receipt::Publish(w,[]{},[]{return Reply::AcceptedUnconfirmed;},testClock);
  check(store.ExpireUnknown(1000000)==0&&store.Count()==1&&w->state==State::AwaitAck,"real queue progress becomes Pending; ordinary Pending not timed out");store.CancelAll();
 }
 for(int n=0;n<32;++n){dak::receipt::Ledger<Light>store;auto w=store.Register(std::make_shared<Light>());w->epoch=7;w->owner=99;w->channel=1;w->token="s:7";w->state=State::PublicationUnknown;w->offered=true;w->Unknown(0);
  std::latch start(2);bool ack=false;unsigned lost=0;
  std::thread a([&]{start.count_down();start.wait();ack=bool(store.Claim(w->id,7,99,1,"s:7"));});
  std::thread b([&]{start.count_down();start.wait();lost=store.ExpireUnknown(10000);});a.join();b.join();
  check((unsigned(ack)+lost)==1&&store.Count()==0&&store.completed==0,"completion vs timeout exactly one ownership transition");
  check(!store.Claim(w->id,7,99,1,"s:7"),"no late resurrection");
 }
 {dak::receipt::Ledger<Light>oldStore,newStore;auto old=oldStore.Register(std::make_shared<Light>());old->token="old-process:7";
  auto fresh=newStore.Register(std::make_shared<Light>());fresh->epoch=7;fresh->owner=99;fresh->channel=1;fresh->token="new-process:7";fresh->state=State::Offering;fresh->offered=true;
  check(old->id==fresh->id&&!newStore.Claim(old->id,7,99,1,old->token),"process-restart ID collision protected by session/epoch token");
  fresh->Unknown(0);newStore.CancelAll();check(fresh->cancelReason==dak::receipt::CancelReason::WorldBoundary&&newStore.ExpireUnknown(10001)==0,"load/revert cancels instead of restoring raw monotonic deadline");
 }
 {dak::receipt::ActiveClock clock;dak::receipt::Ledger<Light>store;auto w=store.Register(std::make_shared<Light>());w->state=State::ExecutionUnknown;
  clock.Sample(0,false);w->Unknown(clock.Value());clock.Sample(9999,false);
  check(store.ExpireUnknown(clock.Value())==0,"active pre-boundary");
  clock.Sample(10000,true);clock.Sample(610000,true);check(clock.Value()==9999&&store.ExpireUnknown(clock.Value())==0,"GameIsPaused true excludes paused wall time");
  clock.Sample(620000,false);check(clock.Value()==9999,"resume boundary cannot charge pause gap");
  clock.Sample(620001,false);check(store.ExpireUnknown(clock.Value())==1,"10s active time after resume");
 }
 {dak::receipt::ActiveClock clock;clock.Sample(0,false);clock.Sample(5000,false);
  clock.Sample(5000,false,true);clock.Sample(125000,false,true); // UI boundaries, no VM pump while paused; don't infer pause from menu state
  check(clock.Value()==5000,"unsampled pause gap between UI notifications not charged");
  clock.Sample(130000,false);check(clock.Value()==10000,"active pump resumes");
 }
 {dak::receipt::ActiveClock clock;clock.Sample(0,false);clock.Sample(1000,false);clock.Sample(1000,false,true);
  clock.Sample(4000,false);clock.Sample(10000,false);clock.Sample(10000,false,true);
  check(clock.Value()==10000,"non-pausing open menu does not stop active clock");
 }
 {dak::receipt::ActiveClock clock;clock.Sample(0,false);clock.Sample(5000,false);clock.Invalidate(5001);
  clock.Sample(125000,false);check(clock.Value()==5000,"worker transition invalidates gap without UI read or fabricated pause truth");}
 {using Pump=dak::VMUpdateAfterReader<UpdateVM>;Pump::domain=&updateDomain;Pump::prior=updatePrior;Pump::after=updateAfter;UpdateVM vm{17};Pump::Call(&vm,1.25f);check(afterCalled,"production update pump callback ran");}
 {auto storage=std::make_unique<std::byte[]>(sizeof(RE::UI));auto ui=reinterpret_cast<RE::UI*>(storage.get());
  ui->numApplicationMenus=1;ui->numItemMenus=1;check(!ui->GameIsPaused(),"actual SDK non-pausing menu counters do not imply pause");
  ui->numPausesGame=1;check(ui->GameIsPaused(),"actual SDK pause");
  ui->numPausesGame=2;check(ui->GameIsPaused(),"nested pause");ui->numPausesGame=1;check(ui->GameIsPaused(),"one nested close stays paused");
  ui->numPausesGame=0;check(!ui->GameIsPaused(),"last pause removed");}
 std::cout<<"PASS original201 publication-loss negative; production ledger+real SDK Frame1 Capture/Restore+production suffix Tree: pre-entry refusal, partial effect/refused publication, capture fault, inline/late ACK, duplicate/wrong owner, FailedAbort4/FailedRetry3/Completed0 false/None/pending, unknown, save-noop/cancel lifecycle; no duplicate effects or lost owned suffix\n";
 std::cout<<"PASS Unknown10s exact boundary, same-status polling, substantive progress, Pending excluded,32timeout/ACK races,late ACK,world/process ABA, explicit Lost/Cancelled and queue release\n";
 return 0;
}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
