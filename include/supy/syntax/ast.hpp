#pragma once
#include "supy/core/source_span.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace supy {
struct Expression {
    enum class Kind { String, Integer, Name, Add };
    Kind kind{Kind::String};
    SourceSpan span{};
    std::string string_value;
    std::int64_t integer_value{0};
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
