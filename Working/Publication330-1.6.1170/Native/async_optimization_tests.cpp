#include "NativeScheduler.h"
#include "BindingCleanup.h"
#include "ReceiptLedger.h"
#include <future>
#include <iostream>
#include <atomic>
#include <stdexcept>
void check(bool ok,const char*reason){if(!ok)throw std::runtime_error(reason);}
void independent(bool destructor){
 std::promise<void>entered,release,posted;auto active=entered.get_future();auto allow=release.get_future().share();auto dispatch=posted.get_future();
 dak::strict::Scheduler scheduler([&](auto){posted.set_value();},[]{return false;},[]{return false;});
 if(destructor){
  auto root=std::shared_ptr<int>(new int,[&](int*p){entered.set_value();allow.wait();delete p;});
  scheduler.Pure([root=std::move(root)]{});
 }else scheduler.Pure([&]{entered.set_value();allow.wait();});
 if(active.wait_for(std::chrono::seconds(3))!=std::future_status::ready){release.set_value();throw std::runtime_error("barrier not entered");}
 auto request=std::async(std::launch::async,[&]{scheduler.Cross();});
 auto submission=std::async(std::launch::async,[&]{scheduler.Pure([]{});});
 bool requestOK=request.wait_for(std::chrono::seconds(2))==std::future_status::ready;
 bool submitOK=submission.wait_for(std::chrono::seconds(2))==std::future_status::ready;
 bool postOK=dispatch.wait_for(std::chrono::seconds(2))==std::future_status::ready;
 release.set_value();request.get();submission.get();
 check(requestOK&&submitOK&&postOK,destructor?"cleanup blocks Request/Pure/dispatch":"pure computation blocks dispatch");
}
struct Work:dak::receipt::Base{};
int main()try{
 independent(false);independent(true);
 dak::strict::CleanupSnapshot snapshot{7,11,{10,20,20},{10,20,30,40}};
 auto result=dak::strict::Prune(snapshot);
 check(result.remove==std::vector<std::uintptr_t>({30,40}),"only unretained identities removed");
 check(dak::strict::CurrentCleanup(result,7,11),"current revision accepted");
 check(!dak::strict::CurrentCleanup(result,8,11)&&!dak::strict::CurrentCleanup(result,7,12),"late epoch/revision rejected");
 dak::receipt::Ledger<Work>ledger;
 for(unsigned i=0;i<1024;++i){auto w=ledger.Register(std::make_shared<Work>());w->Unknown(0);w->state=dak::receipt::State::ExecutionUnknown;}
 unsigned passes=0,total=0;while(!ledger.Empty()&&passes++<1024){auto n=ledger.ExpireUnknown(10000,64);check(n<=64,"expiry batch limit");total+=n;}
 check(total==1024&&ledger.Empty(),"bounded expiry eventually covers entire ledger");
 for(unsigned i=0;i<256;++i){auto w=ledger.Register(std::make_shared<Work>());w->epoch=7;w->channel=1;}
 auto last=ledger.Register(std::make_shared<Work>());last->epoch=7;last->channel=1;last->state=dak::receipt::State::Refused;
 bool found=false;for(unsigned i=0;i<32;++i)if(ledger.Retryable(7,false,1000,16)==last){found=true;break;}
 check(found,"bounded retry scan fairly reaches tail past ineligible entries");
 std::cout<<"PASS actual Scheduler dispatch and submissions during blocked metadata job AND capture destructor; stale cleanup rejection; bounded fair receipt maintenance\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
