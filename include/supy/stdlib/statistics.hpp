#pragma once
#include <algorithm>
#include <numeric>
#include <optional>
#include <vector>
namespace supy::stdlib::statistics {
inline std::optional<double> mean(const std::vector<double>& v){if(v.empty())return std::nullopt;long double s=0;for(double x:v)s+=x;return static_cast<double>(s/v.size());}
inline std::optional<double> median(std::vector<double> v){if(v.empty())return std::nullopt;auto m=v.begin()+v.size()/2;std::nth_element(v.begin(),m,v.end());double hi=*m;if(v.size()%2)return hi;auto lo=*std::max_element(v.begin(),m);return (lo+hi)/2.0;}
}