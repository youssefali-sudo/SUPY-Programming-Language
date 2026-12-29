#include "supy/semantic/analyzer.hpp"
#include <string>
#include <unordered_map>

namespace supy {
SemanticAnalyzer::SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept
    : diagnostics_(diagnostics) {}

void SemanticAnalyzer::analyze(const Program& program) {
    std::unordered_map<std::string, ValueType> variables;
    const auto infer = [&](const auto& self, const Expression& expression) -> ValueType {
        switch (expression.kind) {
            case Expression::Kind::String:
                expression.inferred_type = ValueType::String;
                return expression.inferred_type;
            case Expression::Kind::Integer:
                expression.inferred_type = ValueType::Integer;
                return expression.inferred_type;
            case Expression::Kind::Name: {
                const auto found = variables.find(expression.string_value);
                if (found == variables.end()) {
                    diagnostics_.error("E3001",
                        "use of undeclared variable '" + expression.string_value + "'",
                        expression.span);
                    expression.inferred_type = ValueType::Unknown;
                } else {
                    expression.inferred_type = found->second;
                }
                return expression.inferred_type;
            }
            case Expression::Kind::Length: {
                if (!expression.left) {
                    expression.inferred_type = ValueType::Unknown;
                    return expression.inferred_type;
                }
                const auto argument_type = self(self, *expression.left);
                if (argument_type != ValueType::String && argument_type != ValueType::Unknown) {
                    diagnostics_.error("E3004", "len() expects a string argument", expression.span);
                    expression.inferred_type = ValueType::Unknown;
                } else {
                    expression.inferred_type = argument_type == ValueType::Unknown
                        ? ValueType::Unknown : ValueType::Integer;
                }
                return expression.inferred_type;
            }
            case Expression::Kind::Add: {
                if (!expression.left || !expression.right) {
                    expression.inferred_type = ValueType::Unknown;
                    return expression.inferred_type;
                }
                const auto left = self(self, *expression.left);
                const auto right = self(self, *expression.right);
                if (left == ValueType::Unknown || right == ValueType::Unknown) {
                    expression.inferred_type = ValueType::Unknown;
                } else if (left != right) {
                    diagnostics_.error("E3003",
                        "operator '+' requires two values of the same type",
                        expression.span);
                    expression.inferred_type = ValueType::Unknown;
                } else {
                    expression.inferred_type = left;
                }
                return expression.inferred_type;
            }
        }
        expression.inferred_type = ValueType::Unknown;
        return expression.inferred_type;
    };

    for (const auto& statement : program.statements) {
        const auto value_type = statement.expression
            ? infer(infer, *statement.expression) : ValueType::Unknown;
        if (statement.kind == Statement::Kind::Let) {
            if (variables.contains(statement.name)) {
                diagnostics_.error("E3002",
                    "variable '" + statement.name + "' is already declared",
                    statement.span);
            } else {
                variables.emplace(statement.name, value_type);
            }
        }
    }
}
}
