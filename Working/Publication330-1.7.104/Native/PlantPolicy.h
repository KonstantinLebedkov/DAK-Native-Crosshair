#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace dak::plant {
using ID=std::uint32_t;
enum class Result {Wait,Cancel,Select,Unknown};
struct Choice {Result result;ID seed{};};
inline bool PlantingMenu(ID filter,ID plantFilter){return plantFilter&&filter==plantFilter;}
inline constexpr unsigned delays[]{100,500,1000};
struct Snapshot {std::vector<ID>types;bool readable{true};};
inline Choice Decide(const Snapshot&snapshot,const std::vector<ID>&allowed,bool added,ID oldSeed,unsigned check){
 if(!added)return {Result::Cancel};
 if(snapshot.readable&&snapshot.types.size()==1&&std::binary_search(allowed.begin(),allowed.end(),snapshot.types.front())){
  auto seed=snapshot.types.front();return {seed==oldSeed?Result::Cancel:Result::Select,seed};
 }
 return {check==2?Result::Unknown:Result::Wait};
}
inline void Distinct(std::vector<ID>&types){std::sort(types.begin(),types.end());types.erase(std::unique(types.begin(),types.end()),types.end());}
struct Saved {ID container{},filter{},oldSeed{};std::uint32_t elapsed{},checked{},added{},closed{},revision{},decisionSeed{},decision{},decisionCheck{},reserved{};};
static_assert(sizeof(Saved)==48);
}
