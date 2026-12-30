#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace supy {
inline constexpr std::uint16_t kVersion = 2;
inline constexpr std::uint32_t kMaxFileBytes = 64U * 1024U * 1024U;
inline constexpr std::uint32_t kMaxStringBytes = 16U * 1024U * 1024U;
inline constexpr std::uint32_t kMaxInstructions = 1U * 1024U * 1024U;
enum class Op : std::uint8_t {
    PushString=1, PushInt=2, Load=3, Store=4, Concat=5, Print=6, AddInt=7, StringLength=8,
    PushBool=9, Equal=10, LessInt=11, GreaterInt=12, JumpIfFalse=13, Jump=14, Function=15, Call=16, Return=17, AddDynamic=18, NotEqual=19, LessEqualInt=20, GreaterEqualInt=21, Not=22, NegateInt=23, SubInt=24, MulInt=25, DivInt=26, ModInt=27, Halt=255
};
struct Instruction { Op op; std::string text; std::int64_t number{0}; };
[[nodiscard]] std::vector<std::uint8_t> encode(const std::vector<Instruction>& code);
[[nodiscard]] std::vector<Instruction> decode(const std::vector<std::uint8_t>& bytes);
}