#pragma once
#include "supy/stdlib/json.hpp"
#include <stdexcept>
#include <string>
#include <string_view>
namespace supy::stdlib::javascript {
inline std::string string_literal(std::string_view value) {
    return "\"" + json::escape(value) + "\"";
}
inline std::string const_string(std::string_view name, std::string_view value) {
    if (name.empty()) throw std::invalid_argument("JavaScript binding name cannot be empty");
    for (char c : name) {
        const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == '_' || c == '$';
        if (!valid) throw std::invalid_argument("invalid JavaScript binding name");
    }
    if (name.front() >= '0' && name.front() <= '9')
        throw std::invalid_argument("JavaScript binding name cannot start with a digit");
    constexpr std::string_view reserved[] = {
        "await","break","case","catch","class","const","continue","debugger","default",
        "delete","do","else","export","extends","false","finally","for","function","if",
        "import","in","instanceof","let","new","null","return","static","super","switch",
        "this","throw","true","try","typeof","var","void","while","with","yield"
    };
    for (const auto word : reserved)
        if (name == word) throw std::invalid_argument("JavaScript binding name is reserved");
    return "const " + std::string(name) + " = " + string_literal(value) + ";";
}
}
