#pragma once
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
namespace supy::stdlib::format {
template<class T> std::string to_string(const T& v){std::ostringstream s;s<<v;return s.str();}
template<class... T> std::string concat(const T&... v){std::ostringstream s;(s<<...<<v);return s.str();}
}