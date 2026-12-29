#include "supy/core/diagnostic.hpp"
#include "supy/lexer/token.hpp"
#include "supy/source/source_text.hpp"
#include <cassert>
#include <stdexcept>\n#include <string>
int main() {
    supy::SourceText source(7, "sample.supy", "let x = 1\nsay(x)\n");
    assert(source.id() == 7);
    assert(source.line_count() == 3);
    assert(source.slice({7, 0, 3}) == "let");
    const auto loc = source.locate(10);
    assert(loc.line == 2 && loc.column == 1);
    bool rejected = false;
    try { (void)source.slice({8, 0, 1}); } catch (const std::out_of_range&) { rejected = true; }
    assert(rejected);
    supy::DiagnosticBag diagnostics;
    diagnostics.warning("W0001", "example");
    assert(!diagnostics.has_errors());
    diagnostics.error("E0001", "failure", {7, 0, 3});
    assert(diagnostics.has_errors() && diagnostics.size() == 2);
    assert(supy::token_kind_name(supy::TokenKind::Identifier) == "identifier");
    return 0;
}
