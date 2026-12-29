#pragma once
#include "supy/core/source_span.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace supy {
enum class ValueType { Unknown, Integer, String };
struct Expression {
    enum class Kind { String, Integer, Name, Add, Length };
    Kind kind{Kind::String};
    SourceSpan span{};
    std::string string_value;
    std::int64_t integer_value{0};
    mutable ValueType inferred_type{ValueType::Unknown};
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
};
struct Statement {
    enum class Kind { Let, Say };
    Kind kind{Kind::Say};
    SourceSpan span{};
    std::string name;
    std::unique_ptr<Expression> expression;
};
struct Program {
    std::vector<Statement> statements;
};
}
