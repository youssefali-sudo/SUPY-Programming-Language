#pragma once
#include "supy/core/source_span.hpp"
#include <string_view>
namespace supy {
enum class TokenKind { Identifier, Integer, String, Equal, EqualEqual, Less, Greater, LeftBrace, RightBrace, LeftParen, RightParen, Comma, Dot, Plus, Minus, Star, Slash, Percent, Newline, EndOfFile, Invalid };
struct Token { TokenKind kind{TokenKind::Invalid}; SourceSpan span{}; };
[[nodiscard]] std::string_view token_kind_name(TokenKind kind) noexcept;
}