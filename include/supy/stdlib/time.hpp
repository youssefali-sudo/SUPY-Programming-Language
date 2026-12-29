#pragma once
#include <chrono>
#include <cstdint>
namespace supy::stdlib::time {
using Clock=std::chrono::system_clock;
inline std::int64_t unix_millis(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
}