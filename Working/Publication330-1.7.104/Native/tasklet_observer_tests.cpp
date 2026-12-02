#include "SDKFrameFixture.h"
#include "TaskletObserver.h"
#include "StrictBindings.h"
#include <Windows.h>
using T=RE::BSScript::Internal::CodeTasklet;
using Frame=RE::BSScript::StackFrame;
static_assert(offsetof(T,stack)==0x10&&offsetof(T,topFrame)==0x30);
static_assert(offsetof(RE::BSScript::Stack,top)==0x60&&offsetof(Frame,self)==0x28);
struct Context {
 inline static dak::ExecutionDomain domain;
 inline static std::uint64_t epoch=1;
 inline static unsigned notified{},called{};
 inline static RE::BSScript::Object*expected{};
 static auto&Domain(){return domain;}static auto Epoch(){return epoch;}
 static bool Alive(std::uint64_t e){return e==epoch;}
 static bool Relevant(RE::BSScript::ObjectTypeInfo*t){return dak::strict::Bindings::RelevantType(t);}
 static void Notify(ObjectPtr object){check(domain.ReadingHere(),"observer fence kept");check(object.get()==expected,"original receiver retained");++notified;}
};
using Hook=dak::TaskletObserver<Context>;
struct Input {
 void*tmem{},*smem{},*fmem{};T*t{};RE::BSScript::Stack*s{};Frame*f{};
 static void*Page(){auto p=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);check(p!=nullptr,"allocate");return p;}
 Input(ObjectPtr object,bool hasFrame=true,bool scalar=false){
  tmem=Page();smem=Page();fmem=Page();
  t=reinterpret_cast<T*>(tmem);s=reinterpret_cast<RE::BSScript::Stack*>(smem);f=reinterpret_cast<Frame*>(fmem);
  new(&f->self)Value();if(scalar)f->self.SetFloat(1);else if(object)f->self.SetObject(object);
  t->stack=s;s->top=hasFrame?f:nullptr;
  // Actual crash condition: non-null, unprepared scratch topFrame.
  t->topFrame=reinterpret_cast<Frame*>(3);
 }
 void Retire(){
  f->self.~Variable();
  for(auto p:{tmem,smem,fmem}){DWORD old{};check(VirtualProtect(p,4096,PAGE_NOACCESS,&old)!=0,"retire input pages");}
 }
 ~Input(){for(auto p:{tmem,smem,fmem})VirtualFree(p,0,MEM_RELEASE);}
};
Input*input{};bool boundary{};
void Original(T*t){
 ++Context::called;check(Context::domain.ReadingHere(),"prior execution fence");
 check(t->topFrame==reinterpret_cast<Frame*>(3),"scratch frame must not be pre-written");
 // Simulate the real engine preparation, then arbitrary pop/retirement.
 t->topFrame=t->stack->top;
 input->Retire();
 if(boundary)++Context::epoch;
}
int main()try{
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 engineServices();FixtureVM vm(0);auto object=vm.object(vm.type("DAK_AddonsCollectionQuestScript"));Context::expected=object.get();Hook::prior=Original;
 auto foreign=vm.object(vm.type("Sexy_LawsAdherenceAliasScript"));
 for(int mode=0;mode<5;++mode){
  auto before=Context::notified;boundary=mode==3;
  Input invocation(mode==4?foreign:object,mode!=1,mode==2);input=&invocation;
  Hook::Call(invocation.t);
  check(Context::notified==before+unsigned(mode==0),"notify only relevant receiver in same world");
  check(!Context::domain.ReadingHere(),"reader fence released");
 }
 check(Context::called==5,"prior exactly once per call");
 std::cout<<"PASS production TaskletObserver: scratch topFrame=3, canonical stack.top, scalar/empty frame, prior retires all tasklet/stack/frame pages, epoch cancellation, retained receiver and fence. No game process.\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
