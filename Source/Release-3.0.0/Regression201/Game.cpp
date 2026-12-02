#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <MinHook.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <vector>
#include <utility>
#include "GameHost.h"
#include "Ingress.h"
#include "ReaderHook.h"
#include "NamedStateLayout.h"
#include "ExtendedBridge.h"
namespace {
using namespace dak::game;
using Args=RE::BSScript::IFunctionArguments;
using Name=RE::BSFixedString;
using Callback=RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>;
Runtime runtime;
thread_local bool entered=false;
using EventFn=void(VM*,RE::VMHandle,const Name&,Args*);
using SaveFn=bool(RE::BSScript::IVMSaveLoadInterface*,RE::SaveStorageWrapper*,RE::SkyrimScript::SaveFileHandleReaderWriter*,bool);
// CommonLib's legacy declaration is incomplete; use the actual tested AE ABI.
using LoadFn=bool(RE::BSScript::IVMSaveLoadInterface*,RE::LoadStorageWrapper*,RE::SkyrimScript::SaveFileHandleReaderWriter*,bool*,bool*);
using DropFn=void(RE::BSScript::IVMSaveLoadInterface*);
EventFn*priorEvent{};SaveFn*priorSave{};LoadFn*priorLoad{};DropFn*priorDrop{};
std::vector<void*>installed;
bool Hook(void*target,void*replacement,void**prior){
 if(MH_CreateHook(target,replacement,prior)!=MH_OK)return false;
 if(MH_EnableHook(target)!=MH_OK){MH_RemoveHook(target);return false;}
 installed.push_back(target);return true;
}
template<class Signature,int ID>struct ReaderHook:dak::ReaderHook<Signature,ID>{
 static bool Install(void*target){return dak::ReaderHook<Signature,ID>::Install(runtime.domain,target,Hook);}
};
void Log(const char*stage,int pc=-1,const char*reason=""){
 spdlog::info("stage={} owner={} epoch={} sourceAllCrosshairDeliveries={} DAKIngress={} nativeCompletedDAK={} nativeGetBaseObjectDAK={} privateVMContinuationsDAK={} originalPassDAK={} wrongOwnerDAK={} fieldDefers={} propertyDefers={} dispatchFailures={} nativeFailures={} resumePC={} reason={}",stage,Owner(),runtime.epoch.load(),runtime.allCrosshair.load(),runtime.dakIngress.load(),runtime.nativeComplete.load(),runtime.getBaseCalls.load(),runtime.vmResume.load(),runtime.originalDAK.load(),runtime.wrongOwner.load(),runtime.fieldDefers.load(),runtime.propertyDefers.load(),runtime.dispatchFailures.load(),runtime.nativeFailures.load(),pc,reason);
}
struct Packed final:Args {
 std::vector<Value>values;
 explicit Packed(std::vector<Value>v):values(std::move(v)){}
 bool operator()(RE::BSScrapArray<Value>&out)const override{out.clear();for(auto const&v:values)out.push_back(v);return true;}
};
bool Capable(VM*vm,RE::VMHandle handle,const ObjectPtr&subject,const char*&reason){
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
 bool contract=false,resume=false;
 auto properties=type->GetPropertyIter();for(std::uint32_t i=0;i<type->GetNumProperties();++i)if(NameIs(properties[i].name.c_str(),"DAKN_NativeIngressContract2")&&properties[i].info.type.IsBool())contract=true;
 auto functions=type->GetMemberFuncIter();
 for(std::uint32_t i=0;i<type->GetNumMemberFuncs();++i){auto f=functions[i].func;
  if(!f||!NameIs(f->GetName(),"DAKN_Resume")||f->GetIsNative()||f->GetIsStatic()||!Named(f->GetReturnType(),"None")||f->GetParamCount()!=2+std::uint32_t(dak::resumeLocalIndices.size()))continue;
  bool valid=true;
  for(std::uint32_t j=0;j<f->GetParamCount();++j){Name name;RE::BSScript::TypeInfo param;f->GetParam(j,name,param);
   const char*expected=j==0?"ObjectReference":j==1?"Int":dak::symbols[dak::resumeLocalIndices[j-2]].type;
   valid=valid&&Named(param,expected);
  }resume=valid;
 }
 auto states=type->GetNamedStateIter();
 for(std::uint32_t i=0;i<type->GetNumNamedStates();++i)if(states[i].name==subject->currentState){
  if(dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&states[i],[](auto*f){return NameIs(f->GetName(),"OnCrosshairRefChange")||NameIs(f->GetName(),"DAKN_Resume");})){reason="active named state overrides event or continuation";return false;}
 }
 if(!contract)reason="DAKN_NativeIngressContract2 absent";else if(!resume)reason="exact-PC continuation signature unavailable";
 return contract&&resume;
}
struct IngressAPI {
 VM*vm;RE::VMHandle handle;const Name&name;ObjectPtr subject;std::uint64_t epoch;const char*reason="null producer or unknown ingress";
 std::optional<Host>host;std::optional<dak::Interpreter<Host>>frame;Value reference;std::vector<Value>continuation;
 struct Scope {bool previous=entered;Scope(){entered=true;}~Scope(){entered=previous;}};
 struct Packet {bool valid{};std::vector<Value>values;};
 bool Eligible(){
  if(!Owner()){++runtime.wrongOwner;reason="wrong game owner thread";return false;}
  epoch=runtime.epoch.load();
  if(entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere()){reason="reentrant VM/native source";return false;}
  if(runtime.loading||runtime.lifecycle){reason="lifecycle active";return false;}
  return Capable(vm,handle,subject,reason);
 }
 Scope Enter(){return {};}
 void Original(Args*args){auto n=++runtime.originalDAK;if(n==1||n%256==0)Log("original_DAK_fallback",-1,reason);priorEvent(vm,handle,name,args);}
 Packet Pack(Args*args){
  RE::BSScrapArray<Value>packed;if(!(*args)(packed))return {};
  Packet packet;packet.valid=true;packet.values.reserve(packed.size());for(auto const&v:packed)packet.values.push_back(v);return packet;
 }
 void Replay(const Packet&packet){Packed replay(packet.values);Original(&replay);}
 bool Prepare(const Packet&packet){
  if(packet.values.size()!=1){reason="argument count does not match original event";return false;}
  host.emplace(runtime,vm,subject,epoch);
  try{
   auto const&value=packet.values[0];
   if(!Empty(value)&&!value.IsObject()){reason="event parameter is not an ObjectReference";return false;}
   if(!host->Cast(value,"ObjectReference",reference)||(!Empty(value)&&Empty(reference))){reason="preserve original parameter conversion";return false;}
   continuation.resize(2+dak::resumeLocalIndices.size());frame.emplace(*host);frame->locals[dak::referenceParameter]=reference;
  }catch(...){reason="pre-effect preparation exception";return false;}
  return true;
 }
 void Execute(){
  auto result=dak::Outcome::ResumeVM;
  try{result=frame->Run();}catch(...){host->reason="pre-operation allocation/conversion exception";}
  if(!host->Alive()){Log("native_world_cancelled",frame->pc,host->reason);return;}
  if(result==dak::Outcome::NativeAborted){Log("native_handler_aborted",frame->pc,"registered non-latent native dispatch failed");return;}
  if(result==dak::Outcome::Complete){auto n=++runtime.nativeComplete;if(n==1||n%256==0)Log("native_ingress_commit");return;}
  // Transfer the exact unexecuted suffix and local roots directly to the VM.
  // No native event/receipt FIFO, admission latch or cached LastRef exists.
  continuation[0]=std::move(frame->locals[dak::referenceParameter]);continuation[1].SetSInt(frame->pc);
  for(std::size_t i=0;i<dak::resumeLocalIndices.size();++i)continuation[i+2]=std::move(frame->locals[dak::resumeLocalIndices[i]]);
  Packed payload(std::move(continuation));Callback callback;
  if(vm->DispatchMethodCall(subject,"DAKN_Resume",&payload,callback)){
   auto n=++runtime.vmResume;if(n==1||n%256==0)Log("native_to_vm_resume",frame->pc,host->reason);
  }else{
   ++runtime.dispatchFailures;spdlog::error("DAK exact-PC continuation refused by VM at {}; prefix is not replayed",frame->pc);Log("vm_resume_refused",frame->pc,host->reason);
  }
 }
};
bool TryExtendedEvent(VM*,RE::VMHandle,const Name&,Args*,ObjectPtr);
void Event(VM*vm,RE::VMHandle handle,const Name&name,Args*args){
 if(runtime.ready&&(NameIs(name.c_str(),"OnMenuOpen")||NameIs(name.c_str(),"OnMenuClose")||NameIs(name.c_str(),"OnInit")||NameIs(name.c_str(),"OnPlayerLoadGame"))){ObjectPtr target;if(vm->FindBoundObject(handle,"DAK_AddonsCollectionQuestScript",target)&&target&&TryExtendedEvent(vm,handle,name,args,std::move(target)))return;}
 if(!runtime.ready||!NameIs(name.c_str(),"OnCrosshairRefChange")){priorEvent(vm,handle,name,args);return;}
 ++runtime.allCrosshair;ObjectPtr subject;
 if(!vm->FindBoundObject(handle,"DAK_AddonsCollectionQuestScript",subject)||!subject){priorEvent(vm,handle,name,args);return;}
 ++runtime.dakIngress;
 IngressAPI api{vm,handle,name,std::move(subject),runtime.epoch.load()};dak::Ingress(api,args);
}
struct Life {
 dak::ExecutionDomain::Read reader;
 explicit Life():reader(runtime.domain){++runtime.lifecycle;}
 ~Life(){--runtime.lifecycle;}
};
bool Save(RE::BSScript::IVMSaveLoadInterface*self,RE::SaveStorageWrapper*storage,RE::SkyrimScript::SaveFileHandleReaderWriter*reader,bool reset){Life life;return priorSave(self,storage,reader,reset);}
bool Load(RE::BSScript::IVMSaveLoadInterface*self,RE::LoadStorageWrapper*storage,RE::SkyrimScript::SaveFileHandleReaderWriter*reader,bool*status,bool*invalid){Life life;++runtime.epoch;runtime.loading=true;auto result=priorLoad(self,storage,reader,status,invalid);if(!result)runtime.loading=false;return result;}
void Drop(RE::BSScript::IVMSaveLoadInterface*self){Life life;++runtime.epoch;priorDrop(self);}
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
bool RunExtended(VM&machine,std::uint32_t stack,std::span<const Value>args,Value&result,bool continuation,const ObjectPtr&caller){
 auto vm=&machine;ExtendedTransport transport(vm);if(!transport)return false;
 ObjectPtr subject;
 if(args[0].IsObject()&&args[0].GetObject()&&args[0].GetObject()->GetTypeInfo()&&NameIs(args[0].GetObject()->GetTypeInfo()->GetName(),"DAK_AddonsCollectionQuestScript"))subject=args[0].GetObject();
 else if(caller&&((args[0].IsObject()&&args[0].GetObject()&&args[0].GetObject()->GetHandle()==caller->GetHandle())||Empty(args[0])))subject=caller;
 else subject=ExtendedSubject(vm,args[0]);
 if(!subject)return false;
 ExtendedHost host(runtime,vm,subject,runtime.epoch.load());host.nativeContext=stack;host.vmOwnedAccess=true;
 std::shared_ptr<ExtendedNode>initial;
 if(continuation){if(!args[1].IsObject())return false;initial=transport.Restore(host,args[1].GetObject());}
 else{
  if(!args[1].IsInt())return false;int kind=args[1].GetSInt();if(kind<0||kind>=7)return false;
  initial=std::make_shared<ExtendedNode>(host,kind);
  if(kind==0||kind==1)initial->values[0]=args[2];
  if(kind==5){initial->values[0]=args[4];initial->values[1]=args[2];}
  if(kind==6)initial->values[0]=args[3];
 }
 const int start=initial->kind;++extendedCalls[start];
 bool eligible=false;
 {dak::ExecutionDomain::TryWrite field(runtime.domain,true);eligible=field&&Owner()&&!entered&&host.Alive()&&ExtendedContract(subject);}
 ExtendedTree tree(host,start);tree.top=std::move(initial);
 if(eligible){struct Scope{bool prior=entered;Scope(){entered=true;}~Scope(){entered=prior;}}scope;tree.Run();}
 if(tree.aborted||host.Aborted()||(eligible&&!host.Alive()))return false;
 bool done=tree.Done();
 if(done)++extendedCompleted[start];else if(tree.yielded)++extendedYields[start];else ++extendedVM[start];
 result=Value(RE::BSScript::TypeInfo(transport.frameType->GetRawType()));
 if(!done||tree.top->kind==6)result.SetObject(transport.Capture(tree.top,done,tree.yielded),transport.frameType->GetRawType());
 auto count=extendedCalls[start].load();if(count==1||count%128==0)spdlog::info("extended program={} calls={} nativeCompleted={} exactVM={} budgetYields={} owner={} reason={}",dak::extended::definitions[start].name,count,extendedCompleted[start].load(),extendedVM[start].load(),extendedYields[start].load(),Owner(),host.reason);
 return true;
}
struct ExtendedEventAPI {
 VM*vm;RE::VMHandle handle;const Name&event;ObjectPtr subject;int kind;const char*reason="extended event fallback";
 std::optional<ExtendedHost>host;std::optional<ExtendedTree>tree;
 using Packet=IngressAPI::Packet;using Scope=IngressAPI::Scope;
 bool Eligible(){
  if(!extendedReady||!Owner()||entered||runtime.domain.ReadingHere()||runtime.domain.WritingHere()||runtime.loading||runtime.lifecycle)return false;
  if(!Capable(vm,handle,subject,reason))return false;
  dak::ExecutionDomain::TryWrite access(runtime.domain);if(!access||!ExtendedContract(subject))return false;
  auto type=subject->GetTypeInfo();for(auto current=type;current;current=current->GetParent()){auto states=current->GetNamedStateIter();for(std::uint32_t i=0;i<current->GetNumNamedStates();++i)if(states[i].name==subject->currentState&&dak::AnyNamedStateFunction<RE::BSScript::IFunction>(&states[i],[&](auto*f){return NameIs(f->GetName(),event.c_str());}))return false;}return true;
 }
 Scope Enter(){return {};}
 void Original(Args*args){priorEvent(vm,handle,event,args);}
 Packet Pack(Args*args){RE::BSScrapArray<Value>values;if(!(*args)(values))return {};Packet p;p.valid=true;for(auto&v:values)p.values.push_back(v);return p;}
 void Replay(const Packet&p){Packed copy(p.values);Original(&copy);}
 bool Prepare(const Packet&p)try{if(p.values.size()!=std::size_t(kind<2?1:0)||(kind<2&&!p.values[0].IsString()))return false;host.emplace(runtime,vm,subject,runtime.epoch.load());tree.emplace(*host,kind);if(kind<2)tree->top->values[0]=p.values[0];return true;}catch(...){return false;}
 void Execute()try{
  ++extendedCalls[kind];tree->Run();if(tree->aborted||host->Aborted()||!host->Alive())return;
  if(tree->Done()){auto count=++extendedCompleted[kind];if(count==1||count%128==0)spdlog::info("extended_event_commit program={} completed={} noPapyrusEventStack=true",dak::extended::definitions[kind].name,count);return;}
  ExtendedTransport transport(vm);if(!transport){spdlog::error("DAK extended event continuation unavailable; prefix not replayed");return;}
  Value frame;frame.SetObject(transport.Capture(tree->top,false,tree->yielded),transport.frameType->GetRawType());Packed args({frame});Callback callback;
  if(!vm->DispatchMethodCall(subject,"DAKN_FinishFrame1",&args,callback))spdlog::error("DAK extended event exact continuation refused; prefix not replayed");
  else if(tree->yielded)++extendedYields[kind];else ++extendedVM[kind];
 }catch(...){spdlog::error("DAK extended event aborted after entry; prefix not replayed");}
};
bool TryExtendedEvent(VM*vm,RE::VMHandle handle,const Name&name,Args*args,ObjectPtr subject)try{int kind=NameIs(name.c_str(),"OnMenuOpen")?0:NameIs(name.c_str(),"OnMenuClose")?1:NameIs(name.c_str(),"OnInit")?2:3;ExtendedEventAPI api{vm,handle,name,std::move(subject),kind};dak::Ingress(api,args);return true;}catch(...){spdlog::error("DAK extended ingress resource/foreign exception; producer not resampled");return true;}
bool BindExtended(VM*vm){
 try{
  if(!vm->BindNativeMethod(new FrameNative(vm,"Begin1",false,[](VM&v,std::uint32_t s,std::span<const Value>a,Value&r,const ObjectPtr&c){return RunExtended(v,s,a,r,false,c);})))return false;
  if(!vm->BindNativeMethod(new FrameNative(vm,"ContinueFrame1",true,[](VM&v,std::uint32_t s,std::span<const Value>a,Value&r,const ObjectPtr&c){return RunExtended(v,s,a,r,true,c);})))return false;
  return true;
 }catch(const std::exception&e){spdlog::error("DAK extended interface unavailable: {}",e.what());return false;}
}
bool Bind(RE::BSScript::IVirtualMachine*base){
 base->RegisterFunction("Invalidate","DAKNativeCrosshair",Invalidate,true);base->RegisterFunction("Claim","DAKNativeCrosshair",Claim,true);base->RegisterFunction("Complete","DAKNativeCrosshair",Complete,true);
 base->RegisterFunction("SetHarvestIfDifferent","DAKNativeCrosshair",SetHarvest,false);
 base->RegisterFunction("ExtendedAvailable1","DAKNativeCrosshair",ExtendedAvailable1,true);
 auto vm=static_cast<VM*>(base);extendedReady=BindExtended(vm);auto table=*reinterpret_cast<void***>(base);
 installed.reserve(32);
 bool ok=ReaderHook<void(RE::BSScript::Internal::CodeTasklet*),0>::Install(REL::Relocation<void*>(REL::ID(105176)).get());
 ok=ok&&ReaderHook<void(VM*,float),1>::Install(table[4]);
 ok=ok&&ReaderHook<void(VM*,float),2>::Install(table[5]);
 ok=ok&&ReaderHook<bool(VM*,const char*),3>::Install(table[0x11]);
 ok=ok&&ReaderHook<bool(VM*,RE::BSScript::IFunction*),4>::Install(table[0x18]);
 ok=ok&&ReaderHook<bool(VM*,const Name&,void*,ObjectPtr&),5>::Install(table[0x14]);
 ok=ok&&ReaderHook<bool(VM*,const Name&,ObjectPtr&),6>::Install(table[0x15]);
 ok=ok&&ReaderHook<void(VM*,RE::VMHandle),7>::Install(table[0x1e]);
 ok=ok&&ReaderHook<bool(VM*,ObjectPtr&,const char*,Value&),8>::Install(table[0x20]);
 ok=ok&&ReaderHook<bool(VM*,ObjectPtr&,const char*,Value&),9>::Install(table[0x21]);
 ok=ok&&ReaderHook<bool(const VM*,const ObjectPtr&,std::uint32_t,Value&),10>::Install(table[0x22]);
 ok=ok&&ReaderHook<bool(const VM*,RE::VMHandle,const Name&,std::int32_t,Value&),11>::Install(table[0x23]);
 auto bind=static_cast<RE::BSScript::IVMObjectBindInterface*>(vm);auto bt=*reinterpret_cast<void***>(bind);
 using B=RE::BSScript::IVMObjectBindInterface;
 ok=ok&&ReaderHook<void(B*,ObjectPtr&,RE::VMHandle,bool),12>::Install(bt[3]);
 ok=ok&&ReaderHook<void(B*,ObjectPtr&,RE::VMHandle,bool),13>::Install(bt[4]);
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
 if(!ok){for(auto i=installed.rbegin();i!=installed.rend();++i)MH_RemoveHook(*i);installed.clear();spdlog::error("DAK native ingress not armed: execution fence hook transaction failed; original delivery retained");}
 else spdlog::info("DAK 2.0.1 native ingress armed: live original fields; 70-op native program; exact-PC Message.Show/custom/error/contended continuation; no save/load admission, no event registration changes");
 return true;
}
void Message(SKSE::MessagingInterface::Message*m){if(!m)return;using M=SKSE::MessagingInterface;
 if(m->type==M::kPreLoadGame){runtime.loading=true;++runtime.epoch;}
 else if(m->type==M::kPostLoadGame){runtime.loading=false;}
 else if(m->type==M::kNewGame){++runtime.epoch;runtime.loading=false;}
 Log("SKSE_message");
}
}
extern "C" __declspec(dllexport) constinit auto SKSEPlugin_Version=[]{SKSE::PluginVersionData v;v.PluginVersion({2,0,1,0});v.PluginName("DAKNativeCrosshair");v.UsesAddressLibrary();v.UsesUpdatedStructs();v.CompatibleVersions({SKSE::RUNTIME_SSE_1_6_1170});return v;}();
SKSEPluginLoad(const SKSE::LoadInterface*skse){
 SKSE::Init(skse);if(auto path=SKSE::log::log_directory()){*path/=L"DAKNativeCrosshair.log";auto sink=std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(),true);spdlog::set_default_logger(std::make_shared<spdlog::logger>("DAKNative",sink));}
 spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");spdlog::flush_on(spdlog::level::info);
 auto status=MH_Initialize();if(status!=MH_OK&&status!=MH_ERROR_ALREADY_INITIALIZED)return false;
 spdlog::info("DAKNativeCrosshair 2.0.1: native OnCrosshairRefChange/GetBaseObject before event-stack creation; actual LastRef, no cached admission; no hash gates");
 auto p=SKSE::GetPapyrusInterface();auto m=SKSE::GetMessagingInterface();return p&&m&&p->Register(Bind)&&m->RegisterListener(Message);
}
