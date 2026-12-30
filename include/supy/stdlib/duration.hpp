#pragma once
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
namespace supy::stdlib::duration {
using Milliseconds=std::chrono::milliseconds;
inline std::optional<Milliseconds> seconds(std::int64_t value) noexcept {
    if(value>std::numeric_limits<std::int64_t>::max()/1000 || value<std::numeric_limits<std::int64_t>::min()/1000) return std::nullopt;
    return Milliseconds(value*1000);
}
inline std::optional<Milliseconds> minutes(std::int64_t value) noexcept {
    if(value>std::numeric_limits<std::int64_t>::max()/60000 || value<std::numeric_limits<std::int64_t>::min()/60000) return std::nullopt;
    return Milliseconds(value*60000);
}
inline std::optional<std::int64_t> to_seconds(Milliseconds value) noexcept { return value.count()/1000; }
}
