#include "supy/bytecode/bytecode.hpp"
#include "supy/core/error.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

namespace {
template <class F>
bool rejects(F&& action) {
    try {
        action();
    } catch (const supy::Error&) {
        return true;
    }
    return false;
}

std::vector<std::uint8_t> valid_program() {
    return supy::encode({
        {supy::Op::PushBool, {}, 1},
        {supy::Op::Halt, {}}
    });
}
}

int main() {
    const auto arithmetic_code = supy::encode({
        {supy::Op::PushInt, {}, 20},
        {supy::Op::PushInt, {}, 3},
        {supy::Op::SubInt, {}},
        {supy::Op::PushInt, {}, 4},
        {supy::Op::MulInt, {}},
        {supy::Op::PushInt, {}, 2},
        {supy::Op::DivInt, {}},
        {supy::Op::PushInt, {}, 3},
        {supy::Op::ModInt, {}},
        {supy::Op::Halt, {}}
    });
    const auto arithmetic_decoded = supy::decode(arithmetic_code);
    assert(arithmetic_decoded.size() == 10);
    assert(arithmetic_decoded[2].op == supy::Op::SubInt);
    assert(arithmetic_decoded[4].op == supy::Op::MulInt);
    assert(arithmetic_decoded[6].op == supy::Op::DivInt);
    assert(arithmetic_decoded[8].op == supy::Op::ModInt);

    const auto original = valid_program();
    const auto decoded = supy::decode(original);
    assert(decoded.size() == 2);
    assert(decoded[0].op == supy::Op::PushBool);
    assert(decoded[0].number == 1);
    assert(decoded[1].op == supy::Op::Halt);

    auto bad_signature = original;
    bad_signature[0] = 'X';
    assert(rejects([&] { (void)supy::decode(bad_signature); }));

    auto bad_version = original;
    bad_version[4] = 0xff;
    assert(rejects([&] { (void)supy::decode(bad_version); }));

    auto bad_flags = original;
    bad_flags[6] = 1;
    assert(rejects([&] { (void)supy::decode(bad_flags); }));

    auto bad_boolean = original;
    bad_boolean[13] = 2;
    assert(rejects([&] { (void)supy::decode(bad_boolean); }));

    auto unknown_opcode = original;
    unknown_opcode[12] = 0x7f;
    assert(rejects([&] { (void)supy::decode(unknown_opcode); }));

    auto truncated = original;
    truncated.pop_back();
    assert(rejects([&] { (void)supy::decode(truncated); }));

    auto trailing = original;
    trailing.push_back(0);
    assert(rejects([&] { (void)supy::decode(trailing); }));

    assert(rejects([] {
        (void)supy::encode({{supy::Op::PushInt, {}, 1}});
    }));

    assert(rejects([] {
        (void)supy::encode({
            {supy::Op::Halt, {}},
            {supy::Op::Halt, {}}
        });
    }));

    auto invalid_jump = supy::encode({
        {supy::Op::Jump, {}, 1},
        {supy::Op::Halt, {}}
    });
    invalid_jump[13] = 99;
    assert(rejects([&] { (void)supy::decode(invalid_jump); }));

    const auto undefined_call = supy::encode({
        {supy::Op::Call, "missing"},
        {supy::Op::Halt, {}}
    });
    assert(rejects([&] { (void)supy::decode(undefined_call); }));

    const auto duplicate_function = supy::encode({
        {supy::Op::Function, "same"},
        {supy::Op::Function, "same"},
        {supy::Op::Halt, {}}
    });
    assert(rejects([&] { (void)supy::decode(duplicate_function); }));

    const auto parameterized = supy::encode({
        {supy::Op::Jump, {}, 6},
        {supy::Op::Function, "add", 2},
        {supy::Op::Store, "$fn$add$right"},
        {supy::Op::Store, "$fn$add$left"},
        {supy::Op::PushInt, {}, 0},
        {supy::Op::Return, {}},
        {supy::Op::Call, "add", 2},
        {supy::Op::Halt, {}}
    });
    const auto parameterized_decoded = supy::decode(parameterized);
    assert(parameterized_decoded[1].number == 2);
    assert(parameterized_decoded[6].number == 2);

    const auto wrong_call_arity = supy::encode({
        {supy::Op::Function, "add", 2},
        {supy::Op::Store, "$fn$add$right"},
        {supy::Op::Store, "$fn$add$left"},
        {supy::Op::Call, "add", 1},
        {supy::Op::Halt, {}}
    });
    assert(rejects([&] { (void)supy::decode(wrong_call_arity); }));

    const auto missing_parameter_store = supy::encode({
        {supy::Op::Function, "add", 1},
        {supy::Op::PushInt, {}, 1},
        {supy::Op::Halt, {}}
    });
    assert(rejects([&] { (void)supy::decode(missing_parameter_store); }));

    return 0;
}
