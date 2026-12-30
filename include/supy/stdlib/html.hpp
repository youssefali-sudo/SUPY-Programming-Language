#pragma once
#include <stdexcept>
#include <string>
#include <string_view>
namespace supy::stdlib::html {
inline std::string escape(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c; break;
        }
    }
    return out;
}
inline bool valid_tag(std::string_view tag) {
    if (tag.empty()) return false;
    const char first = tag.front();
    if (!((first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z'))) return false;
    for (char c : tag.substr(1)) {
        const bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == '-';
        if (!valid) return false;
    }
    const auto lower = [&tag]() {
        std::string s(tag);
        for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        return s;
    }();
    return lower != "script" && lower != "style" && lower != "textarea" && lower != "title" &&
           lower != "plaintext" && lower != "xmp" && lower != "iframe" && lower != "noembed" &&
           lower != "noframes" && lower != "noscript" && lower != "br" && lower != "img" &&
           lower != "input" && lower != "meta" && lower != "link" && lower != "hr" &&
           lower != "area" && lower != "base" && lower != "col" && lower != "embed" &&
           lower != "source" && lower != "track" && lower != "wbr" && lower != "param";
}
inline std::string element(std::string_view tag, std::string_view text) {
    if (!valid_tag(tag)) throw std::invalid_argument("invalid or unsupported HTML text-element tag");
    return "<" + std::string(tag) + ">" + escape(text) + "</" + std::string(tag) + ">";
}
}
