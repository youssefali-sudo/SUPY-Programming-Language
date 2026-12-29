#pragma once
#include <optional>
#include <stdexcept>
#include <utility>
namespace supy::stdlib {
template<class T> using Option=std::optional<T>;
template<class T> T value_or_throw(const Option<T>& v,const char* message="missing value"){if(!v)throw std::runtime_error(message);return *v;}
}