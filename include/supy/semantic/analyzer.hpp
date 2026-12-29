#pragma once
#include "supy/core/diagnostic.hpp"
#include "supy/syntax/ast.hpp"

namespace supy {
class SemanticAnalyzer {
public:
    explicit SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept;
    void analyze(const Program& program);
private:
    DiagnosticBag& diagnostics_;
};
}
