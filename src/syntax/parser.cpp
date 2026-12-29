#include "supy/syntax/parser.hpp"
#include <charconv>
#include <functional>
#include <string_view>
#include <system_error>
#include <utility>

namespace supy {
Parser::Parser(const SourceText& source, const std::vector<Token>& tokens,
               DiagnosticBag& diagnostics) noexcept
    : source_(source), tokens_(tokens), diagnostics_(diagnostics) {}

Program Parser::parse() {
    Program program;
    const auto kind = [&](std::size_t index) {
        return index < tokens_.size() ? tokens_[index].kind : TokenKind::EndOfFile;
    };
    const auto span = [&](std::size_t index) {
        return index < tokens_.size() ? tokens_[index].span
                                     : SourceSpan{source_.id(), source_.text().size(), source_.text().size()};
    };
    const auto text = [&](std::size_t index) -> std::string_view {
        return source_.slice(span(index));
    };
    const auto report = [&](std::string code, std::string message, SourceSpan where) {
        diagnostics_.error(std::move(code), std::move(message), where);
    };
    const auto advance = [&]() { if (position_ < tokens_.size()) ++position_; };
    const auto skip_newlines = [&]() {
        while (kind(position_) == TokenKind::Newline) advance();
    };

    std::function<std::unique_ptr<Expression>()> parse_atom;
    parse_atom = [&]() -> std::unique_ptr<Expression> {
        const auto current = position_;
        const auto token_kind = kind(current);
        if (token_kind == TokenKind::String) {
            const auto raw = text(current);
            auto node = std::make_unique<Expression>();
            node->kind = Expression::Kind::String;
            node->span = span(current);
            for (std::size_t i = 1; i + 1 < raw.size(); ++i) {
                char value = raw[i];
                if (value == '\\' && i + 1 < raw.size() - 1) {
                    const char escaped = raw[++i];
                    switch (escaped) {
                        case 'n': value = '\n'; break;
                        case 't': value = '\t'; break;
                        case 'r': value = '\r'; break;
                        case '\\': value = '\\'; break;
                        case '"': value = '"'; break;
                        default: value = escaped; break;
                    }
                }
                node->string_value.push_back(value);
            }
            advance();
            return node;
        }
        if (token_kind == TokenKind::Integer) {
            const auto raw = text(current);
            auto node = std::make_unique<Expression>();
            node->kind = Expression::Kind::Integer;
            node->span = span(current);
            const auto result = std::from_chars(raw.data(), raw.data() + raw.size(), node->integer_value);
            if (result.ec != std::errc{} || result.ptr != raw.data() + raw.size()) {
                report("E2001", "integer literal is outside the signed 64-bit range", span(current));
                node->integer_value = 0;
            }
            advance();
            return node;
        }
        if (token_kind == TokenKind::Identifier) {
            if (text(current) == "len" && kind(current + 1) == TokenKind::LeftParen) {
                advance();
                advance();
                auto argument = parse_atom();
                if (kind(position_) != TokenKind::RightParen) {
                    report("E2009", "expected ')' after len argument", span(position_));
                } else {
                    advance();
                }
                auto node = std::make_unique<Expression>();
                node->kind = Expression::Kind::Length;
                node->span = {source_.id(), span(current).begin,
                              position_ > current ? span(position_ - 1).end : span(current).end};
                node->left = std::move(argument);
                return node;
            }
            auto node = std::make_unique<Expression>();
            node->kind = Expression::Kind::Name;
            node->span = span(current);
            node->string_value = std::string(text(current));
            advance();
            return node;
        }
        report("E2002", "expected a value", span(current));
        return {};
    };

    while (kind(position_) != TokenKind::EndOfFile) {
        skip_newlines();
        if (kind(position_) == TokenKind::EndOfFile) break;
        const auto statement_begin = position_;
        Statement statement;
        if (kind(position_) == TokenKind::Identifier && text(position_) == "let") {
            advance();
            statement.kind = Statement::Kind::Let;
            if (kind(position_) != TokenKind::Identifier) {
                report("E2003", "expected a variable name", span(position_));
                while (kind(position_) != TokenKind::Newline && kind(position_) != TokenKind::EndOfFile) advance();
                skip_newlines();
                continue;
            }
            statement.name = std::string(text(position_));
            advance();
            if (kind(position_) != TokenKind::Equal) {
                report("E2004", "expected '=' after variable name", span(position_));
            } else advance();
        } else if (kind(position_) == TokenKind::Identifier &&
                   (text(position_) == "say" || text(position_) == "print")) {
            advance();
            statement.kind = Statement::Kind::Say;
            if (kind(position_) != TokenKind::LeftParen) {
                report("E2005", "expected '(' after say", span(position_));
            } else advance();
        } else {
            report("E2006", "expected let or say(expression)", span(position_));
            while (kind(position_) != TokenKind::Newline && kind(position_) != TokenKind::EndOfFile) advance();
            skip_newlines();
            continue;
        }

        statement.expression = parse_atom();
        while (kind(position_) == TokenKind::Plus) {
            advance();
            auto rhs = parse_atom();
            if (!statement.expression || !rhs) break;
            auto combined = std::make_unique<Expression>();
            combined->kind = Expression::Kind::Add;
            combined->span = {source_.id(), statement.expression->span.begin, rhs->span.end};
            combined->left = std::move(statement.expression);
            combined->right = std::move(rhs);
            statement.expression = std::move(combined);
        }
        if (statement.kind == Statement::Kind::Say) {
            if (kind(position_) != TokenKind::RightParen) {
                report("E2007", "expected ')' after expression", span(position_));
            } else advance();
        }
        if (kind(position_) != TokenKind::Newline && kind(position_) != TokenKind::EndOfFile) {
            report("E2008", "expected end of statement", span(position_));
            while (kind(position_) != TokenKind::Newline && kind(position_) != TokenKind::EndOfFile) advance();
        }
        const auto last = position_ > statement_begin ? position_ - 1 : statement_begin;
        statement.span = {source_.id(), span(statement_begin).begin, span(last).end};
        if (statement.expression) program.statements.push_back(std::move(statement));
        skip_newlines();
    }
    return program;
}
}
