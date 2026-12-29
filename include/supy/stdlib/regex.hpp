#pragma once
#include <regex>
#include <string>
#include <string_view>
namespace supy::stdlib::regex {
inline bool full_match(std::string_view text,std::string_view pattern){return std::regex_match(text.begin(),text.end(),std::regex(std::string(pattern)));}
inline std::string replace(std::string_view text,std::string_view pattern,std::string_view replacement){return std::regex_replace(std::string(text),std::regex(std::string(pattern)),std::string(replacement));}
}