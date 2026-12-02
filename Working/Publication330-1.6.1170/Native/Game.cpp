#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <MinHook.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/async.h>
#include <objbase.h>
#include <vector>
#include <utility>
#include "GameHost.h"
#include "StrictBindings.h"
#include "NativeScheduler.h"
#include "PlantMenus.h"
#include "Ingress.h"
#include "ReaderHook.h"
#include "TaskletObserver.h"
#include "NamedStateLayout.h"
#include "ExtendedBridge.h"
#include "NativeEventProgress.h"
#include "ReceiptLedger.h"
#include "ReceiptAck.h"
#include "ReceiptTransport.h"
#include "OwnedExecution.h"
#include "InlineValues.h"
#include "IngressContract.h"
#include "ActiveClock.h"
namespace {
using namespace dak::game;
using Args=RE::BSScript::IFunctionArguments;
using Name=RE::BSFixedString;
using Callback=RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>;
std::uint64_t ActiveNow();
extern thread_local bool entered;
Runtime runtime;
dak::strict::State strictState;
dak::strict::Engine strictEngine(strictState,runtime.domain,Owner);
dak::strict::Bindings strictBindings(strictState,runtime.domain);
VM* boundVM{};
bool PumpNativeCross(){
 if(!Owner()||runtime.loading||runtime.lifecycle||entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere())return strictEngine.NeedsPoll();
 strictEngine.Pump(ActiveNow());
 auto stats=strictEngine.Statistics();static std::uint64_t logged{},faults{},cancelled{};
 if((stats.completed&&!logged)||stats.completed>=logged+512||stats.faults!=faults||stats.cancelled!=cancelled){
  spdlog::info("native_crosshair received={} completed={} retained={} faults={} cancelled={} route=SKSE_native continuation=native vmFallback=disabled",stats.received,stats.completed,stats.pending,stats.faults,stats.cancelled);logged=stats.completed;faults=stats.faults;cancelled=stats.cancelled;
 }
 return strictEngine.NeedsPoll();
}
std::unique_ptr<PlantMenus> plantMenus;
std::unique_ptr<dak::strict::Scheduler> nativeScheduler;
std::vector<dak::plant::Saved> restoredPlantMenus;
bool PumpNativeBindings(){if(!boundVM||!Owner()||runtime.loading||runtime.lifecycle||entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere())return strictBindings.Pending();auto generation=strictState.generation;strictBindings.Pump(*boundVM);if(nativeScheduler&&strictState.generation!=generation)nativeScheduler->Cross();return strictBindings.Pending();}

std::atomic_bool receiptReady{};
std::string processSession;
dak::receipt::ActiveClock activeClock;
std::uint64_t ActiveNow(){
 if(!Owner())return activeClock.Value();
 auto ui=RE::UI::GetSingleton();return activeClock.Sample(dak::receipt::MonotonicMs(),!ui||ui->GameIsPaused());
}
struct PauseBoundary final:RE::BSTEventSink<RE::MenuModeChangeEvent> {
 RE::BSEventNotifyControl ProcessEvent(const RE::MenuModeChangeEvent*,RE::BSTEventSource<RE::MenuModeChangeEvent>*)override{
  if(!Owner()){activeClock.Invalidate(dak::receipt::MonotonicMs());return RE::BSEventNotifyControl::kContinue;}
  auto ui=RE::UI::GetSingleton();activeClock.Sample(dak::receipt::MonotonicMs(),!ui||ui->GameIsPaused(),true);return RE::BSEventNotifyControl::kContinue;
 }
}pauseBoundary;
bool pauseSinkInstalled{};
thread_local bool entered=false;
using EventFn=void(VM*,RE::VMHandle,const Name&,Args*);
using SaveFn=bool(RE::BSScript::IVMSaveLoadInterface*,RE::SaveStorageWrapper*,RE::SkyrimScript::SaveFileHandleReaderWriter*,bool);
// CommonLib's legacy declaration is incomplete; use the actual tested AE ABI.
using LoadFn=bool(RE::BSScript::IVMSaveLoadInterface*,RE::LoadStorageWrapper*,RE::SkyrimScript::SaveFileHandleReaderWriter*,bool*,bool*);
using DropFn=void(RE::BSScript::IVMSaveLoadInterface*);
EventFn*priorEvent{};SaveFn*priorSave{};LoadFn*priorLoad{};DropFn*priorDrop{};
std::vector<void*>installed;
void PumpReceipts(bool);
bool Hook(void*target,void*replacement,void**prior){
 if(MH_CreateHook(target,replacement,prior)!=MH_OK)return false;
 if(MH_EnableHook(target)!=MH_OK){MH_RemoveHook(target);return false;}
 installed.push_back(target);return true;
}
template<class Signature,int ID>struct ReaderHook:dak::ReaderHook<Signature,ID>{
 static bool Install(void*target){return dak::ReaderHook<Signature,ID>::Install(runtime.domain,target,Hook);}
};
template<int ID>struct BindingHook {
 using B=RE::BSScript::IVMObjectBindInterface;using Fn=void(B*,ObjectPtr&,RE::VMHandle,bool);inline static Fn*prior{};
 static void Call(B*b,ObjectPtr&o,RE::VMHandle h,bool flag){dak::ExecutionDomain::Read guard(runtime.domain);prior(b,o,h,flag);strictBindings.NoticeBound(o,h);}
 static bool Install(void*target){return Hook(target,reinterpret_cast<void*>(&Call),reinterpret_cast<void**>(&prior));}
};
struct TaskletContext {
 static dak::ExecutionDomain&Domain(){return runtime.domain;}
 static std::uint64_t Epoch(){return runtime.epoch.load();}
 static bool Alive(std::uint64_t epoch){return !runtime.loading&&!runtime.lifecycle&&runtime.epoch==epoch;}
 static bool Relevant(RE::BSScript::ObjectTypeInfo*t){return dak::strict::Bindings::RelevantType(t);}
 static void Notify(ObjectPtr object){strictBindings.NoticeBound(object,object->GetHandle());}
};
struct TaskletHook:dak::TaskletObserver<TaskletContext> {
 static bool Install(void*target){return Hook(target,reinterpret_cast<void*>(&Call),reinterpret_cast<void**>(&prior));}
};

struct PropertyWriteHook {
 using Fn=bool(VM*,ObjectPtr&,const char*,Value&);inline static Fn*prior{};
 static bool Call(VM*vm,ObjectPtr&o,const char*name,Value&value){dak::ExecutionDomain::Read guard(runtime.domain);auto result=prior(vm,o,name,value);if(result&&o&&!runtime.loading&&!runtime.lifecycle)strictBindings.NoticeBound(o,o->GetHandle());return result;}
 static bool Install(void*target){return Hook(target,reinterpret_cast<void*>(&Call),reinterpret_cast<void**>(&prior));}
};
using UpdatePump=dak::VMUpdateAfterReader<VM,1>;
using UpdatePump2=dak::VMUpdateAfterReader<VM,2>;
void Log(const char*stage,int pc=-1,const char*reason="")noexcept{try{
 auto stats=strictEngine.Statistics();
 spdlog::info("stage={} owner={} epoch={} nativeReceived={} nativeCompleted={} nativeRetained={} nativeFaults={} nativeCancelled={} fieldDefers={} propertyDefers={} resumePC={} reason={}",stage,Owner(),runtime.epoch.load(),stats.received,stats.completed,stats.pending,stats.faults,stats.cancelled,runtime.fieldDefers.load(),runtime.propertyDefers.load(),pc,reason);
}catch(...){}}

using Packed=ReceiptPacket;

using ReceiptState=dak::receipt::State;
struct PendingWork:dak::receipt::Base {
 VM*vm{};ObjectPtr subject;RE::VMHandle ownerHandle{};std::uint32_t callerStack{};
 NativeAttempt journal;
 ExtendedHost*host{};ExtendedTree*tree{};
 std::shared_ptr<Packed>packet;int root{};bool done{},yielded{};
};
dak::receipt::Ledger<PendingWork>receipts;
ReceiptState NativeFaultState(const NativeAttempt&a){
 return a.phase==NativeAttempt::Phase::FailedAbort||a.phase==NativeAttempt::Phase::NoEntry?ReceiptState::NativeAborted:ReceiptState::ExecutionUnknown;
}
std::shared_ptr<PendingWork>RegisterReceipt(std::shared_ptr<PendingWork>w,VM*vm,const ObjectPtr&subject,int channel,std::uint64_t epoch){w->vm=vm;w->subject=subject;w->owner=reinterpret_cast<std::uintptr_t>(subject.get());w->ownerHandle=subject->GetHandle();
 w->epoch=epoch;w->channel=channel;return receipts.Register(std::move(w));
}
struct ExtendedWork:dak::OwnedProgram<PendingWork,ExtendedHost,ExtendedTree>{
 using dak::OwnedProgram<PendingWork,ExtendedHost,ExtendedTree>::OwnedProgram;
 dak::InlineValues<Value,5>inputs;
};
void ReceiptLog(const std::shared_ptr<PendingWork>&w,const char*why)noexcept{try{
 auto state=w->state.load();
 if(state==ReceiptState::ExecutionUnknown||(state==ReceiptState::NativeAborted&&(w->journal.phase==NativeAttempt::Phase::FailedAbort||w->journal.phase==NativeAttempt::Phase::EnteredUnknown||w->journal.phase==NativeAttempt::Phase::FailedRetry)))w->Unknown(ActiveNow());
 spdlog::error("DAK receipt={} state={} epoch={} channel={} root={} pc={} instruction={} leafPhase={} engineCallResult={} attempts={} ownerStack={} retained=true reason={}",
 w->id,int(w->state.load()),w->epoch,w->channel,w->root,w->tree?w->tree->top->pc:-1,w->journal.pc,int(w->journal.phase),w->journal.ResultCode(),w->attempts.load(),w->callerStack,why);
}catch(...){}}
void PublishReceipt(const std::shared_ptr<PendingWork>&);
void PumpReceipts(bool includeAwait=false){
 static thread_local bool pumping=false;
 if(receipts.Empty()||pumping||!Owner()||entered||runtime.loading||runtime.lifecycle||runtime.domain.ReadingHere()||runtime.domain.WritingHere())return;
 struct Scope{bool&flag;Scope(bool&f):flag(f){flag=true;}~Scope(){flag=false;}}scope(pumping);
 try{auto lost=receipts.ExpireUnknown(ActiveNow(),64);if(lost)spdlog::warn("DAK receipts lost/cancelled={} reason=UnknownTimeout completed=false lateAckRejected=true",lost);if(auto w=receipts.Retryable(runtime.epoch,includeAwait,dak::receipt::MonotonicMs(),64))PublishReceipt(w);}catch(...){/* retained record; do not lose the new source event */}
}
void CancelReceipts(const char*why){
 auto n=receipts.CancelAll();try{if(n)spdlog::warn("DAK receipts cancelled={} reason={} completed=false oldWorldHandlesNotResumed=true",n,why);}catch(...){}
}
bool Capable(VM*vm,RE::VMHandle handle,const ObjectPtr&subject,const char*&reason,const Name*extendedEvent=nullptr){
 // Capture routing fan-out exactly once, just as the original SendEvent does.
 {RE::BSSpinLockGuard lock(vm->attachedScriptsLock);auto it=vm->attachedScripts.find(handle);if(it==vm->attachedScripts.end()){reason="alias binding absent";return false;}
  for(auto const&entry:it->second)if(auto other=entry.get();other&&other!=subject.get()){
   auto type=other->GetTypeInfo();if(type&&!NameIs(type->GetName(),"Alias")&&!NameIs(type->GetName(),"ReferenceAlias")){reason="shared handle has another custom script";return false;}
  }
 }
 dak::ExecutionDomain::TryWrite access(runtime.domain);
 if(!access){++runtime.fieldDefers;reason="VM execution/property/binding active; retry next event";return false;}
 if(runtime.loading||runtime.lifecycle||!subject->IsConstructed()||!subject->IsInitialized()||!subject->IsValid()){reason="world or subject initialization";return false;}
 auto type=subject->GetTypeInfo();if(!type||!NameIs(type->GetName(),"DAK_AddonsCollectionQuestScript")){reason="event owner is not the declared DAK contract";return false;}
 if(!receiptReady){reason="receipt entry contract unavailable before effects";return false;}
 auto descriptor=InspectIngressContract(type,[](const RE::BSScript::TypeInfo&t,const char*n){return Named(t,n);});
 if(!(descriptor.receiptMarker&&descriptor.extendedReceipt)){reason="receipt entry contract unavailable before effects";return false;}
 bool contract=descriptor.bodyMarker,resume=descriptor.extendedReceipt;
 if(extendedEvent&&!descriptor.bodyMarker){reason="extended body contract absent";return false;}
 auto states=type->GetNamedStateIter();
 for(std::uint32_t i=0;i<type->GetNumNamedStates();++i)if(states[i].name==subject->currentState){
  if(dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&states[i],[&](auto*f){return (extendedEvent&&NameIs(f->GetName(),extendedEvent->c_str()))||NameIs(f->GetName(),"OnCrosshairRefChange")||NameIs(f->GetName(),"DAKN_Resume")||NameIs(f->GetName(),"DAKN_ResumeReceipt1")||NameIs(f->GetName(),"DAKN_FinishReceipt1");})){reason="active named state overrides event or continuation";return false;}
 }
 if(extendedEvent)for(auto current=type->GetParent();current;current=current->GetParent()){
  auto inheritedStates=current->GetNamedStateIter();
  for(std::uint32_t i=0;i<current->GetNumNamedStates();++i)if(inheritedStates[i].name==subject->currentState&&dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&inheritedStates[i],[&](auto*f){return NameIs(f->GetName(),extendedEvent->c_str());})){reason="active inherited state overrides extended event";return false;}
 }
 if(!contract)reason="DAKN_NativeIngressContract2 absent";else if(!resume)reason="exact-PC continuation signature unavailable";
 return contract&&resume;
}
struct IngressAPI {
 struct Scope {bool previous=entered;Scope(){entered=true;}~Scope(){entered=previous;}};
 struct Packet {bool valid{};dak::InlineValues<Value>values;};
};
bool TryExtendedEvent(VM*,RE::VMHandle,const Name&,Args*,ObjectPtr);
void Event(VM*vm,RE::VMHandle handle,const Name&name,Args*args){
 PumpReceipts();
 if(runtime.ready&&(NameIs(name.c_str(),"OnInit")||NameIs(name.c_str(),"OnPlayerLoadGame"))){ObjectPtr target;if(vm->FindBoundObject(handle,"DAK_AddonsCollectionQuestScript",target)&&target&&TryExtendedEvent(vm,handle,name,args,std::move(target)))return;}
 priorEvent(vm,handle,name,args); // Independent mods retain normal delivery.

}
struct Life {
 dak::ExecutionDomain::Read reader;
 explicit Life():reader(runtime.domain){++runtime.lifecycle;}
 ~Life(){--runtime.lifecycle;}
};
bool Save(RE::BSScript::IVMSaveLoadInterface*self,RE::SaveStorageWrapper*storage,RE::SkyrimScript::SaveFileHandleReaderWriter*reader,bool reset){Life life;return priorSave(self,storage,reader,reset);}
bool Load(RE::BSScript::IVMSaveLoadInterface*self,RE::LoadStorageWrapper*storage,RE::SkyrimScript::SaveFileHandleReaderWriter*reader,bool*status,bool*invalid){Life life;++runtime.epoch;CancelReceipts("load boundary (including failed load)");if(plantMenus)plantMenus->Boundary();strictBindings.Clear();strictEngine.Boundary();runtime.loading=true;auto result=priorLoad(self,storage,reader,status,invalid);if(!result)runtime.loading=false;return result;}
void Drop(RE::BSScript::IVMSaveLoadInterface*self){Life life;++runtime.epoch;CancelReceipts("VM revert/drop");if(plantMenus)plantMenus->Boundary();strictBindings.Clear();strictEngine.Boundary();priorDrop(self);}
void Invalidate(RE::StaticFunctionTag*,RE::BGSRefAlias*){}
void Claim(VM*,std::uint32_t,RE::StaticFunctionTag*,std::string,RE::BGSRefAlias*){}
void Complete(VM*,std::uint32_t,RE::StaticFunctionTag*,std::string,RE::BGSRefAlias*,bool){}
bool SetHarvest(RE::BSScript::IVirtualMachine*base,std::uint32_t stack,RE::StaticFunctionTag*,RE::TESGlobal*target,float expected){
 // Compatibility for already serialized 1.1.0 DAKN_UpdateHarvest frames.
 auto vm=static_cast<VM*>(base);if(!Owner()||!target)return false;Value receiver;receiver.Pack(target);
 Host host(runtime,vm,{},runtime.epoch.load());host.nativeContext=stack;Value current;
 auto get=host.Resolve("GlobalVariable","GetValue",false,0),set=host.Resolve("GlobalVariable","SetValue",false,1);
 if(!get||!set||!Named(get.function->GetReturnType(),"Float")||!Named(set.function->GetReturnType(),"None"))return false;
 Name parameterName;RE::BSScript::TypeInfo parameterType;set.function->GetParam(0,parameterName,parameterType);if(!parameterType.IsFloat())return false;
 if(!host.Call(false,nullptr,"GetValue",receiver,nullptr,0,"Float",current))return false;
 if(host.Aborted())return true;
 Value desired,equal;desired.SetFloat(expected);
 if(!current.IsFloat()||!host.Compare(15,current,desired,equal))return true;
 if(!equal.GetBool()){Value unused;host.Call(false,nullptr,"SetValue",receiver,&desired,1,"None",unused);}
 return true;
}
std::atomic_bool extendedReady{};
std::array<std::atomic_uint64_t,7>extendedCalls{},extendedCompleted{},extendedVM{},extendedYields{};
bool ExtendedAvailable1(RE::StaticFunctionTag*){return extendedReady&&runtime.ready;}
ObjectPtr ExtendedSubject(VM*vm,const Value&base){
 if(!base.IsObject()||!base.GetObject())return {};ObjectPtr subject;
 vm->FindBoundObject(base.GetObject()->GetHandle(),"DAK_AddonsCollectionQuestScript",subject);return subject;
}
void PublishReceipt(const std::shared_ptr<PendingWork>&w){
 if(w->epoch!=runtime.epoch||runtime.loading||runtime.lifecycle){receipts.Retire(w,ReceiptState::Cancelled);return;}
 auto state=dak::receipt::Publish(w,[&]{
  EnsureReceiptPacket(w->packet,[&]{
   if(w->token.empty())w->token=processSession+":"+std::to_string(w->epoch);
   ExtendedTransport transport(w->vm);return CaptureExtendedReceipt(w->id,w->token,transport,w->tree->top,w->done,w->yielded);
  });
 },[&]{
  return OfferReceipt(*w->vm,w->subject,1,w->packet)?dak::receipt::Reply::AcceptedUnconfirmed:dak::receipt::Reply::Refused;
 },ActiveNow);
 dak::receipt::DeferPublicationRetry(*w,state,dak::receipt::MonotonicMs());
 if(state==ReceiptState::Refused||state==ReceiptState::PublicationUnknown)++runtime.dispatchFailures;
 if((state==ReceiptState::Refused||state==ReceiptState::CaptureFault||state==ReceiptState::PublicationUnknown)&&(w->attempts==1||w->attempts%128==0))ReceiptLog(w,"publication retained; only packaging/delivery can retry");
}
bool RunExtended(VM&machine,std::uint32_t stack,std::span<const Value>args,Value&result,bool continuation,const ObjectPtr&caller){
 auto vm=&machine;ObjectPtr subject;
 if(args[0].IsObject()&&args[0].GetObject()&&args[0].GetObject()->GetTypeInfo()&&NameIs(args[0].GetObject()->GetTypeInfo()->GetName(),"DAK_AddonsCollectionQuestScript"))subject=args[0].GetObject();
 else if(caller&&((args[0].IsObject()&&args[0].GetObject()&&args[0].GetObject()->GetHandle()==caller->GetHandle())||Empty(args[0])))subject=caller;
 else subject=ExtendedSubject(vm,args[0]);if(!subject)return false;
 auto owned=std::make_shared<ExtendedWork>(runtime,vm,subject,runtime.epoch.load());owned->host=&owned->executionHost;
 auto w=RegisterReceipt(owned,vm,subject,2,owned->executionHost.epoch);w->callerStack=stack;
 try{
  owned->inputs.assign(args.begin(),args.end());ExtendedTransport transport(vm);if(!transport)throw std::runtime_error("Frame1 unavailable");
  auto&host=*w->host;host.nativeContext=stack;host.vmOwnedAccess=true;host.attempt=&w->journal;
  std::shared_ptr<ExtendedNode>initial;
  if(continuation){if(!args[1].IsObject())throw std::runtime_error("invalid incoming Frame1");initial=transport.Restore(host,args[1].GetObject());}
  else{
   if(!args[1].IsInt())throw std::runtime_error("invalid program argument");int kind=args[1].GetSInt();if(kind<2||kind>=7)throw std::runtime_error("invalid program");
   initial=std::make_shared<ExtendedNode>(host,kind);if(kind<2)initial->values[0]=args[2];if(kind==5){initial->values[0]=args[4];initial->values[1]=args[2];}if(kind==6)initial->values[0]=args[3];
  }
  for(auto node=initial;node;node=node->parent)if(node->kind<2){receipts.Retire(w,ReceiptState::Cancelled);return false;}
  w->root=initial->kind;++extendedCalls[w->root];owned->executionTree.emplace(host,std::move(initial));w->tree=&*owned->executionTree;
  bool eligible=false;{dak::ExecutionDomain::TryWrite field(runtime.domain,true);eligible=field&&Owner()&&!entered&&host.Alive()&&ExtendedContract(subject);}
  w->state=ReceiptState::Running;
  if(eligible){struct Scope{bool prior=entered;Scope(){entered=true;}~Scope(){entered=prior;}}scope;w->tree->Run();}
  if(eligible&&!host.Alive()){receipts.Retire(w,ReceiptState::Cancelled);return false;}
  if(w->tree->aborted||host.Aborted()){w->state=NativeFaultState(w->journal);ReceiptLog(w,"native abort retained; caller error is not completion");return false;}
  w->done=w->tree->Done();w->yielded=w->tree->yielded;w->state=ReceiptState::Pending;
  result=Value(RE::BSScript::TypeInfo(transport.frameType->GetRawType()));
  if(!w->done||w->tree->top->kind==6)result.SetObject(transport.Capture(w->tree->top,w->done,w->yielded),transport.frameType->GetRawType());
  // Result already owns the typed Frame1 in the engine native output slot.
  // This is a successful synchronous transport, not an event dispatch receipt.
  if(w->done)++extendedCompleted[w->root];else if(w->yielded)++extendedYields[w->root];else ++extendedVM[w->root];
  receipts.Retire(w,w->done?ReceiptState::Completed:ReceiptState::Transferred);return true;
 }catch(const std::exception&e){
  w->state=w->state==ReceiptState::Pending?ReceiptState::ResultQuarantined:ReceiptState::ExecutionUnknown;ReceiptLog(w,e.what());return false;
 }catch(...){w->state=ReceiptState::ExecutionUnknown;ReceiptLog(w,"unknown extended exception; exact work retained");return false;}
}
void DriveExtendedEvent(const std::shared_ptr<PendingWork>&w,bool first=false){
 if(w->epoch!=runtime.epoch||runtime.loading){receipts.Retire(w,ReceiptState::Cancelled);return;}
 if(!Owner()||runtime.lifecycle||(!first&&(entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere()))){
  nativeScheduler->At(std::chrono::steady_clock::now()+std::chrono::milliseconds(16),[w]{DriveExtendedEvent(w);});return;
 }
 w->state=ReceiptState::Running;dak::extended::Progress progress;
 struct Scope{bool previous=entered;Scope(){entered=true;}~Scope(){entered=previous;}}scope;
 try{progress=dak::extended::AdvanceEvent(*w->tree);}catch(...){w->state=ReceiptState::ExecutionUnknown;ReceiptLog(w,"extended native instruction exception; no prefix replay");return;}
 if(!w->host->Alive()){receipts.Retire(w,ReceiptState::Cancelled);return;}
 if(progress==dak::extended::Progress::Aborted){w->state=NativeFaultState(w->journal);ReceiptLog(w,"extended NativeAborted retained");return;}
 if(progress==dak::extended::Progress::Complete){receipts.Retire(w,ReceiptState::Completed);auto count=++extendedCompleted[w->root];if(count==1||count%128==0)spdlog::info("extended_event_commit program={} completed={} noPapyrusEventStack=true",dak::extended::definitions[w->root].name,count);return;}
 if(progress==dak::extended::Progress::NativeAgain){
  ++extendedYields[w->root];nativeScheduler->At(std::chrono::steady_clock::now()+std::chrono::milliseconds(16),[w]{DriveExtendedEvent(w);});return;
 }
 w->done=false;w->yielded=false;w->state=ReceiptState::Pending;PublishReceipt(w);
}
struct ExtendedEventAPI {
 VM*vm;RE::VMHandle handle;const Name&event;ObjectPtr subject;int kind;const char*reason="extended event fallback";
 std::shared_ptr<PendingWork>work;ExtendedHost*host{};ExtendedTree*tree{};
 using Packet=IngressAPI::Packet;using Scope=IngressAPI::Scope;
 bool Eligible(){
  if(!extendedReady||!Owner()||entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere()||runtime.loading||runtime.lifecycle)return false;
  return Capable(vm,handle,subject,reason,&event);
 }
 Scope Enter(){return {};}
 void Original(Args*args){priorEvent(vm,handle,event,args);}
 Packet Pack(Args*args){RE::BSScrapArray<Value>values;if(!(*args)(values))return {};Packet p;p.valid=true;for(auto&v:values)p.values.push_back(v);return p;}
 void Replay(const Packet&p){Packed copy(p.values.Copy());Original(&copy);}
 bool Prepare(const Packet&p)try{
  if(p.values.size()!=std::size_t(kind<2?1:0)||(kind<2&&!p.values[0].IsString()))return false;
  auto owned=std::make_shared<ExtendedWork>(runtime,vm,subject,runtime.epoch.load());
  host=&owned->executionHost;owned->executionTree.emplace(*host,kind);tree=&*owned->executionTree;
  if(kind<2)tree->top->values[0]=p.values[0];
  owned->host=host;owned->tree=tree;owned->root=kind;host->attempt=&owned->journal;
  work=RegisterReceipt(std::move(owned),vm,subject,1,host->epoch);return true;
 }catch(...){return false;}
 void Execute(){++extendedCalls[kind];DriveExtendedEvent(work,true);}

};
bool TryExtendedEvent(VM*vm,RE::VMHandle handle,const Name&name,Args*args,ObjectPtr subject)try{int kind=NameIs(name.c_str(),"OnInit")?2:NameIs(name.c_str(),"OnPlayerLoadGame")?3:-1;if(kind<0)return false;ExtendedEventAPI api{vm,handle,name,std::move(subject),kind};dak::Ingress(api,args);return true;}catch(...){Log("extended_ingress_exception",-1,"resource/foreign exception; producer not resampled");return true;}
bool BindExtended(VM*vm){
 try{
  if(!vm->BindNativeMethod(new ReceiptAckNative([](int ticket,std::string_view token,const ObjectPtr&caller,const Name&method){
   if(!Owner()||runtime.loading||runtime.lifecycle)return false;
   int channel=NameIs(method.c_str(),"DAKN_FinishReceipt1")?1:-1;
   if(channel<0)return false;
   auto w=receipts.Claim(ticket,runtime.epoch,reinterpret_cast<std::uintptr_t>(caller.get()),channel,token);if(!w)return false;
   if(w->yielded)++extendedYields[w->root];else ++extendedVM[w->root];
   try{spdlog::info("DAK receipt={} ownership=VM acceptedAtEntry=true handlerCompletionNotClaimed=true",ticket);}catch(...){}
   return true;
  })))return false;
  receiptReady=true;
  if(!vm->BindNativeMethod(new FrameNative(vm,"Begin1",false,[](VM&v,std::uint32_t s,std::span<const Value>a,Value&r,const ObjectPtr&c){return RunExtended(v,s,a,r,false,c);})))return false;
  if(!vm->BindNativeMethod(new FrameNative(vm,"ContinueFrame1",true,[](VM&v,std::uint32_t s,std::span<const Value>a,Value&r,const ObjectPtr&c){return RunExtended(v,s,a,r,true,c);})))return false;
  return true;
 }catch(const std::exception&e){spdlog::error("DAK extended interface unavailable: {}",e.what());return false;}
}
bool Bind(RE::BSScript::IVirtualMachine*base){
 base->RegisterFunction("Invalidate","DAKNativeCrosshair",Invalidate,true);base->RegisterFunction("Claim","DAKNativeCrosshair",Claim,true);base->RegisterFunction("Complete","DAKNativeCrosshair",Complete,true);
 base->RegisterFunction("SetHarvestIfDifferent","DAKNativeCrosshair",SetHarvest,false);
 base->RegisterFunction("ExtendedAvailable1","DAKNativeCrosshair",ExtendedAvailable1,true);
 base->RegisterFunction("PendingReceiptCount1","DAKNativeCrosshair",+[](RE::StaticFunctionTag*){return int(receipts.Count());},true);
 base->RegisterFunction("ReceiptState1","DAKNativeCrosshair",+[](RE::StaticFunctionTag*,int id){auto w=receipts.Find(id);return w?int(w->state.load()):-1;},true);
 base->RegisterFunction("RetryPublications1","DAKNativeCrosshair",+[](RE::StaticFunctionTag*){if(auto tasks=SKSE::GetTaskInterface())tasks->AddTask([]{PumpReceipts(true);});},false);
 base->RegisterFunction("CancelReceipt1","DAKNativeCrosshair",+[](RE::StaticFunctionTag*,int id){if(!Owner())return false;auto w=receipts.Find(id);if(!w)return false;receipts.Retire(w,ReceiptState::Cancelled);return true;},false);
 auto vm=static_cast<VM*>(base);boundVM=vm;
 base->RegisterFunction("AttachNative","DAKNativeCrosshair",+[](RE::StaticFunctionTag*,RE::BGSRefAlias*a){if(runtime.ready&&boundVM&&strictBindings.Attach(*boundVM,a))strictEngine.Attach();},false);
 base->RegisterFunction("NativeLastRef","DAKNativeCrosshair",+[](RE::StaticFunctionTag*){return strictState.last.get();},false);
 base->RegisterFunction("NativeLastSeed","DAKNativeCrosshair",+[](RE::StaticFunctionTag*){return RE::TESForm::LookupByID(strictState.nativeSeed.load());},false);
 base->RegisterFunction("NativeSeedReference","DAKNativeCrosshair",+[](RE::StaticFunctionTag*){return RE::TESForm::LookupByID<RE::TESObjectREFR>(strictState.nativeSeedReferenceID.load());},false);
 base->RegisterFunction("SetNativeLastSeed","DAKNativeCrosshair",+[](RE::StaticFunctionTag*,RE::TESForm*form){strictState.nativeSeed=form?form->GetFormID():0;},false);
 base->RegisterFunction("SetNativeSeedReference","DAKNativeCrosshair",+[](RE::StaticFunctionTag*,RE::TESObjectREFR*reference){strictState.nativeSeedReferenceID=reference?reference->GetFormID():0;strictState.nativeSeedRef=dak::strict::Ref(reference);},false);
 liveLastRef=+[]()->RE::TESObjectREFR*{return strictState.last.get();};
 liveFieldChanged=+[](ObjectPtr o){if(o)strictBindings.NoticeBound(o,o->GetHandle());};
 extendedReady=BindExtended(vm);auto table=*reinterpret_cast<void***>(base);
 installed.reserve(32);
 bool ok=TaskletHook::Install(REL::Relocation<void*>(REL::ID(105176)).get());
 ok=ok&&UpdatePump::Install(runtime.domain,table[4],Hook,+[]{PumpReceipts(false);});
 ok=ok&&UpdatePump2::Install(runtime.domain,table[5],Hook,+[]{PumpReceipts(false);});
 ok=ok&&ReaderHook<bool(VM*,const char*),3>::Install(table[0x11]);
 ok=ok&&ReaderHook<bool(VM*,RE::BSScript::IFunction*),4>::Install(table[0x18]);
 ok=ok&&ReaderHook<bool(VM*,const Name&,void*,ObjectPtr&),5>::Install(table[0x14]);
 ok=ok&&ReaderHook<bool(VM*,const Name&,ObjectPtr&),6>::Install(table[0x15]);
 ok=ok&&ReaderHook<void(VM*,RE::VMHandle),7>::Install(table[0x1e]);
 ok=ok&&PropertyWriteHook::Install(table[0x20]);
 ok=ok&&ReaderHook<bool(VM*,ObjectPtr&,const char*,Value&),9>::Install(table[0x21]);
 ok=ok&&ReaderHook<bool(const VM*,const ObjectPtr&,std::uint32_t,Value&),10>::Install(table[0x22]);
 ok=ok&&ReaderHook<bool(const VM*,RE::VMHandle,const Name&,std::int32_t,Value&),11>::Install(table[0x23]);
 auto bind=static_cast<RE::BSScript::IVMObjectBindInterface*>(vm);auto bt=*reinterpret_cast<void***>(bind);
 using B=RE::BSScript::IVMObjectBindInterface;
 ok=ok&&BindingHook<12>::Install(bt[3]);
 ok=ok&&BindingHook<13>::Install(bt[4]);
 ok=ok&&ReaderHook<void(B*,RE::VMHandle),14>::Install(bt[5]);
 ok=ok&&ReaderHook<void(B*,RE::VMHandle),15>::Install(bt[6]);
 ok=ok&&ReaderHook<void(B*,RE::VMHandle),16>::Install(bt[7]);
 ok=ok&&ReaderHook<void(B*,const ObjectPtr&),17>::Install(bt[8]);
 ok=ok&&ReaderHook<bool(B*,const Name&,std::uint32_t,ObjectPtr&),18>::Install(bt[9]);
 ok=ok&&ReaderHook<bool(B*,ObjectPtr&,void*,bool),19>::Install(bt[10]);
 auto save=static_cast<RE::BSScript::IVMSaveLoadInterface*>(vm);auto st=*reinterpret_cast<void***>(save);
 ok=ok&&Hook(st[1],reinterpret_cast<void*>(&Save),reinterpret_cast<void**>(&priorSave));
 ok=ok&&Hook(st[2],reinterpret_cast<void*>(&Load),reinterpret_cast<void**>(&priorLoad));
 ok=ok&&Hook(st[7],reinterpret_cast<void*>(&Drop),reinterpret_cast<void**>(&priorDrop));
 ok=ok&&Hook(table[0x24],reinterpret_cast<void*>(&Event),reinterpret_cast<void**>(&priorEvent));
 runtime.ready=ok;
 if(!ok){for(auto i=installed.rbegin();i!=installed.rend();++i)MH_RemoveHook(*i);installed.clear();spdlog::error("DAK native ingress not armed: execution fence hook transaction failed; own crosshair disabled, independent consumers retained");}
 else spdlog::info("DAK 3.3.0 armed: SKSE native crosshair source, no own VM registration/dispatch/fallback; native LastRef serialization; independent binding index; native engine notifications and asynchronous logging; extended receipts retained; NEW GAME REQUIRED");
 return true;
}
void SaveNative(SKSE::SerializationInterface*i){
 auto put=[&](std::uint32_t type,RE::FormID id){if(i->OpenRecord(type,1))i->WriteRecordData(&id,sizeof(id));};
 put('DAKL',strictState.last?strictState.last->GetFormID():0u);put('DAKS',strictState.nativeSeed.load());put('DAKR',strictState.nativeSeedRef?strictState.nativeSeedRef->GetFormID():0u);
 if(plantMenus){auto pending=plantMenus->Save();if(!pending.empty()&&i->OpenRecord('DAKP',1))i->WriteRecordData(pending.data(),std::uint32_t(pending.size()*sizeof(dak::plant::Saved)));}
}
void LoadNative(SKSE::SerializationInterface*i){
 restoredPlantMenus.clear();std::uint32_t type,version,length;
 auto resolve=[&](RE::FormID old){RE::FormID id{};return old&&i->ResolveFormID(old,id)?id:0u;};
 while(i->GetNextRecordInfo(type,version,length)){
  if(version!=1)continue;
  if(length==4&&(type=='DAKL'||type=='DAKS'||type=='DAKR')){RE::FormID old{};if(i->ReadRecordData(&old,4)!=4)continue;auto id=resolve(old);
   if(type=='DAKL')strictState.last=dak::strict::Ref(RE::TESForm::LookupByID<RE::TESObjectREFR>(id));
   else if(type=='DAKS')strictState.nativeSeed=id;
   else {strictState.nativeSeedRef=dak::strict::Ref(RE::TESForm::LookupByID<RE::TESObjectREFR>(id));strictState.nativeSeedReferenceID=strictState.nativeSeedRef?id:0;}
  }else if(type=='DAKP'&&length%sizeof(dak::plant::Saved)==0&&length<=1024*sizeof(dak::plant::Saved)){
   restoredPlantMenus.resize(length/sizeof(dak::plant::Saved));if(i->ReadRecordData(restoredPlantMenus.data(),length)!=length){restoredPlantMenus.clear();continue;}
   for(auto&v:restoredPlantMenus){v.container=resolve(v.container);v.filter=resolve(v.filter);v.oldSeed=resolve(v.oldSeed);v.decisionSeed=resolve(v.decisionSeed);if(v.decision==1&&!v.decisionSeed)v.decision=2;}
  }
 }
}
void Message(SKSE::MessagingInterface::Message*m){if(!m)return;using M=SKSE::MessagingInterface;
 
 if(m->type==M::kDataLoaded&&plantMenus)plantMenus->Attach();
 if(m->type==M::kDataLoaded&&!pauseSinkInstalled){if(auto ui=RE::UI::GetSingleton()){ui->AddEventSink<RE::MenuModeChangeEvent>(&pauseBoundary);pauseSinkInstalled=true;}}
 if(m->type==M::kPreLoadGame){runtime.loading=true;++runtime.epoch;CancelReceipts("pre-load world boundary");if(plantMenus)plantMenus->Boundary();strictBindings.Clear();strictEngine.Boundary();}
 else if(m->type==M::kPostLoadGame){runtime.loading=false;if(plantMenus){plantMenus->Restore(restoredPlantMenus);restoredPlantMenus.clear();}if(nativeScheduler){nativeScheduler->Binding();nativeScheduler->Cross();}}
 else if(m->type==M::kNewGame){++runtime.epoch;CancelReceipts("new world");/* VM Revert/Load cancels the prior native world. Preserve an early new-world AttachNative. */runtime.loading=false;if(nativeScheduler){nativeScheduler->Binding();nativeScheduler->Cross();}}
 Log("SKSE_message");
}
}
extern "C" __declspec(dllexport) constinit auto SKSEPlugin_Version=[]{SKSE::PluginVersionData v;v.PluginVersion({3,3,0,0});v.PluginName("DAKNativeCrosshair");v.UsesAddressLibrary();v.UsesUpdatedStructs();v.MinimumRequiredXSEVersion(REL::Version{2,2,8,0});v.CompatibleVersions({SKSE::RUNTIME_SSE_1_6_1170});return v;}();
SKSEPluginLoad(const SKSE::LoadInterface*skse){
 GUID guid{};if(FAILED(CoCreateGuid(&guid)))return false;
 processSession=fmt::format("{:08x}-{:04x}-{:04x}-{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}",guid.Data1,guid.Data2,guid.Data3,guid.Data4[0],guid.Data4[1],guid.Data4[2],guid.Data4[3],guid.Data4[4],guid.Data4[5],guid.Data4[6],guid.Data4[7]);
 SKSE::Init(skse);
 nativeScheduler=std::make_unique<dak::strict::Scheduler>([](std::function<void()>task){if(auto tasks=SKSE::GetTaskInterface())tasks->AddTask(std::move(task));else throw std::runtime_error("SKSE native task interface unavailable");},PumpNativeCross,PumpNativeBindings);
 plantMenus=std::make_unique<PlantMenus>(runtime,strictState,*nativeScheduler);
 strictEngine.SetWake(+[]{if(nativeScheduler)nativeScheduler->Cross();});
 strictBindings.notify=+[]{if(nativeScheduler)nativeScheduler->Binding();};
 strictBindings.pure=[](std::function<void()> job){nativeScheduler->Pure(std::move(job));};if(auto path=SKSE::log::log_directory()){*path/=L"DAKNativeCrosshair.log";auto sink=std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(),true);spdlog::init_thread_pool(256,1);spdlog::set_default_logger(std::make_shared<spdlog::async_logger>("DAKNative",sink,spdlog::thread_pool(),spdlog::async_overflow_policy::overrun_oldest));}
 spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");spdlog::flush_on(spdlog::level::info);
 auto status=MH_Initialize();if(status!=MH_OK&&status!=MH_ERROR_ALREADY_INITIALIZED)return false;
 spdlog::info("DAKNativeCrosshair 3.3.0: native OnCrosshairRefChange/GetBaseObject before event-stack creation; actual LastRef, no cached admission; no hash gates");
 if(auto serial=SKSE::GetSerializationInterface()){serial->SetUniqueID('DAKN');serial->SetSaveCallback(SaveNative);serial->SetLoadCallback(LoadNative);}
 auto p=SKSE::GetPapyrusInterface();auto m=SKSE::GetMessagingInterface();return p&&m&&p->Register(Bind)&&m->RegisterListener(Message);
}
