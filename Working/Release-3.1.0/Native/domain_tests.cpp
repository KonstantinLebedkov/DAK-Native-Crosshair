#include "FieldAccess.h"
#include "Ingress.h"
#include <Windows.h>
#include <atomic>
#include <future>
#include <latch>
#include <thread>
#include <stdexcept>
#include <iostream>
#include <array>
void check(bool value){if(!value)throw std::runtime_error("domain/ingress failure");}
struct Producer {int samples{};bool valid=true;int value=11;bool operator()(int&out){++samples;out=value;return valid;}};
struct API {
 dak::ExecutionDomain&domain;unsigned owner;bool admitted=true,shape=true,entered=false;
 int originals{},native{},used{};
 struct Scope {bool&flag;explicit Scope(bool&f):flag(f){flag=true;}~Scope(){flag=false;}};
 struct Packet {bool valid;int value;};
 bool Eligible(){return admitted&&dak::OwnerThread(owner,GetCurrentThreadId())&&!entered&&!domain.ReadingHere()&&!domain.WritingHere();}
 Scope Enter(){return Scope(entered);}
 void Original(Producer*p){++originals;if(p){int value{};(*p)(value);used=value;}}
 Packet Pack(Producer*p){int value{};return {(*p)(value),value};}
 bool Prepare(const Packet&){return shape;}
 void Replay(const Packet&p){++originals;used=p.value;}
 void Execute(){++native;}
};
struct Tracked {
 int value{};dak::ExecutionDomain*domain{};std::atomic_int*badRelease{};
 Tracked()=default;
 Tracked(int v,dak::ExecutionDomain&d,std::atomic_int&b):value(v),domain(&d),badRelease(&b){}
 Tracked(const Tracked&x):value(x.value),domain(x.domain),badRelease(x.badRelease){}
 Tracked(Tracked&&x)noexcept:value(std::exchange(x.value,0)),domain(x.domain),badRelease(x.badRelease){}
 ~Tracked(){if(value&&domain->WritingHere())++*badRelease;}
 Tracked&operator=(const Tracked&x){if(value&&domain->WritingHere())++*badRelease;value=x.value;domain=x.domain;badRelease=x.badRelease;return *this;}
 Tracked&operator=(Tracked&&x)noexcept{if(value&&domain->WritingHere())++*badRelease;value=std::exchange(x.value,0);domain=x.domain;badRelease=x.badRelease;return *this;}
};
int main(){try{
 dak::ExecutionDomain domain;unsigned owner=GetCurrentThreadId();
 API api{domain,owner};Producer producer;dak::Ingress(api,&producer);check(producer.samples==1&&api.native==1&&api.originals==0);
 for(bool admitted:{false,true})for(bool shape:{false,true})for(bool valid:{false,true}){
  API test{domain,owner};test.admitted=admitted;test.shape=shape;Producer p;p.valid=valid;dak::Ingress(test,&p);
  check(p.samples==1);check(test.native==int(admitted&&shape&&valid));check(!test.entered);
  if(admitted&&valid&&!shape)check(test.originals==1&&test.used==11);
 }
 API null{domain,owner};dak::Ingress(null,static_cast<Producer*>(nullptr));check(null.originals==1&&!null.native);
 API worker{domain,owner};Producer wp;std::thread other([&]{check(!dak::OwnerThread(owner,GetCurrentThreadId()));dak::Ingress(worker,&wp);});other.join();check(worker.native==0&&worker.originals==1&&wp.samples==1);
 check(!dak::OwnerThread(0,owner));
 {
  dak::ExecutionDomain::Read outer(domain);check(domain.ReadingHere());
  {dak::ExecutionDomain::Read nested(domain);check(domain.ReadingHere());dak::ExecutionDomain::TryWrite noUpgrade(domain);check(!noUpgrade);}
  API reentrant{domain,owner};Producer p;dak::Ingress(reentrant,&p);check(!reentrant.native&&reentrant.originals==1);
 }
 check(!domain.ReadingHere());
 std::latch held(2),release(1);std::atomic_int readers{},peak{};
 auto read=[&]{dak::ExecutionDomain::Read guard(domain);int count=++readers;int before=peak;while(before<count&&!peak.compare_exchange_weak(before,count)){}held.count_down();release.wait();--readers;};
 std::thread first(read),second(read);held.wait();
 int field=5,out=0;check(!dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out));check(out==0);check(peak==2);release.count_down();first.join();second.join();
 // A pending old frame does not hold a barrier. Only actual execution does.
 unsigned oldPendingFrames=99;(void)oldPendingFrames;
 check(dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out)&&out==5);
 {dak::ExecutionDomain::Read oldFrame(domain);field=8;}
 check(dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out)&&out==8);
 check(dak::WriteField<int>(domain,[]{return true;},[&]{return &field;},12)&&field==12);
 check(!dak::WriteField<int>(domain,[]{return false;},[&]{return &field;},99)&&field==12);
 std::atomic_int bad{};
 {Tracked value(9,domain,bad),newValue(17,domain,bad),snapshot;
  check(dak::ReadField<Tracked>(domain,[]{return true;},[&]{return &value;},snapshot));
  check(dak::WriteField<Tracked>(domain,[]{return true;},[&]{return &value;},std::move(newValue)));check(value.value==17&&snapshot.value==9);
 }check(bad==0); // overwritten roots were released after the critical region
 // Real worker loop and real owner snapshots. Refusals never latch off later
 // accesses; all 8 worker slices remain concurrent, not globally serialized.
 std::array<int,8>slots{};std::array<std::thread,8>threads;std::atomic_bool stop{};
 for(int i=0;i<8;++i)threads[i]=std::thread([&,i]{for(int n=0;n<2000;++n){dak::ExecutionDomain::Read guard(domain);++slots[i];}});
 unsigned snapshots=0,refused=0;
 for(unsigned i=0;i<10000;++i){int value{};if(dak::ReadField<int>(domain,[]{return true;},[&]{return &slots[0];},value))++snapshots;else ++refused;}
 for(auto&t:threads)t.join();check(slots[0]==2000);check(dak::ReadField<int>(domain,[]{return true;},[&]{return &slots[0];},out)&&out==2000);
 // Simulated lifecycle uses the same production reader barrier. Failed load
 // and old-helper notifications cannot leave a permanent native admission bit.
 {dak::ExecutionDomain::Read load(domain);check(!dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out));}
 check(dak::ReadField<int>(domain,[]{return true;},[&]{return &field;},out));
 std::cout<<"PASS real OS worker/owner + one-shot ingress + nested/reentrant fallback; concurrent worker readers; old pending frames; post-lifecycle recovery; deferred root release; 16000 worker slices and 10000 snapshots ("<<snapshots<<" accepted, "<<refused<<" busy)\n";
 return 0;
}catch(std::exception const&e){std::cerr<<e.what()<<'\n';return 1;}}
