#include "supy/bytecode/bytecode.hpp"
#include "supy/core/error.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {
std::uint32_t next(std::uint32_t& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

bool same(const std::vector<supy::Instruction>& a,
          const std::vector<supy::Instruction>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].op != b[i].op || a[i].text != b[i].text ||
            a[i].number != b[i].number) return false;
    }
    return true;
}
}

int main() {
    std::uint32_t state = 0x51A7C0DEU;

    // Deterministic encode/decode round trips across varied operand shapes.
    for (int sample = 0; sample < 1500; ++sample) {
        std::vector<supy::Instruction> source;
        const auto count = 1U + (next(state) % 32U);
        source.reserve(count + 1U);
        for (std::uint32_t i = 0; i < count; ++i) {
            switch (next(state) % 3U) {
                case 0:
                    source.push_back({supy::Op::PushInt, {},
                        static_cast<std::int64_t>(next(state)) - 100000});
                    break;
                case 1: {
                    const auto length = next(state) % 48U;
                    std::string value;
                    value.reserve(length);
                    for (std::uint32_t j = 0; j < length; ++j)
                        value.push_back(static_cast<char>('a' + (next(state) % 26U)));
                    source.push_back({supy::Op::PushString, std::move(value)});
                    break;
                }
                default:
                    source.push_back({supy::Op::PushBool, {}, next(state) & 1U});
                    break;
            }
        }
        source.push_back({supy::Op::Halt, {}});
        const auto bytes = supy::encode(source);
        const auto decoded = supy::decode(bytes);
        assert(same(source, decoded));
    }

    // Flip every individual bit in a compact valid binary and ensure the
    // decoder either rejects it cleanly or returns a structurally valid code.
    const auto seed = supy::encode({
        {supy::Op::PushString, "SUPY"},
        {supy::Op::PushInt, {}, 2026},
        {supy::Op::PushBool, {}, 1},
        {supy::Op::Halt, {}}
    });
    for (std::size_t i = 0; i < seed.size(); ++i) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            auto mutated = seed;
            mutated[i] ^= static_cast<std::uint8_t>(1U << bit);
            try {
                const auto decoded = supy::decode(mutated);
                assert(!decoded.empty());
                assert(decoded.back().op == supy::Op::Halt);
            } catch (const supy::Error&) {
                // Rejection is an expected outcome for malformed mutations.
            }
        }
    }

    // Every strict prefix is truncated and must be rejected.
    for (std::size_t length = 0; length < seed.size(); ++length) {
        std::vector<std::uint8_t> truncated(seed.begin(), seed.begin() + length);
        bool rejected = false;
        try {
            (void)supy::decode(truncated);
        } catch (const supy::Error&) {
            rejected = true;
        }
        assert(rejected);
    }
    return 0;
}
