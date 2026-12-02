#pragma once
#include <chrono>
namespace dak {
class TimeSlice {
 std::chrono::steady_clock::time_point deadline;
public:
 explicit TimeSlice(std::chrono::microseconds duration=std::chrono::microseconds(500)):
  deadline(std::chrono::steady_clock::now()+duration){}
 bool More()const{return std::chrono::steady_clock::now()<deadline;}
};
}
