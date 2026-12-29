#include "supy/compiler/bytecode_generator.hpp"
#include "supy/core/error.hpp"
#include <string>
#include <vector>

namespace supy {
namespace {
void compile_expression(const Expression& expression, std::vector<Instruction>& code) {
    switch (expression.kind) {
        case Expression::Kind::String:
            code.push_back({Op::PushString, expression.string_value});
            return;
        case Expression::Kind::Integer:
            code.push_back({Op::PushInt, {}, expression.integer_value});
            return;
        case Expression::Kind::Name:
            code.push_back({Op::Load, expression.string_value});
            return;
        case Expression::Kind::Length:
            if (!expression.left) throw Error("incomplete len expression");
            compile_expression(*expression.left, code);
            code.push_back({Op::StringLength, {}});
            return;
        case Expression::Kind::Add:
            if (!expression.left || !expression.right)
                throw Error("incomplete addition expression");
            compile_expression(*expression.left, code);
            compile_expression(*expression.right, code);
            code.push_back({expression.inferred_type == ValueType::Integer ? Op::AddInt : Op::Concat, {}});
            return;
    }
    throw Error("unsupported expression kind");
}
}

std::vector<Instruction> compile_program(const Program& program) {
    std::vector<Instruction> code;
    for (const auto& statement : program.statements) {
        if (!statement.expression) throw Error("statement has no expression");
        compile_expression(*statement.expression, code);
        code.push_back({statement.kind == Statement::Kind::Let ? Op::Store : Op::Print,
                        statement.kind == Statement::Kind::Let ? statement.name : std::string{}});
        if (code.size() >= kMaxInstructions) throw Error("too many instructions");
    }
    code.push_back({Op::Halt, {}});
    return code;
}
}
