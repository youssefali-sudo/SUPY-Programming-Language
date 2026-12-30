#pragma once
#include <stdexcept>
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
            c == '\n' || c == '\r' || c == '\\' || c == '@') return false;
    }
    const auto lower = [&value]() {
        std::string s(value);
        for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        return s;
    }();
    return lower.find("url(") == std::string::npos &&
           lower.find("expression") == std::string::npos &&
           lower.find("@import") == std::string::npos;
}
inline std::string declaration(std::string_view property, std::string_view value) {
    if (!valid_property(property) || !safe_value(value))
        throw std::invalid_argument("invalid CSS declaration");
    return std::string(property) + ": " + std::string(value) + ";";
}
}
