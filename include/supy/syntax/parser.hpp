#pragma once
#include "supy/core/diagnostic.hpp"
#include "supy/lexer/token.hpp"
#include "supy/source/source_text.hpp"
#include "supy/syntax/ast.hpp"
#include <vector>

namespace supy {
class Parser {
public:
    Parser(const SourceText& source, const std::vector<Token>& tokens,
           DiagnosticBag& diagnostics) noexcept;
    [[nodiscard]] Program parse();
private:
    const SourceText& source_;
    const std::vector<Token>& tokens_;
    DiagnosticBag& diagnostics_;
    std::size_t position_{0};
};
}
