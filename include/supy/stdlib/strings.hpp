#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::strings {
inline std::string trim(std::string_view s) { auto a=s.find_first_not_of(" \t\r\n"); if(a==s.npos)return {}; auto b=s.find_last_not_of(" \t\r\n"); return std::string(s.substr(a,b-a+1)); }
inline std::vector<std::string> split(std::string_view s, char d) { std::vector<std::string> out; std::size_t p=0; for(;;){auto n=s.find(d,p);out.emplace_back(s.substr(p,n==s.npos?n:n-p));if(n==s.npos)break;p=n+1;}return out; }
inline std::string join(const std::vector<std::string>& xs,std::string_view sep){std::string o;for(std::size_t i=0;i<xs.size();++i){if(i)o+=sep;o+=xs[i];}return o;}
inline std::string replace_all(std::string s,std::string_view from,std::string_view to){if(from.empty())return s;std::size_t p=0;while((p=s.find(from,p))!=s.npos){s.replace(p,from.size(),to);p+=to.size();}return s;}
}