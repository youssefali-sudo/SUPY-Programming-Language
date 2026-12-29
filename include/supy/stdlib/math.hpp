#pragma once
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <algorithm>
namespace supy::stdlib::math {
inline std::int64_t checked_add(std::int64_t a,std::int64_t b){if((b>0&&a>std::numeric_limits<std::int64_t>::max()-b)||(b<0&&a<std::numeric_limits<std::int64_t>::min()-b))throw std::overflow_error("integer addition overflow");return a+b;}
template<class T> constexpr T clamp(T v,T lo,T hi){if(hi<lo)throw std::invalid_argument("invalid clamp range");return std::min(hi,std::max(lo,v));}
inline std::uint64_t gcd(std::uint64_t a,std::uint64_t b){while(b){auto r=a%b;a=b;b=r;}return a;}
}