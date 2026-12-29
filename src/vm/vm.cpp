#include "supy/vm/vm.hpp"
#include "supy/core/error.hpp"
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace supy {
namespace {
using Value = std::variant<std::string, std::int64_t>;
std::string show(const Value& value) {
    if (const auto* text = std::get_if<std::string>(&value)) return *text;
    return std::to_string(std::get<std::int64_t>(value));
}
}

void execute(const std::vector<Instruction>& code) {
    std::vector<Value> stack;
    std::unordered_map<std::string, Value> variables;
    const auto pop = [&]() -> Value {
        if (stack.empty()) throw Error("VM stack underflow");
        auto value = std::move(stack.back());
        stack.pop_back();
        return value;
    };

    for (const auto& instruction : code) {
        switch (instruction.op) {
            case Op::PushString:
                stack.emplace_back(instruction.text);
                break;
            case Op::PushInt:
                stack.emplace_back(instruction.number);
                break;
            case Op::Load: {
                const auto found = variables.find(instruction.text);
                if (found == variables.end())
                    throw Error("undefined variable: " + instruction.text);
                stack.push_back(found->second);
                break;
            }
            case Op::Store:
                variables[instruction.text] = pop();
                break;
            case Op::Concat: {
                const auto right = show(pop());
                const auto left = show(pop());
                if (right.size() > kMaxStringBytes || left.size() > kMaxStringBytes - right.size())
                    throw Error("concatenated string too large");
                stack.emplace_back(left + right);
                break;
            }
            case Op::StringLength: {
                const auto value = pop();
                const auto* string_value = std::get_if<std::string>(&value);
                if (!string_value) throw Error("STRING_LENGTH expects a string operand");
                if (string_value->size() > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
                    throw Error("string length exceeds integer range");
                stack.emplace_back(static_cast<std::int64_t>(string_value->size()));
                break;
            }
            case Op::AddInt: {
                const auto right_value = pop();
                const auto left_value = pop();
                const auto* right = std::get_if<std::int64_t>(&right_value);
                const auto* left = std::get_if<std::int64_t>(&left_value);
                if (!left || !right) throw Error("ADD_INT expects integer operands");
                if ((*right > 0 && *left > std::numeric_limits<std::int64_t>::max() - *right) ||
                    (*right < 0 && *left < std::numeric_limits<std::int64_t>::min() - *right))
                    throw Error("integer addition overflow");
                stack.emplace_back(*left + *right);
                break;
            }
            case Op::Print:
                std::cout << show(pop()) << '\n';
                break;
            case Op::Halt:
                return;
        }
    }
    throw Error("program ended without HALT");
}
}
