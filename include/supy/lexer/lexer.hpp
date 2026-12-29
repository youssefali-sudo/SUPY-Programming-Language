#pragma once
#include "supy/core/diagnostic.hpp"
#include "supy/lexer/token.hpp"
#include "supy/source/source_text.hpp"
#include <vector>

namespace supy {
class Lexer {
public:
    Lexer(const SourceText& source, DiagnosticBag& diagnostics) noexcept;
    [[nodiscard]] std::vector<Token> scan();
private:
    const SourceText& source_;
    DiagnosticBag& diagnostics_;
};
}
