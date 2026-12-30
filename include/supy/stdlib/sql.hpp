#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>
namespace supy::stdlib::sql {
using Blob = std::vector<std::uint8_t>;
using Value = std::variant<std::nullptr_t, std::int64_t, double, bool, std::string, Blob>;
struct PreparedQuery {
    std::string text;
    std::vector<Value> parameters;
    [[nodiscard]] std::size_t parameter_count() const noexcept { return parameters.size(); }
};
inline bool valid_identifier(std::string_view s) {
    if (s.empty() || !((s[0]>='A'&&s[0]<='Z')||(s[0]>='a'&&s[0]<='z')||s[0]=='_')) return false;
    for (char c : s) if (!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_')) return false;
    return true;
}
inline bool valid_qualified_identifier(std::string_view s) {
    std::size_t start = 0;
    while (start < s.size()) {
        const auto dot = s.find('.', start);
        const auto part = s.substr(start, dot == std::string_view::npos ? s.size()-start : dot-start);
        if (!valid_identifier(part)) return false;
        if (dot == std::string_view::npos) return true;
        start = dot + 1;
    }
    return false;
}
inline PreparedQuery placeholders(std::string_view prefix, std::size_t count) {
    if (count > 65535) throw std::length_error("too many SQL parameters");
    PreparedQuery q{std::string(prefix), {}};
    q.parameters.reserve(count);
    for (std::size_t i=0; i<count; ++i) {
        if (i) q.text += ", ";
        q.text += '?';
        q.parameters.emplace_back(nullptr);
    }
    return q;
}
class Query {
public:
    static Query select(const std::vector<std::string>& columns, std::string_view table) {
        if (columns.empty() || !valid_qualified_identifier(table))
            throw std::invalid_argument("invalid SQL select source");
        std::string sql = "SELECT ";
        for (std::size_t i=0; i<columns.size(); ++i) {
            if (!valid_qualified_identifier(columns[i])) throw std::invalid_argument("invalid SQL column identifier");
            if (i) sql += ", ";
            sql += columns[i];
        }
        sql += " FROM ";
        sql += table;
        return Query(std::move(sql));
    }
    Query& where_equal(std::string_view column, Value value) {
        if (!valid_qualified_identifier(column)) throw std::invalid_argument("invalid SQL column identifier");
        if (has_limit_) throw std::logic_error("WHERE cannot be appended after LIMIT");
        text_ += has_where_ ? " AND " : " WHERE ";
        text_ += column;
        text_ += " = ?";
        parameters_.push_back(std::move(value));
        has_where_ = true;
        return *this;
    }
    Query& limit(std::size_t count) {
        if (has_limit_) throw std::logic_error("SQL LIMIT is already set");
        if (count > 1000000) throw std::out_of_range("SQL result limit exceeds safety cap");
        text_ += " LIMIT ";
        text_ += std::to_string(count);
        has_limit_ = true;
        return *this;
    }
    [[nodiscard]] PreparedQuery build() const { return PreparedQuery{text_, parameters_}; }
private:
    explicit Query(std::string sql) : text_(std::move(sql)) {}
    std::string text_;
    std::vector<Value> parameters_;
    bool has_where_{false};
    bool has_limit_{false};
};
}
