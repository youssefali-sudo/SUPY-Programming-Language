#pragma once
#include <array>
#include <cstdint>
namespace supy::stdlib::endian {
inline std::array<std::uint8_t,2> to_big_u16(std::uint16_t v) noexcept { return {static_cast<std::uint8_t>(v>>8),static_cast<std::uint8_t>(v)}; }
inline std::array<std::uint8_t,4> to_big_u32(std::uint32_t v) noexcept { return {static_cast<std::uint8_t>(v>>24),static_cast<std::uint8_t>(v>>16),static_cast<std::uint8_t>(v>>8),static_cast<std::uint8_t>(v)}; }
inline std::uint16_t from_big_u16(const std::array<std::uint8_t,2>& b) noexcept { return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[0])<<8)|b[1]); }
inline std::uint32_t from_big_u32(const std::array<std::uint8_t,4>& b) noexcept { return (static_cast<std::uint32_t>(b[0])<<24)|(static_cast<std::uint32_t>(b[1])<<16)|(static_cast<std::uint32_t>(b[2])<<8)|b[3]; }
}
