#include "supy/semantic/analyzer.hpp"
#include <string>
#include <unordered_set>

namespace supy {
SemanticAnalyzer::SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept
    : diagnostics_(diagnostics) {}

void SemanticAnalyzer::analyze(const Program& program) {
    std::unordered_set<std::string> declared;
    const auto check_expression = [&](const auto& self, const Expression& expression) -> void {
        switch (expression.kind) {
            case Expression::Kind::Name:
                if (!declared.contains(expression.string_value)) {
                    diagnostics_.error("E3001",
                        "use of undeclared variable '" + expression.string_value + "'",
                        expression.span);
                }
                break;
            case Expression::Kind::Add:
                if (expression.left) self(self, *expression.left);
                if (expression.right) self(self, *expression.right);
                break;
            case Expression::Kind::String:
            case Expression::Kind::Integer:
                break;
        }
    };

    for (const auto& statement : program.statements) {
        if (statement.expression) check_expression(check_expression, *statement.expression);
        if (statement.kind == Statement::Kind::Let) {
            if (!declared.insert(statement.name).second) {
                diagnostics_.error("E3002",
                    "variable '" + statement.name + "' is already declared",
                    statement.span);
            }
        }
    }
}
}
