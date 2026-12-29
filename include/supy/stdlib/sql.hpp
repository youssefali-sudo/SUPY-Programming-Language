#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::sql {
struct PreparedQuery {std::string text;std::size_t parameters{0};};
inline PreparedQuery placeholders(std::string_view prefix,std::size_t count){if(count>65535)throw std::length_error("too many SQL parameters");PreparedQuery q{std::string(prefix),count};for(std::size_t i=0;i<count;++i){if(i)q.text+=", ";q.text+='?';}return q;}
inline bool valid_identifier(std::string_view s){if(s.empty()||!((s[0]>='A'&&s[0]<='Z')||(s[0]>='a'&&s[0]<='z')||s[0]=='_'))return false;for(char c:s)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return false;return true;}
}