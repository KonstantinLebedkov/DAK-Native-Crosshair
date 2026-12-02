#include "SDKFrameFixture.h"
#include "ReceiptLedger.h"
#include "OwnedExecution.h"
#include "InlineValues.h"
#include "IngressContract.h"
#include "Interpreter.h"
#include <functional>
struct SlotsTag{};struct OwnedTag{};struct InlineTag{};
template<class Tag>struct AllocStats{inline static unsigned allocations{},deallocations{};inline static bool fail{};};
template<class T,class Tag>struct CountingAllocator {
 using value_type=T;
 CountingAllocator()=default;template<class U>CountingAllocator(const CountingAllocator<U,Tag>&){}
 template<class U>struct rebind{using other=CountingAllocator<U,Tag>;};
 T*allocate(std::size_t n){if(AllocStats<Tag>::fail)throw std::bad_alloc();++AllocStats<Tag>::allocations;return std::allocator<T>{}.allocate(n);}
 void deallocate(T*p,std::size_t n){++AllocStats<Tag>::deallocations;std::allocator<T>{}.deallocate(p,n);}
 template<class U>bool operator==(const CountingAllocator<U,Tag>&)const{return true;}
};
using State=dak::receipt::State;
struct Work:dak::receipt::Base{};
struct CoHost:SDKHost{
 std::shared_ptr<int>root;
 unsigned defaults{};
 CoHost(FixtureVM&v,std::shared_ptr<int>r):SDKHost{v},root(std::move(r)){}
 Value Default(const char*n){++defaults;return SDKHost::Default(n);}
};
struct Func {
 RE::BSFixedString name;bool native{},global{};RE::BSScript::TypeInfo ret;
 std::vector<RE::BSScript::TypeInfo>params;unsigned returnReads{},paramReads{};
 RE::BSFixedString GetName(){return name;}
 bool GetIsNative(){return native;}bool GetIsStatic(){return global;}
 RE::BSScript::TypeInfo GetReturnType(){++returnReads;return ret;}
 unsigned GetParamCount(){return unsigned(params.size());}
 void GetParam(unsigned i,RE::BSFixedString&,RE::BSScript::TypeInfo&out){++paramReads;out=params.at(i);}
};
struct Metadata {
 struct Property{RE::BSFixedString name;struct{RE::BSScript::TypeInfo type;}info;};
 struct Function{std::shared_ptr<Func>func;};
 std::vector<Property>props;std::vector<Function>funcs;unsigned propertyScans{},functionScans{};
 Property*GetPropertyIter(){++propertyScans;return props.data();}
 Function*GetMemberFuncIter(){++functionScans;return funcs.data();}
 unsigned GetNumProperties(){return unsigned(props.size());}
 unsigned GetNumMemberFuncs(){return unsigned(funcs.size());}
};
void metadataTests(FixtureVM&vm){
 Metadata type;
 for(auto n:{"dakn_receiptcontract1","DAKN_NativeIngressContract2","DAKN_NativeBodyContract3"}){
  Metadata::Property p;p.name=n;p.info.type=vm.fieldType("Bool");type.props.push_back(p);
 }
 for(auto name:{"DAKN_ResumeReceipt1","DAKN_FinishReceipt1","DAKN_Resume","Unrelated"}){
  auto f=std::make_shared<Func>();f->name=name;f->ret=vm.fieldType("None");
  bool legacy=std::string_view(name)=="DAKN_Resume",ext=std::string_view(name)=="DAKN_FinishReceipt1";
  std::vector<const char*>names=legacy?std::vector<const char*>{"ObjectReference","Int"}:ext?std::vector<const char*>{"Int","String","DAKN_Frame1"}:std::vector<const char*>{"Int","String","ObjectReference","Int"};
  if(!ext)for(auto i:dak::resumeLocalIndices)names.push_back(dak::symbols[i].type);
  for(auto n:names)f->params.push_back(vm.fieldType(n));
  type.funcs.push_back({f});
 }
 auto inspect=[&]{return dak::game::InspectIngressContract(&type,[&](const RE::BSScript::TypeInfo&t,const char*n){return t==vm.fieldType(n);});};
 auto d=inspect();
 check(d.Receipts()&&d.ingressMarker&&d.legacyResume&&d.bodyMarker,"live combined contract accepted");
 check(type.propertyScans==1&&type.functionScans==1&&type.funcs[3].func->returnReads==0&&type.funcs[3].func->paramReads==0,"one property/function scan, unrelated signatures untouched");
 auto saved=type.funcs[0].func->params[0];type.funcs[0].func->params[0]=vm.fieldType("Bool");
 check(!inspect().Receipts(),"changed actual declaration not cached");type.funcs[0].func->params[0]=saved;
 type.funcs[1].func->native=true;check(!inspect().Receipts(),"native receipt override refused");type.funcs[1].func->native=false;
 type.props[0].info.type=vm.fieldType("Int");check(!inspect().Receipts(),"changed marker type seen");type.props[0].info.type=vm.fieldType("Bool");
 type.funcs[2].func->params[0]=vm.fieldType("Actor");check(!inspect().legacyResume,"changed legacy signature seen");
 type.funcs[2].func->params[0]=vm.fieldType("ObjectReference");check(inspect().Receipts()&&inspect().legacyResume,"restored live contract immediately accepted");
}
int main(){try{
 engineServices();
 {FixtureVM vm(1);
  metadataTests(vm);
  using Owned=dak::OwnedExecution<Work,CoHost,dak::Interpreter<CoHost>>;
  dak::receipt::Ledger<Work>store;auto root=std::make_shared<int>(7);std::weak_ptr<int>weak=root;
  auto w=std::allocate_shared<Owned>(CountingAllocator<Owned,OwnedTag>{},vm,std::move(root));
  check(AllocStats<OwnedTag>::allocations==1&&&w->executionFrame.host==&w->executionHost,"receipt/host/production interpreter share one allocation and correct reference");
  w->executionFrame.pc=18;auto id=store.Register(w)->id;w.reset();
  auto held=std::static_pointer_cast<Owned>(store.Find(id));
  check(!weak.expired()&&held->executionFrame.pc==18&&&held->executionFrame.host==&held->executionHost,"exact graph survives ingress scope");
  store.Retire(held,State::Completed);held.reset();check(weak.expired(),"combined roots released without ownership cycle");
  using Program=dak::OwnedProgram<Work,CoHost,dak::extended::Tree<CoHost>>;
  root=std::make_shared<int>(8);weak=root;
  auto program=std::make_shared<Program>(vm,std::move(root));program->executionTree.emplace(program->executionHost,0);
  auto node=program->executionTree->top;auto defaults=program->executionHost.defaults;
  program->executionTree.reset();program->executionTree.emplace(program->executionHost,node);
  check(program->executionTree->top==node&&program->executionHost.defaults==defaults,"adopted production tree keeps exact node without dummy frame initialization");
  auto pid=store.Register(program)->id;program.reset();
  check(!weak.expired(),"extended receipt owns host/tree after API scope");
  store.CancelAll();check(weak.expired()&&!store.Find(pid),"extended coallocated roots release on world cancel");node.reset();
  using Values=dak::InlineValues<Value,1,CountingAllocator<Value,InlineTag>>;
  Values empty;check(empty.size()==0&&AllocStats<InlineTag>::allocations==0,"empty event allocation free");
  Value v;v.SetSInt(17);Values one;one.reserve(1);one.push_back(v);
  check(one.size()==1&&one[0].GetSInt()==17&&AllocStats<InlineTag>::allocations==0,"one argument no vector allocation");
  AllocStats<InlineTag>::fail=true;try{one.reserve(2);}catch(const std::bad_alloc&){}
  check(one.size()==1&&one[0].GetSInt()==17,"spill allocation refusal retains inline input");AllocStats<InlineTag>::fail=false;
  v.SetBool(false);one.push_back(v);auto copied=one.Copy();
  check(copied.size()==2&&copied[0].GetSInt()==17&&copied[1].IsBool()&&!copied[1].GetBool(),"malformed two-argument event preserved for original binder");
  auto moved=std::move(one);check(moved.size()==2&&moved[0].GetSInt()==17,"spilled packet move preserves input");
 }
 check(incs==decs,"SDK object roots balance");
 {using Slots=CountingAllocator<std::shared_ptr<Work>,SlotsTag>;dak::receipt::Ledger<Work,Slots>store;
  for(int i=0;i<1000;++i){auto w=store.Register(std::make_shared<Work>());store.Retire(w,State::Completed);}
  check(store.Empty()&&AllocStats<SlotsTag>::allocations==1,"1000serial receipts one retained slot allocation");
  auto a=store.Register(std::make_shared<Work>());auto b=store.Register(std::make_shared<Work>());auto c=store.Register(std::make_shared<Work>());
  a->state=State::ExecutionUnknown;a->Unknown(0);c->state=State::PublicationUnknown;c->Unknown(0);
  auto bid=b->id;store.ExpireUnknown(10000);
  check(store.Count()==1&&store.Find(bid)==b&&!a->releaseNext&&!c->releaseNext,"expiry compacts sorted survivors and drains links");
  b.reset();store.CancelAll();auto allocations=AllocStats<SlotsTag>::allocations;
  auto d=store.Register(std::make_shared<Work>());check(AllocStats<SlotsTag>::allocations==allocations,"world cancel retains capacity");
  store.Retire(d,State::Cancelled);
 }
 {struct Drop:dak::receipt::Base{std::function<void()>onDrop;~Drop(){if(onDrop)onDrop();}};
  dak::receipt::Ledger<Drop>store;unsigned drops{};
  for(int i=0;i<4096;++i){auto w=std::make_shared<Drop>();w->onDrop=[&]{(void)store.Count();++drops;};w->state=State::ExecutionUnknown;w->Unknown(0);store.Register(w);}
  check(store.ExpireUnknown(10000)==4096&&drops==4096&&store.Empty(),"4096timeout roots released iteratively outside ledger lock");
  for(int i=0;i<64;++i){auto w=std::make_shared<Drop>();w->onDrop=[&]{(void)store.Count();++drops;};store.Register(w);}
  check(store.CancelAll()==64&&drops==4160,"world cancellation roots released outside ledger lock");
 }
 std::cout<<"PASS single-allocation receipt/host/production interpreter; inline0/1arguments, spill/fault replay;1000serial receipts1slot allocation;live single-pass SDK typed metadata;4096timeout+64cancel roots outside mutex/no recursive cleanup\n";
 return 0;
}catch(std::exception const&e){std::cerr<<e.what();return 1;}}
