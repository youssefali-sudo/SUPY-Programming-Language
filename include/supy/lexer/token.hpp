#pragma once
#include "supy/core/source_span.hpp"
#include <string_view>
namespace supy {
enum class TokenKind {
    Identifier, Integer, String,
    Equal, EqualEqual, NotEqual, Less, LessEqual, Greater, GreaterEqual, LeftBrace, RightBrace,
    LeftParen, RightParen, Comma, Plus, Minus, Star, Slash, Percent,
    Newline, EndOfFile, Invalid
};
struct Token { TokenKind kind{TokenKind::Invalid}; SourceSpan span{}; };
[[nodiscard]] std::string_view token_kind_name(TokenKind kind) noexcept;
}