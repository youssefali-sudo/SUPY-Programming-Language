#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
namespace supy::stdlib::uuid {
// Uses the caller-provided generator; choose a cryptographically secure source when required.
inline std::string v4(std::mt19937_64& rng){std::array<std::uint8_t,16>b{};for(auto& x:b)x=static_cast<std::uint8_t>(rng());b[6]=static_cast<std::uint8_t>((b[6]&0x0f)|0x40);b[8]=static_cast<std::uint8_t>((b[8]&0x3f)|0x80);static constexpr char h[]="0123456789abcdef";std::string o;for(std::size_t i=0;i<b.size();++i){if(i==4||i==6||i==8||i==10)o+='-';o+=h[b[i]>>4];o+=h[b[i]&15];}return o;}
}