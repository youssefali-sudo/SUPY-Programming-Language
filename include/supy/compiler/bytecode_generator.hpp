#pragma once
#include "supy/bytecode/bytecode.hpp"
#include "supy/syntax/ast.hpp"
#include <vector>

namespace supy {
[[nodiscard]] std::vector<Instruction> compile_program(const Program& program);
}
