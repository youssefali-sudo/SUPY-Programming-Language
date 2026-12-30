#pragma once
#include <string>
#include <string_view>
namespace supy::stdlib::css {
inline bool valid_property(std::string_view property) {
    if (property.empty()) return false;
    for (char c : property) {
        const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == '-';
        if (!valid) return false;
    }
    return true;
}
inline bool safe_value(std::string_view value) {
    for (unsigned char c : value) {
        if (c == ';' || c == '{' || c == '}' || c == '<' || c == '>' || c == 0 ||
            c == '\n' || c == '\r') return false;
    }
    return true;
}
inline std::string declaration(std::string_view property, std::string_view value) {
    if (!valid_property(property) || !safe_value(value))
        throw std::invalid_argument("invalid CSS declaration");
    return std::string(property) + ": " + std::string(value) + ";";
}
}
