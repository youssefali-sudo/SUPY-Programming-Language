#include "supy/bytecode/bytecode.hpp"
#include "supy/core/error.hpp"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace supy {
namespace {
void write_u16(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8));
}
void write_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
}
void write_u64(std::vector<std::uint8_t>& out, std::uint64_t value) {
    for (int i = 0; i < 8; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
}
void write_string(std::vector<std::uint8_t>& out, const std::string& value) {
    if (value.size() > kMaxStringBytes) throw Error("operand too large");
    write_u32(out, static_cast<std::uint32_t>(value.size()));
    out.insert(out.end(), value.begin(), value.end());
}

class Reader {
public:
    explicit Reader(const std::vector<std::uint8_t>& bytes) : bytes_(bytes) {}
    std::uint8_t byte() {
        if (position_ >= bytes_.size()) throw Error("truncated bytecode");
        return bytes_[position_++];
    }
    std::uint16_t word() {
        const auto low = byte();
        const auto high = byte();
        return static_cast<std::uint16_t>(low | (static_cast<unsigned>(high) << 8));
    }
    std::uint32_t dword() {
        std::uint32_t value = 0;
        for (int i = 0; i < 4; ++i)
            value |= static_cast<std::uint32_t>(byte()) << (i * 8);
        return value;
    }
    std::uint64_t qword() {
        std::uint64_t value = 0;
        for (int i = 0; i < 8; ++i)
            value |= static_cast<std::uint64_t>(byte()) << (i * 8);
        return value;
    }
    std::string text() {
        const auto size = dword();
        if (size > kMaxStringBytes || size > bytes_.size() - position_)
            throw Error("invalid bytecode string length");
        std::string value(reinterpret_cast<const char*>(bytes_.data() + position_), size);
        position_ += size;
        return value;
    }
    [[nodiscard]] bool done() const noexcept { return position_ == bytes_.size(); }
private:
    const std::vector<std::uint8_t>& bytes_;
    std::size_t position_{0};
};
}

std::vector<std::uint8_t> encode(const std::vector<Instruction>& code) {
    if (code.empty() || code.size() > kMaxInstructions)
        throw Error("invalid instruction count");
    if (code.back().op != Op::Halt)
        throw Error("bytecode must end with HALT");
    for (std::size_t index = 0; index + 1 < code.size(); ++index) {
        if (code[index].op == Op::Halt)
            throw Error("HALT is only valid as the final instruction");
    }
    std::vector<std::uint8_t> bytes{'S', 'U', 'P', 'Y'};
    write_u16(bytes, kVersion);
    write_u16(bytes, 0);
    write_u32(bytes, static_cast<std::uint32_t>(code.size()));
    for (const auto& instruction : code) {
        bytes.push_back(static_cast<std::uint8_t>(instruction.op));
        switch (instruction.op) {
            case Op::PushString:
            case Op::Load:
            case Op::Store:
                write_string(bytes, instruction.text);
                break;
            case Op::PushInt:
                write_u64(bytes, static_cast<std::uint64_t>(instruction.number));
                break;
            case Op::Concat:
            case Op::Print:
            case Op::AddInt:
            case Op::StringLength:
            case Op::Halt:
                break;
        }
        if (bytes.size() > kMaxFileBytes) throw Error("binary too large");
    }
    return bytes;
}

std::vector<Instruction> decode(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < 12 || bytes.size() > kMaxFileBytes)
        throw Error("invalid bytecode size");
    Reader reader(bytes);
    if (reader.byte() != 'S' || reader.byte() != 'U' ||
        reader.byte() != 'P' || reader.byte() != 'Y')
        throw Error("invalid SUPY binary signature");
    if (reader.word() != kVersion) throw Error("unsupported bytecode version");
    if (reader.word() != 0) throw Error("unsupported bytecode flags");
    const auto count = reader.dword();
    if (count == 0 || count > kMaxInstructions)
        throw Error("invalid instruction count");

    std::vector<Instruction> code;
    code.reserve(count);
    for (std::uint32_t index = 0; index < count; ++index) {
        const auto raw = reader.byte();
        Instruction instruction{static_cast<Op>(raw), {}};
        switch (instruction.op) {
            case Op::PushString:
            case Op::Load:
            case Op::Store:
                instruction.text = reader.text();
                break;
            case Op::PushInt:
                instruction.number = std::bit_cast<std::int64_t>(reader.qword());
                break;
            case Op::Concat:
            case Op::Print:
            case Op::AddInt:
            case Op::StringLength:
            case Op::Halt:
                break;
            default:
                throw Error("unknown opcode");
        }
        code.push_back(std::move(instruction));
    }
    if (!reader.done()) throw Error("trailing bytecode data");
    if (code.back().op != Op::Halt) throw Error("missing HALT");
    for (std::size_t index = 0; index + 1 < code.size(); ++index) {
        if (code[index].op == Op::Halt)
            throw Error("HALT is only valid as the final instruction");
    }
    return code;
}
}
