#pragma once
#include <cstdint>
#include <string_view>
namespace supy::stdlib::hash {
inline std::uint64_t fnv1a64(std::string_view s) noexcept {std::uint64_t h=14695981039346656037ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h;}
}