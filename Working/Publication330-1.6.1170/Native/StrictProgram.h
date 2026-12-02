#pragma once
#include <cstdint>
#include <exception>
#include <utility>
namespace dak::strict {
enum class Status {Ready,WaitingUI,Complete,Unknown,Cancelled,Deferred};
struct Deferred final:std::exception {};
enum class Message {NoMoreSeeds,LastSeedInfo};
enum class Delivery {Immediate,Pending};
// Native-only policy core. Backend must supply engine operations and a live
// state view WITHOUT VM entry. No backend is falsely supplied by calling
// NativeFunctionBase, a Papyrus wrapper, or replaying the original event.
// Production engine backend is StrictEngine.h; bootstrap is StrictBindings.h.
template<class Backend>class Program {
public:
 using Ref=typename Backend::Ref;using Form=typename Backend::Form;using Alias=typename Backend::Alias;using Actor=typename Backend::Actor;
 enum class PC {CompareLast,Classify,ReadPlanterBase,ReadSeed,ResolveAlias,ReadSeedRef,ForceAlias,MessageFlag,CountForMessage,ReadMessageSeed,ReadMessageCount,Show,CountAfterMessage,ReadSuffixSeed,ReadSuffixCount,WriteNoSeeds,WriteLast,ReadSoilRef,ReadContainer,ReadFlora,ReadReady,WriteReady,ClearLast,ReadClearReady,WriteClearReady,Return};
 Backend&host;Ref reference,soil{},container{},flora{},forced{};Form seed{},base{};Alias alias{};Actor player{};int count{};float ready{};bool planted{},effects{};
 Status status{Status::Ready};PC pc{PC::CompareLast};Message message{};std::uint64_t ticket,epoch;
 Program(Backend&h,Ref r,std::uint64_t id,std::uint64_t world):host(h),reference(std::move(r)),ticket(id),epoch(world){}
 bool AcknowledgeUI(std::uint64_t id,std::uint64_t world){
  if(status!=Status::WaitingUI||ticket!=id||epoch!=world)return false;
  pc=PC::CountAfterMessage;status=Status::Ready;return true;
 }
 void Cancel(){status=Status::Cancelled;}
 Status Step(){
  if(status!=Status::Ready)return status;
  try{
   switch(pc){
    case PC::CompareLast:pc=reference==host.LastRef()?PC::Return:PC::Classify;break;
    case PC::Classify:
     if(!reference)pc=PC::ClearLast;
     else{base=host.Base(reference);pc=PC::ReadPlanterBase;}break;
    case PC::ReadPlanterBase:pc=base==host.PlanterBase()?PC::ReadSeed:PC::ClearLast;break;
    case PC::ReadSeed:seed=host.LastSeed();pc=seed?PC::ResolveAlias:PC::WriteLast;break;
    case PC::ResolveAlias:alias=host.SeedAlias();pc=PC::ReadSeedRef;break;
    case PC::ReadSeedRef:forced=host.LastSeedRef();pc=PC::ForceAlias;break;
    case PC::ForceAlias:effects=true;host.ForceSeedAlias(alias,forced);pc=PC::MessageFlag;break;
    case PC::MessageFlag:pc=host.Greater(host.ShowMessages(),0.0f)?PC::CountForMessage:PC::CountAfterMessage;break;
    case PC::CountForMessage:player=host.Player();pc=PC::ReadMessageSeed;break;
    case PC::ReadMessageSeed:seed=host.LastSeed();pc=PC::ReadMessageCount;break;
    case PC::ReadMessageCount:count=host.SeedCount(player,seed);message=count==0?Message::NoMoreSeeds:Message::LastSeedInfo;pc=PC::Show;break;
    case PC::Show:
     // Arm before publishing, so inline native completion is safe. Unknown
     // after a possible effect is retained and NEVER invokes the action again.
     effects=true;status=Status::WaitingUI;
     if(host.Show(message,ticket,epoch)==Delivery::Immediate&&status==Status::WaitingUI){pc=PC::CountAfterMessage;status=Status::Ready;}
     break;
    case PC::CountAfterMessage:player=host.Player();pc=PC::ReadSuffixSeed;break;
    case PC::ReadSuffixSeed:seed=host.LastSeed();pc=PC::ReadSuffixCount;break;
    case PC::ReadSuffixCount:count=host.SeedCount(player,seed);pc=PC::WriteNoSeeds;break;
    case PC::WriteNoSeeds:effects=true;host.NoSeeds(count==0?1.0f:0.0f);pc=PC::WriteLast;break;
    case PC::WriteLast:effects=true;host.LastRef(reference);pc=PC::ReadSoilRef;break;
    case PC::ReadSoilRef:soil=host.LastRef();pc=PC::ReadContainer;break;
    case PC::ReadContainer:container=host.Container(soil);pc=container?PC::ReadFlora:PC::ReadReady;break;
    case PC::ReadFlora:flora=host.PlantedFlora(container);planted=bool(flora);pc=PC::ReadReady;break;
    case PC::ReadReady:ready=host.ReadyToHarvest();pc=host.NotEqual(ready,planted?1.0f:0.0f)?PC::WriteReady:PC::Return;break;
    case PC::WriteReady:effects=true;host.ReadyToHarvest(planted?1.0f:0.0f);pc=PC::Return;break;
    case PC::ClearLast:effects=true;if(host.LastRef())host.LastRef(Ref{});pc=PC::ReadClearReady;break;
    case PC::ReadClearReady:ready=host.ReadyToHarvest();pc=host.NotEqual(ready,0.0f)?PC::WriteClearReady:PC::Return;break;
    case PC::WriteClearReady:effects=true;host.ReadyToHarvest(0.0f);pc=PC::Return;break;
    case PC::Return:status=Status::Complete;break;
   }
  }catch(const Deferred&){status=Status::Deferred;}catch(...){status=Status::Unknown;}
  return status;
 }
 // Cooperatively slice pure reads; once effects start, finish their ordered
 // transaction under this fence (or retain the existing Deferred/UI barrier).
 template<class More>Status Run(unsigned budget,More&&more){for(unsigned i=0;i<budget&&status==Status::Ready&&(effects||more());++i)Step();return status;}
 Status Run(unsigned budget=128){return Run(budget,[]{return true;});}
};
}
