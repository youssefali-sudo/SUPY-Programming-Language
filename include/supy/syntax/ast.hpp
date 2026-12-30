#pragma once
#include "supy/core/source_span.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
namespace supy {
enum class ValueType { Unknown, Integer, String, Boolean };
struct Parameter { std::string name; SourceSpan span{}; };
struct Expression {
    enum class Kind { String, Integer, Boolean, Name, Add, Subtract, Multiply, Divide, Modulo, Length, Negate, Not, Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual, Call };
    Kind kind{Kind::String};
    SourceSpan span{};
    std::string string_value;
    std::int64_t integer_value{0};
    bool boolean_value{false};
    mutable ValueType inferred_type{ValueType::Unknown};
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    std::vector<std::unique_ptr<Expression>> arguments;
};
struct Statement {
    enum class Kind { Let, Set, Say, If, While, Function, Return };
    Kind kind{Kind::Say};
    SourceSpan span{};
    std::string name;
    std::vector<Parameter> parameters;
    std::unique_ptr<Expression> expression;
    std::vector<Statement> then_body;
    std::vector<Statement> else_body;
    std::vector<Statement> while_body;
    std::vector<Statement> function_body;
};
struct Program { std::vector<Statement> statements; };
}