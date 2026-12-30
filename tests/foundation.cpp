#include "supy/core/diagnostic.hpp"
#include "supy/lexer/lexer.hpp"
#include "supy/lexer/token.hpp"
#include "supy/source/source_text.hpp"
#include "supy/syntax/parser.hpp"
#include "supy/semantic/analyzer.hpp"
#include <cassert>
#include <stdexcept>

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

    supy::SourceText lex_source(8, "lexer.supy",
        "let value = 12; # comment\nsay(\"a\n\\\"b\")\n");
    supy::DiagnosticBag lex_diagnostics;
    const auto tokens = supy::Lexer(lex_source, lex_diagnostics).scan();
    assert(!lex_diagnostics.has_errors());
    assert(tokens.size() == 12);
    assert(tokens.front().kind == supy::TokenKind::Identifier);
    assert(tokens[3].kind == supy::TokenKind::Integer);
    assert(tokens.back().kind == supy::TokenKind::EndOfFile);

    supy::SourceText arithmetic_lex_source(14, "arithmetic-lexer.supy", "let x = 12 - 3 * 2\n");
    supy::DiagnosticBag arithmetic_lex_diagnostics;
    const auto arithmetic_tokens = supy::Lexer(arithmetic_lex_source, arithmetic_lex_diagnostics).scan();
    assert(!arithmetic_lex_diagnostics.has_errors());
    assert(arithmetic_tokens[3].kind == supy::TokenKind::Integer);
    assert(arithmetic_tokens[4].kind == supy::TokenKind::Minus);
    assert(arithmetic_tokens[5].kind == supy::TokenKind::Integer);
    assert(arithmetic_tokens[6].kind == supy::TokenKind::Star);

    supy::SourceText bad_source(9, "bad.supy", "say(\"oops\n@)");
    supy::DiagnosticBag bad_diagnostics;
    const auto bad_tokens = supy::Lexer(bad_source, bad_diagnostics).scan();
    assert(bad_diagnostics.has_errors());
    assert(!bad_tokens.empty());

    supy::SourceText parse_source(10, "parse.supy", "let a = \"7\"\nsay(a + \"ok\")\n");
    supy::DiagnosticBag parse_diagnostics;
    const auto parse_tokens = supy::Lexer(parse_source, parse_diagnostics).scan();
    const auto program = supy::Parser(parse_source, parse_tokens, parse_diagnostics).parse();
    assert(!parse_diagnostics.has_errors());
    assert(program.statements.size() == 2);
    assert(program.statements[0].kind == supy::Statement::Kind::Let);
    assert(program.statements[1].expression->kind == supy::Expression::Kind::Add);
    supy::SemanticAnalyzer(parse_diagnostics).analyze(program);
    assert(!parse_diagnostics.has_errors());

    assert(program.statements[0].expression->inferred_type == supy::ValueType::String);
    assert(!parse_diagnostics.has_errors());

    supy::SourceText typed_source(12, "typed.supy", "let total = 20 + 22\nsay(total)\n");
    supy::DiagnosticBag typed_diagnostics;
    const auto typed_tokens = supy::Lexer(typed_source, typed_diagnostics).scan();
    const auto typed_program = supy::Parser(typed_source, typed_tokens, typed_diagnostics).parse();
    supy::SemanticAnalyzer(typed_diagnostics).analyze(typed_program);
    assert(!typed_diagnostics.has_errors());
    assert(typed_program.statements[0].expression->inferred_type == supy::ValueType::Integer);
    assert(typed_program.statements[0].expression->left->inferred_type == supy::ValueType::Integer);

    supy::SourceText mixed_source(13, "mixed.supy", "say(1 + \"text\")\n");
    supy::DiagnosticBag mixed_diagnostics;
    const auto mixed_tokens = supy::Lexer(mixed_source, mixed_diagnostics).scan();
    const auto mixed_program = supy::Parser(mixed_source, mixed_tokens, mixed_diagnostics).parse();
    supy::SemanticAnalyzer(mixed_diagnostics).analyze(mixed_program);
    assert(mixed_diagnostics.has_errors());

    supy::SourceText invalid_semantic_source(11, "names.supy", "say(missing)\nlet x = 1\nlet x = 2\n");
    supy::DiagnosticBag semantic_diagnostics;
    const auto semantic_tokens = supy::Lexer(invalid_semantic_source, semantic_diagnostics).scan();
    const auto invalid_program = supy::Parser(invalid_semantic_source, semantic_tokens, semantic_diagnostics).parse();
    supy::SemanticAnalyzer(semantic_diagnostics).analyze(invalid_program);
    assert(semantic_diagnostics.has_errors());

    supy::SourceText calls_source(15, "function-calls.supy",
        "fn add(left, right) { return left + right }\nsay(add(19, double(2)))\nfn double(value) { return value + value }\n");
    supy::DiagnosticBag calls_diagnostics;
    const auto calls_tokens = supy::Lexer(calls_source, calls_diagnostics).scan();
    const auto calls_program = supy::Parser(calls_source, calls_tokens, calls_diagnostics).parse();
    assert(!calls_diagnostics.has_errors());
    assert(calls_program.statements.size() == 3);
    assert(calls_program.statements[0].parameters.size() == 2);
    assert(calls_program.statements[0].parameters[0].name == "left");
    assert(calls_program.statements[0].parameters[1].name == "right");
    const auto& outer_call = *calls_program.statements[1].expression;
    assert(outer_call.kind == supy::Expression::Kind::Call);
    assert(outer_call.arguments.size() == 2);
    assert(outer_call.arguments[1]->kind == supy::Expression::Kind::Call);
    assert(outer_call.arguments[1]->arguments.size() == 1);
    assert(calls_program.statements[2].parameters.size() == 1);

    supy::SourceText trailing_comma_source(16, "trailing-comma.supy",
        "fn bad(value,) { return value }\nsay(bad(1,))\n");
    supy::DiagnosticBag trailing_comma_diagnostics;
    const auto trailing_comma_tokens = supy::Lexer(trailing_comma_source, trailing_comma_diagnostics).scan();
    (void)supy::Parser(trailing_comma_source, trailing_comma_tokens, trailing_comma_diagnostics).parse();
    assert(trailing_comma_diagnostics.has_errors());

    supy::SourceText semantic_calls_source(17, "semantic-calls.supy",
        "fn add(a, b) { return a + b }\nsay(add(2, 3))\n");
    supy::DiagnosticBag semantic_calls_diagnostics;
    const auto semantic_calls_tokens = supy::Lexer(semantic_calls_source, semantic_calls_diagnostics).scan();
    const auto semantic_calls_program = supy::Parser(semantic_calls_source, semantic_calls_tokens, semantic_calls_diagnostics).parse();
    supy::SemanticAnalyzer(semantic_calls_diagnostics).analyze(semantic_calls_program);
    assert(!semantic_calls_diagnostics.has_errors());

    supy::SourceText wrong_arity_source(18, "wrong-arity.supy",
        "fn add(a, b) { return a + b }\nsay(add(2))\n");
    supy::DiagnosticBag wrong_arity_diagnostics;
    const auto wrong_arity_tokens = supy::Lexer(wrong_arity_source, wrong_arity_diagnostics).scan();
    const auto wrong_arity_program = supy::Parser(wrong_arity_source, wrong_arity_tokens, wrong_arity_diagnostics).parse();
    supy::SemanticAnalyzer(wrong_arity_diagnostics).analyze(wrong_arity_program);
    assert(wrong_arity_diagnostics.has_errors());

    supy::SourceText duplicate_parameter_source(19, "duplicate-parameter.supy",
        "fn bad(value, value) { return value }\nsay(bad(1, 2))\n");
    supy::DiagnosticBag duplicate_parameter_diagnostics;
    const auto duplicate_parameter_tokens = supy::Lexer(duplicate_parameter_source, duplicate_parameter_diagnostics).scan();
    const auto duplicate_parameter_program = supy::Parser(duplicate_parameter_source, duplicate_parameter_tokens, duplicate_parameter_diagnostics).parse();
    supy::SemanticAnalyzer(duplicate_parameter_diagnostics).analyze(duplicate_parameter_program);
    assert(duplicate_parameter_diagnostics.has_errors());
    return 0;
}
