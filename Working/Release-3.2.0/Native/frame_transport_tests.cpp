#include "SDKFrameFixture.h"
namespace baseline {
using VM=::FixtureVM;using Value=::Value;using Type=::Type;using ObjectPtr=::ObjectPtr;using ExtendedHost=::SDKHost;using ExtendedNode=dak::extended::Frame<ExtendedHost>;
inline bool NameIs(std::string_view a,std::string_view b){return dak::game::FrameNameEqual(a,b);}
#include "Regression20/OriginalTransport.inc"
}
using Node=dak::extended::Frame<SDKHost>;
using Transport=dak::game::FrameTransport<SDKHost,FixtureVM>;
template<class F>void rejects(F f,const char*expected){bool bad=false;try{f();}catch(std::exception const&e){bad=std::string(e.what()).find(expected)!=std::string::npos;}check(bad,expected);}
void testMode(int mode){
 pool.clear();FixtureVM vm(mode);SDKHost host{vm};Transport transport(&vm);baseline::ExtendedTransport old(&vm);
 check(bool(transport),"transport type lookup");auto first=std::make_shared<Node>(host,2);
 if(mode==0)check(bool(old.Capture(first,false,false)),"old positive control");
 else rejects([&]{old.Capture(first,false,false);},"frame field declaration missing");
 unsigned captured=0;
 for(int k=0;k<7;++k){auto&d=dak::extended::definitions[k];for(int pc=0;pc<=int(d.code.size());++pc){
  auto node=std::make_shared<Node>(host,k);node->pc=pc;
  for(auto i:d.slots){auto&v=node->values[i];if(v.IsInt())v.SetSInt(47+i);else if(v.IsBool())v.SetBool(i%2);else if(v.IsFloat())v.SetFloat(12.75f);else if(v.IsString())v.SetString("Original string state");}
  auto frame=transport.Capture(node,false,pc%2);auto restored=transport.Restore(host,frame);
  check(restored->kind==k&&restored->pc==pc,"capture/restore kind/PC");
  check(!dak::game::FramePrivateSlot(frame,"Done")->GetBool(),"Done");check(dak::game::FramePrivateSlot(frame,"Yielded")->GetBool()==bool(pc%2),"Yielded");
   for(auto i:d.slots)check(std::memcmp(&restored->values[i],&node->values[i],16)==0,"typed local/payload identity");++captured;
 }}
 auto root=std::make_shared<Node>(host,2),middle=std::make_shared<Node>(host,4),child=std::make_shared<Node>(host,5);root->pc=1;middle->pc=7;child->pc=11;middle->parent=root;child->parent=middle;
 auto chain=transport.Capture(child,false,true);auto restored=transport.Restore(host,chain);
 check(restored->kind==5&&restored->pc==11&&restored->parent->kind==4&&restored->parent->pc==7&&restored->parent->parent->kind==2,"three-level chain");
 auto frame=transport.New();Value bad;bad.SetBool(true);rejects([&]{transport.Put(frame,"Program",bad);},"typed continuation local mismatch");
 rejects([&]{transport.Put(frame,"DoesNotExist",bad);},"missing typed frame field");
 auto ref=Value(vm.fieldType("ObjectReference"));auto actor=Value(vm.fieldType("Actor"));
 transport.Put(frame,"ResultRefs",Value());check(dak::game::FramePrivateSlot(frame,"ResultRefs")->GetType()==vm.fieldType("ObjectReference[]"),"None -> declared array");
 auto field=std::find_if(std::begin(frameFields),std::end(frameFields),[](auto&f){return lower(f.type)=="objectreference";});check(field!=std::end(frameFields),"reference field exists");
 transport.Put(frame,field->name,ref);rejects([&]{transport.Put(frame,field->name,actor);},"typed continuation local mismatch");
 Value live;live.SetObject(vm.object(vm.type("ObjectReference")),vm.type("ObjectReference")->GetRawType());transport.Put(frame,field->name,live);check(dak::game::FramePrivateSlot(frame,field->name)->GetObject()==live.GetObject(),"live object retained");
 auto result=std::make_shared<Node>(host,6);result->pc=int(dak::extended::definitions[6].code.size());result->result=vm.array();
 auto complete=transport.Capture(result,true,false);auto resultSlot=dak::game::FramePrivateSlot(complete,"ResultRefs");
 check(dak::game::FramePrivateSlot(complete,"Done")->GetBool()&&resultSlot->GetType()==vm.fieldType("ObjectReference[]"),"done result exact array type");
 check(resultSlot->GetArray()==result->result.GetArray()&&resultSlot->GetArray()->size()==100&&(*resultSlot->GetArray())[2].GetObject(),"100-element result identity/contents");
 auto&plant=dak::extended::definitions[6];auto arraySlot=std::find_if(plant.slots.begin(),plant.slots.end(),[&](int i){return lower(plant.symbols[i].type)=="objectreference[]";});check(arraySlot!=plant.slots.end(),"plant local array slot");
 result->pc=10;result->values[*arraySlot]=result->result;auto partial=transport.Capture(result,false,true);auto resumed=transport.Restore(host,partial);
 check(resumed->values[*arraySlot].GetArray()==result->result.GetArray(),"partial array retained without copy");
 auto propertyCount=transport.frameType->propertyCount;transport.frameType->propertyCount=0;rejects([&]{transport.Put(frame,"Program",bad);},"frame field declaration missing");transport.frameType->propertyCount=propertyCount;
 transport.Int(frame,"Program",99);transport.Int(frame,"PC",0);rejects([&]{transport.Restore(host,frame);},"invalid continuation program");
 transport.Int(frame,"Program",6);transport.Int(frame,"PC",-1);rejects([&]{transport.Restore(host,frame);},"invalid continuation PC");
 auto deeper=std::make_shared<Node>(host,5);deeper->parent=child;auto tooDeep=transport.Capture(deeper,false,false);rejects([&]{transport.Restore(host,tooDeep);},"invalid typed continuation chain");
 vm.refuse=true;rejects([&]{transport.Capture(first,false,false);},"cannot allocate typed VM continuation object");
 std::cout<<"PASS production Capture/Put/Restore actual SDK mode="<<mode<<" frames="<<captured<<"; original2.0 control; typed locals/None/objects/three-level chain/failures\n";
}
int main(){try{engineServices();for(int mode:{0,1,2})testMode(mode);check(incs==decs,"object references balanced");std::cout<<"PASS SDK references balanced; engine allocation/string/ref services controlled; not live Skyrim/ESS\n";return 0;}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
