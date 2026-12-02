#pragma once
#include <cstdint>
#include <mutex>
namespace dak::receipt {
// Monotonic sampled active time. UI boundary notifications break an unsampled
// interval (MenuModeChange, including dynamic pause); they never interpret
// event.mode or a menu being open as pause. Only GameIsPaused supplies
// pause truth. This avoids charging a pause when the VM pump itself had a gap.
class ActiveClock {
 std::mutex mutex;std::uint64_t wall{},active{};bool known{},paused{};
public:
 std::uint64_t Sample(std::uint64_t now,bool isPaused,bool boundary=false){
  std::lock_guard lock(mutex);
  if(known&&!boundary&&!paused&&!isPaused&&now>=wall)active+=now-wall;
  known=true;wall=now;paused=isPaused;return active;
 }
 std::uint64_t Value(){std::lock_guard lock(mutex);return active;}
 void Invalidate(std::uint64_t now){std::lock_guard lock(mutex);known=false;wall=now;}
};
}
