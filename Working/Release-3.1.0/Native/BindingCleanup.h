#pragma once
#include <cstdint>
#include <vector>
#include <unordered_set>
namespace dak::strict {
struct CleanupSnapshot {std::uint64_t epoch{},revision{};std::vector<std::uintptr_t>retained,forms;};
struct CleanupResult {std::uint64_t epoch{},revision{};std::vector<std::uintptr_t>remove;};
inline CleanupResult Prune(const CleanupSnapshot&s){
 CleanupResult out{s.epoch,s.revision,{}};std::unordered_set<std::uintptr_t>keep(s.retained.begin(),s.retained.end());
 for(auto key:s.forms)if(!keep.contains(key))out.remove.push_back(key);return out;
}
inline bool CurrentCleanup(const CleanupResult&r,std::uint64_t epoch,std::uint64_t revision){return r.epoch==epoch&&r.revision==revision;}
}
