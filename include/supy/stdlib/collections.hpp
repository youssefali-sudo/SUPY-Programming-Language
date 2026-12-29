#pragma once
#include <algorithm>
#include <vector>
namespace supy::stdlib::collections {
template<class T> std::vector<T> unique_stable(const std::vector<T>& v){std::vector<T> out;for(const auto& x:v)if(std::find(out.begin(),out.end(),x)==out.end())out.push_back(x);return out;}
template<class T> bool contains(const std::vector<T>& v,const T& x){return std::find(v.begin(),v.end(),x)!=v.end();}
}