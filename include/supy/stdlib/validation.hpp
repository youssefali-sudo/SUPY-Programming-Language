#pragma once
#include <cctype>
#include <string_view>
namespace supy::stdlib::validation {
inline bool identifier(std::string_view s) noexcept {if(s.empty()||!(std::isalpha(static_cast<unsigned char>(s[0]))||s[0]=='_'))return false;for(char c:s)if(!(std::isalnum(static_cast<unsigned char>(c))||c=='_'))return false;return true;}
inline bool ascii_digits(std::string_view s) noexcept {if(s.empty())return false;for(char c:s)if(c<'0'||c>'9')return false;return true;}
}