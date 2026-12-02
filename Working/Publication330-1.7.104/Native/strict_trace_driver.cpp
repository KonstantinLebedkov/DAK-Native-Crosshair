#include "StrictProgram.h"
#include "NativeScalar.h"
#include <bit>
#include <cstdint>
#include <stdexcept>
namespace {
struct Value {
 std::uint64_t tag{},payload{};
 explicit operator bool()const{return payload!=0;}
 bool operator==(const Value&)const=default;
};
using Callback=int(void*,int,const char*,const char*,const Value*,int,Value*);
struct Host {
 using Ref=Value;using Form=Value;using Alias=Value;using Actor=Value;
 Callback*callback;void*context;
 Value Invoke(int op,const char*name,const char*type,const Value*args=nullptr,int count=0){
  Value out;if(callback(context,op,name,type,args,count,&out)!=1)throw std::runtime_error("controlled backend failure");return out;
 }
 Value Field(const char*n){return Invoke(0,n,nullptr);}
 void Write(const char*n,Value v){Invoke(1,n,nullptr,&v,1);}
 Value Call(const char*name,Value base,const Value*args=nullptr,int count=0,const char*type=nullptr){
  Value values[10]{base};for(int i=0;i<count;++i)values[i+1]=args[i];return Invoke(4,name,type,values,count+1);
 }
 Value Cast(Value v,const char*type){return Invoke(2,nullptr,type,&v,1);}
 Value Property(Value v,const char*n){return Invoke(5,n,nullptr,&v,1);}
 static Value Float(float f){return {4,std::bit_cast<std::uint32_t>(f)};}
 static float Number(Value v){return std::bit_cast<float>(std::uint32_t(v.payload));}
 Ref LastRef(){return Field("LastRef");}void LastRef(Ref v){Write("LastRef",v);}
 Form Base(Ref r){return Call("GetBaseObject",r);}
 Form PlanterBase(){return Field("::BYOHPlanterSoil_var");}
 Form LastSeed(){return Field("::LastSeed_var");}
 Alias SeedAlias(){
  auto quest=Call("GetOwningQuest",Invoke(6,nullptr,nullptr));
  Value name{2,reinterpret_cast<std::uint64_t>("Seed")};
  return Cast(Call("GetAliasByName",quest,&name,1),"ReferenceAlias");
 }
 Ref LastSeedRef(){return Field("::LastSeedRef_var");}
 void ForceSeedAlias(Alias a,Ref r){Call("ForceRefTo",a,&r,1);}
 float ShowMessages(){return Number(Call("GetValue",Field("::DAK_PlanterShowMessages_var")));}
 bool Greater(float a,float b){return dak::strict::ScalarCompare(a,b)>0;}
 bool NotEqual(float a,float b){return dak::strict::ScalarCompare(a,b)!=0;}
 Actor Player(){return Call("GetPlayer",{},nullptr,0,"Game");}
 int SeedCount(Actor p,Form seed){return int(Call("GetItemCount",p,&seed,1).payload);}
 dak::strict::Delivery Show(dak::strict::Message kind,std::uint64_t,std::uint64_t){
  Value args[9];for(auto&v:args)v=Float(0);
  Call("Show",Field(kind==dak::strict::Message::NoMoreSeeds?"::DAK_NoMoreSeeds_var":"::DAK_LastSeedInfo_var"),args,9);
  return dak::strict::Delivery::Immediate;
 }
 void NoSeeds(float v){auto value=Float(v);Call("SetValue",Field("::DAK_NoSeeds_var"),&value,1);}
 Ref Container(Ref r){auto soil=Cast(r,"BYOHPlanterSoilScript");return Cast(Property(soil,"PlanterContainer"),"BYOHPlanterContainerScript");}
 Ref PlantedFlora(Ref r){return Property(r,"plantedFloraRef");}
 float ReadyToHarvest(){return Number(Call("GetValue",Field("::DAK_ReadyToHarvest_var")));}
 void ReadyToHarvest(float v){auto value=Float(v);Call("SetValue",Field("::DAK_ReadyToHarvest_var"),&value,1);}
};
}
extern "C" __declspec(dllexport) int RunStrict(Callback*callback,void*context,Value reference){
 Host host{callback,context};dak::strict::Program program(host,reference,1,1);
 return int(program.Run());
}

extern "C" __declspec(dllexport) int RunStrictSliced(Callback*callback,void*context,Value reference){
 Host host{callback,context};dak::strict::Program program(host,reference,1,1);
 while(program.status==dak::strict::Status::Ready)program.Step();
 return int(program.status);
}
