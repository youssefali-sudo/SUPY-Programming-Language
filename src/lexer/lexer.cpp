#include "supy/lexer/lexer.hpp"
#include <cstddef>
#include <string_view>
#include <utility>
namespace supy {
Lexer::Lexer(const SourceText& source, DiagnosticBag& diagnostics) noexcept
    : source_(source), diagnostics_(diagnostics) {}
std::vector<Token> Lexer::scan() {
    const std::string_view input = source_.text();
    std::vector<Token> tokens;
    std::size_t pos = 0;
    const auto emit = [&](TokenKind kind, std::size_t begin, std::size_t end) {
        tokens.push_back(Token{kind, SourceSpan{source_.id(), begin, end}});
    };
    const auto report = [&](std::string code, std::string message, std::size_t begin, std::size_t end) {
        diagnostics_.error(std::move(code), std::move(message), SourceSpan{source_.id(), begin, end});
    };
    while (pos < input.size()) {
        const char c = input[pos];
        if (c == ' ' || c == '\t' || c == '\r') { ++pos; continue; }
        if (c == '#') { while (pos < input.size() && input[pos] != '\n') ++pos; continue; }
        const std::size_t begin = pos;
        if (c == '\n' || c == ';') { ++pos; emit(TokenKind::Newline, begin, pos); continue; }
        switch (c) {
            case '=':
                ++pos;
                if (pos < input.size() && input[pos] == '=') { ++pos; emit(TokenKind::EqualEqual, begin, pos); }
                else emit(TokenKind::Equal, begin, pos);
                continue;
            case '!':
                ++pos;
                if (pos < input.size() && input[pos] == '=') { ++pos; emit(TokenKind::NotEqual, begin, pos); }
                else { report("E1005", "expected '=' after '!'", begin, pos); emit(TokenKind::Invalid, begin, pos); }
                continue;
            case '<':
                ++pos;
                if (pos < input.size() && input[pos] == '=') { ++pos; emit(TokenKind::LessEqual, begin, pos); }
                else emit(TokenKind::Less, begin, pos);
                continue;
            case '>':
                ++pos;
                if (pos < input.size() && input[pos] == '=') { ++pos; emit(TokenKind::GreaterEqual, begin, pos); }
                else emit(TokenKind::Greater, begin, pos);
                continue;
            case '{': ++pos; emit(TokenKind::LeftBrace, begin, pos); continue;
            case '}': ++pos; emit(TokenKind::RightBrace, begin, pos); continue;
            case '(': ++pos; emit(TokenKind::LeftParen, begin, pos); continue;
            case ')': ++pos; emit(TokenKind::RightParen, begin, pos); continue;
            case ',': ++pos; emit(TokenKind::Comma, begin, pos); continue;
            case '+': ++pos; emit(TokenKind::Plus, begin, pos); continue;
            case '-': ++pos; emit(TokenKind::Minus, begin, pos); continue;
            case '*': ++pos; emit(TokenKind::Star, begin, pos); continue;
            case '/': ++pos; emit(TokenKind::Slash, begin, pos); continue;
            case '%': ++pos; emit(TokenKind::Percent, begin, pos); continue;
            default: break;
        }
        if (c == '"') {
            ++pos; bool terminated = false; bool invalid_escape = false;
            while (pos < input.size()) {
                const char current = input[pos++];
                if (current == '"') { terminated = true; break; }
                if (current == '\n') { report("E1002", "newline inside string literal", begin, pos); break; }
                if (current == '\\') {
                    if (pos >= input.size()) break;
                    const char escaped = input[pos++];
                    if (escaped != 'n' && escaped != 't' && escaped != 'r' && escaped != '\\' && escaped != '"') {
                        invalid_escape = true; report("E1003", "unsupported string escape", pos - 2, pos);
                    }
                }
            }
            if (!terminated && (pos == input.size() || input[pos - 1] != '\n'))
                report("E1004", "unterminated string literal", begin, pos);
            emit(invalid_escape || !terminated ? TokenKind::Invalid : TokenKind::String, begin, pos);
            continue;
        }
        const auto is_digit = [](char v) { return v >= '0' && v <= '9'; };
        const auto is_alpha = [](char v) { return (v >= 'a' && v <= 'z') || (v >= 'A' && v <= 'Z') || v == '_'; };
        if (is_digit(c)) {
            while (pos < input.size() && is_digit(input[pos])) ++pos;
            emit(TokenKind::Integer, begin, pos); continue;
        }
        if (is_alpha(c)) {
            ++pos;
            while (pos < input.size() && (is_alpha(input[pos]) || is_digit(input[pos]))) ++pos;
            emit(TokenKind::Identifier, begin, pos); continue;
        }
        ++pos; report("E1001", "unexpected character in source", begin, pos); emit(TokenKind::Invalid, begin, pos);
    }
    emit(TokenKind::EndOfFile, input.size(), input.size());
    return tokens;
}
}