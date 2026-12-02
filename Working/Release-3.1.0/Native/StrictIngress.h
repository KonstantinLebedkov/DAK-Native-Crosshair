#pragma once
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <utility>
#include <limits>
#include <stdexcept>
namespace dak::strict {
enum class Transfer {Complete,Owned,Unknown};
// Ownership-only transport. Factory receives each event exactly once on owner
// and must retain its program until completion/cancellation. Independent
// SKSE sinks remain unaffected. There is deliberately no Papyrus fallback.
template<class Ref,class Owner,class Factory>class Ingress {
 struct Item{std::uint64_t ticket,epoch;Ref reference;bool unknown{};};
 std::mutex mutex;std::deque<std::uint64_t>pending;std::map<std::uint64_t,std::shared_ptr<Item>>records;std::uint64_t next{},epoch{1};
 std::atomic_bool draining{};Owner owner;Factory factory;
public:
 Ingress(Owner o,Factory f):owner(std::move(o)),factory(std::move(f)){}
 void Receive(Ref ref){
  std::lock_guard lock(mutex);
  if(next==(std::numeric_limits<std::uint64_t>::max)())throw std::overflow_error("native ingress ticket exhausted");
  auto id=++next;auto item=std::make_shared<Item>(Item{id,epoch,std::move(ref)});
  records.emplace(id,item);
  try{pending.push_back(id);}catch(...){records.erase(id);throw;}
 }
 void WorldBoundary(){std::map<std::uint64_t,std::shared_ptr<Item>>release;{std::lock_guard lock(mutex);++epoch;release.swap(records);pending.clear();}}
 unsigned Pending(){std::lock_guard lock(mutex);return unsigned(pending.size());}
 unsigned Retained(){std::lock_guard lock(mutex);return unsigned(records.size());}
 void Pump(){
  if(!owner()||draining.exchange(true))return;
  struct Guard{std::atomic_bool&value;~Guard(){value=false;}}guard{draining};
  for(;;){
   std::shared_ptr<Item>item;
   {std::lock_guard lock(mutex);if(pending.empty())return;auto id=pending.front();pending.pop_front();item=records.at(id);}
   Transfer result=Transfer::Unknown;
   try{result=factory(item->reference,item->ticket,item->epoch);}catch(...){}
   {std::lock_guard lock(mutex);auto i=records.find(item->ticket);if(i==records.end())continue;
    if(result==Transfer::Unknown)item->unknown=true;else records.erase(i);
   }
  }
 }
};
}
