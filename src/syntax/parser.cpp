#include "supy/syntax/parser.hpp"
#include <charconv>
#include <functional>
#include <string_view>
#include <system_error>
#include <utility>
namespace supy {
Parser::Parser(const SourceText& source, const std::vector<Token>& tokens, DiagnosticBag& diagnostics) noexcept
    : source_(source), tokens_(tokens), diagnostics_(diagnostics) {}
Program Parser::parse() {
    Program program;
    const auto kind = [&](std::size_t i) { return i < tokens_.size() ? tokens_[i].kind : TokenKind::EndOfFile; };
    const auto span = [&](std::size_t i) { return i < tokens_.size() ? tokens_[i].span : SourceSpan{source_.id(), source_.text().size(), source_.text().size()}; };
    const auto text = [&](std::size_t i) -> std::string_view { return source_.slice(span(i)); };
    const auto report = [&](std::string code, std::string message, SourceSpan where) { diagnostics_.error(std::move(code), std::move(message), where); };
    const auto advance = [&]() { if (position_ < tokens_.size()) ++position_; };
    const auto skip_newlines = [&]() { while (kind(position_) == TokenKind::Newline) advance(); };
    std::function<std::unique_ptr<Expression>()> atom, expression;
    atom = [&]() -> std::unique_ptr<Expression> {
        const auto current = position_; const auto tk = kind(current);
        if (tk == TokenKind::String) {
            const auto raw = text(current); auto node = std::make_unique<Expression>();
            node->kind = Expression::Kind::String; node->span = span(current);
            for (std::size_t i=1; i+1<raw.size(); ++i) {
                char v=raw[i]; if(v=='\\' && i+1<raw.size()-1) { const char e=raw[++i]; switch(e) {
                    case 'n':v='\n';break; case 't':v='\t';break; case 'r':v='\r';break;
                    case '\\':v='\\';break; case '"':v='"';break; default:v=e;break;
                }} node->string_value.push_back(v);
            } advance(); return node;
        }
        if (tk == TokenKind::LeftParen) {
            advance(); auto grouped=expression();
            if(kind(position_)!=TokenKind::RightParen) report("E2030","expected ')' after grouped expression",span(position_));
            else advance();
            return grouped;
        }
        if (tk == TokenKind::Minus) {
            advance(); auto operand=atom();
            if(!operand) return {};
            auto node=std::make_unique<Expression>(); node->kind=Expression::Kind::Negate;
            node->span={source_.id(),span(current).begin,operand->span.end}; node->left=std::move(operand); return node;
        }
        if (tk == TokenKind::Integer) {
            const auto raw=text(current); auto node=std::make_unique<Expression>();
            node->kind=Expression::Kind::Integer; node->span=span(current);
            const auto result=std::from_chars(raw.data(),raw.data()+raw.size(),node->integer_value);
            if(result.ec!=std::errc{} || result.ptr!=raw.data()+raw.size()) {
                report("E2001","integer literal is outside the signed 64-bit range",span(current)); node->integer_value=0;
            } advance(); return node;
        }
        if (tk == TokenKind::Identifier) {
            if (text(current)=="true" || text(current)=="false") {
                auto node=std::make_unique<Expression>(); node->kind=Expression::Kind::Boolean;
                node->boolean_value=text(current)=="true"; node->span=span(current); advance(); return node;
            }
            if (text(current)=="len" && kind(current+1)==TokenKind::LeftParen) {
                advance(); advance(); auto arg=atom();
                if(kind(position_)!=TokenKind::RightParen) report("E2009","expected ')' after len argument",span(position_));
                else advance();
                auto node=std::make_unique<Expression>(); node->kind=Expression::Kind::Length;
                node->span={source_.id(),span(current).begin,position_>current?span(position_-1).end:span(current).end};
                node->left=std::move(arg); return node;
            }
            if(kind(current+1)==TokenKind::LeftParen ||
               (kind(current+1)==TokenKind::Dot && kind(current+2)==TokenKind::Identifier && kind(current+3)==TokenKind::LeftParen)) {
                auto node=std::make_unique<Expression>(); node->kind=Expression::Kind::Call;
                node->span=span(current); node->string_value=std::string(text(current));
                advance();
                if(kind(position_)==TokenKind::Dot) {
                    advance(); node->string_value += "." + std::string(text(position_)); advance();
                }
                advance();
                if(kind(position_)!=TokenKind::RightParen) {
                    while(true) {
                        auto argument=expression();
                        if(argument) node->arguments.push_back(std::move(argument));
                        if(kind(position_)==TokenKind::Comma) {
                            advance();
                            if(kind(position_)==TokenKind::RightParen || kind(position_)==TokenKind::Comma) {
                                report("E2017","expected an argument after ','",span(position_)); break;
                            }
                            continue;
                        }
                        break;
                    }
                }
                if(kind(position_)!=TokenKind::RightParen)
                    report("E2018","expected ')' after function arguments",span(position_));
                else advance();
                node->span={source_.id(),span(current).begin,position_>current?span(position_-1).end:span(current).end};
                return node;
            }
            auto node=std::make_unique<Expression>(); node->kind=Expression::Kind::Name;
            node->span=span(current); node->string_value=std::string(text(current)); advance(); return node;
        }
        report("E2002","expected a value",span(current)); return {};
    };
    std::function<std::unique_ptr<Expression>()> factor, term;
    factor = [&]() -> std::unique_ptr<Expression> {
        auto lhs=atom();
        while(kind(position_)==TokenKind::Star || kind(position_)==TokenKind::Slash || kind(position_)==TokenKind::Percent) {
            const auto op=kind(position_); advance(); auto rhs=atom(); if(!lhs||!rhs) return {};
            auto n=std::make_unique<Expression>();
            n->kind=op==TokenKind::Star?Expression::Kind::Multiply:(op==TokenKind::Slash?Expression::Kind::Divide:Expression::Kind::Modulo);
            n->span={source_.id(),lhs->span.begin,rhs->span.end}; n->left=std::move(lhs); n->right=std::move(rhs); lhs=std::move(n);
        }
        return lhs;
    };
    term = [&]() -> std::unique_ptr<Expression> {
        auto lhs=factor();
        while(kind(position_)==TokenKind::Plus || kind(position_)==TokenKind::Minus) {
            const auto op=kind(position_); advance(); auto rhs=factor(); if(!lhs||!rhs) return {};
            auto n=std::make_unique<Expression>(); n->kind=op==TokenKind::Plus?Expression::Kind::Add:Expression::Kind::Subtract;
            n->span={source_.id(),lhs->span.begin,rhs->span.end}; n->left=std::move(lhs); n->right=std::move(rhs); lhs=std::move(n);
        }
        return lhs;
    };
    expression = [&]() -> std::unique_ptr<Expression> {
        auto lhs=term();
        const auto op=kind(position_);
        if(op==TokenKind::EqualEqual || op==TokenKind::Less || op==TokenKind::Greater) {
            advance(); auto rhs=term(); if(!lhs||!rhs) return {};
            auto n=std::make_unique<Expression>();
            n->kind=op==TokenKind::EqualEqual?Expression::Kind::Equal:(op==TokenKind::Less?Expression::Kind::Less:Expression::Kind::Greater);
            n->span={source_.id(),lhs->span.begin,rhs->span.end}; n->left=std::move(lhs); n->right=std::move(rhs); lhs=std::move(n);
        }
        return lhs;
    };
    std::function<std::vector<Statement>(bool)> parse_block;
    std::function<bool(Statement&)> parse_statement;
    parse_statement = [&](Statement& s) -> bool {
        const auto begin=position_;
        if(kind(position_)==TokenKind::Identifier && text(position_)=="use") {
            advance(); s.kind=Statement::Kind::Import;
            if(kind(position_)!=TokenKind::Identifier) { report("E2021","expected a module name after use",span(position_)); return false; }
            s.name=std::string(text(position_)); advance();
            if(kind(position_)!=TokenKind::Newline && kind(position_)!=TokenKind::EndOfFile && kind(position_)!=TokenKind::RightBrace)
                report("E2022","unexpected token after module name",span(position_));
            s.span={source_.id(),span(begin).begin,span(position_-1).end}; return true;
        }
        if(kind(position_)==TokenKind::Identifier && text(position_)=="fn") {
            advance(); s.kind=Statement::Kind::Function;
            if(kind(position_)!=TokenKind::Identifier) { report("E2014","expected a function name",span(position_)); return false; }
            s.name=std::string(text(position_)); advance();
            if(kind(position_)!=TokenKind::LeftParen) report("E2015","expected '(' after function name",span(position_));
            else advance();
            if(kind(position_)!=TokenKind::RightParen) {
                while(true) {
                    if(kind(position_)!=TokenKind::Identifier) {
                        report("E2019","expected a parameter name",span(position_)); break;
                    }
                    s.parameters.push_back(Parameter{std::string(text(position_)),span(position_)});
                    advance();
                    if(kind(position_)==TokenKind::Comma) {
                        advance();
                        if(kind(position_)==TokenKind::RightParen || kind(position_)==TokenKind::Comma) {
                            report("E2020","expected a parameter after ','",span(position_)); break;
                        }
                        continue;
                    }
                    break;
                }
            }
            if(kind(position_)!=TokenKind::RightParen) report("E2018","expected ')' after function parameters",span(position_));
            else advance();
            skip_newlines();
            if(kind(position_)!=TokenKind::LeftBrace) report("E2016","expected '{' before function body",span(position_));
            else advance();
            s.function_body=parse_block(true);
            const auto end=position_>begin?span(position_-1).end:span(begin).end;
            s.span={source_.id(),span(begin).begin,end}; return true;
        }
        if(kind(position_)==TokenKind::Identifier && text(position_)=="return") {
            advance(); s.kind=Statement::Kind::Return; s.expression=expression();
            const auto last=position_>begin?position_-1:begin;
            s.span={source_.id(),span(begin).begin,span(last).end}; return s.expression!=nullptr;
        }
        if(kind(position_)==TokenKind::Identifier && (text(position_)=="if" || text(position_)=="while")) {
            const bool is_while=text(position_)=="while";
            advance(); s.kind=is_while?Statement::Kind::While:Statement::Kind::If;
            s.expression=expression();
            skip_newlines();
            if(kind(position_)!=TokenKind::LeftBrace) report("E2010","expected '{' after control-flow condition",span(position_));
            else advance();
            auto body=parse_block(true);
            if(is_while) s.while_body=std::move(body); else s.then_body=std::move(body);
            if(!is_while) {
                skip_newlines();
                if(kind(position_)==TokenKind::Identifier && text(position_)=="else") {
                    advance(); skip_newlines();
                    if(kind(position_)!=TokenKind::LeftBrace) report("E2011","expected '{' after else",span(position_));
                    else advance();
                    s.else_body=parse_block(true);
                }
            }
            const auto end=position_>begin?span(position_-1).end:span(begin).end;
            s.span={source_.id(),span(begin).begin,end}; return s.expression!=nullptr;
        }
        if(kind(position_)==TokenKind::Identifier && text(position_)=="let") {
            advance(); s.kind=Statement::Kind::Let;
            if(kind(position_)!=TokenKind::Identifier) { report("E2003","expected a variable name",span(position_)); return false; }
            s.name=std::string(text(position_)); advance();
            if(kind(position_)!=TokenKind::Equal) report("E2004","expected '=' after variable name",span(position_)); else advance();
        } else if(kind(position_)==TokenKind::Identifier && kind(position_+1)==TokenKind::Equal) {
            s.kind=Statement::Kind::Set; s.name=std::string(text(position_)); advance(); advance();
        } else if(kind(position_)==TokenKind::Identifier && (text(position_)=="say" || text(position_)=="print")) {
            advance(); s.kind=Statement::Kind::Say;
            if(kind(position_)!=TokenKind::LeftParen) report("E2005","expected '(' after say",span(position_)); else advance();
        } else { report("E2006","expected fn, return, let, assignment, say(expression), if, or while",span(position_)); return false; }
        s.expression=expression();
        if(s.kind==Statement::Kind::Say) { if(kind(position_)!=TokenKind::RightParen) report("E2007","expected ')' after expression",span(position_)); else advance(); }
        if(kind(position_)!=TokenKind::Newline && kind(position_)!=TokenKind::RightBrace && kind(position_)!=TokenKind::EndOfFile) {
            report("E2008","expected end of statement",span(position_));
            while(kind(position_)!=TokenKind::Newline && kind(position_)!=TokenKind::RightBrace && kind(position_)!=TokenKind::EndOfFile) advance();
        }
        const auto last=position_>begin?position_-1:begin; s.span={source_.id(),span(begin).begin,span(last).end};
        return s.expression!=nullptr;
    };
    parse_block = [&](bool braced) {
        std::vector<Statement> statements;
        while(kind(position_)!=TokenKind::EndOfFile && (!braced || kind(position_)!=TokenKind::RightBrace)) {
            skip_newlines(); if(kind(position_)==TokenKind::EndOfFile || (braced && kind(position_)==TokenKind::RightBrace)) break;
            Statement s; const auto before=position_;
            if(parse_statement(s)) statements.push_back(std::move(s));
            if(position_==before) advance();
            skip_newlines();
        }
        if(braced) { if(kind(position_)==TokenKind::RightBrace) advance(); else report("E2012","expected '}' to close block",span(position_)); }
        return statements;
    };
    program.statements=parse_block(false);
    return program;
}
}