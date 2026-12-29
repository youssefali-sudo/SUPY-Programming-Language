#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::path {
inline std::string normalize(std::string_view p){std::vector<std::string> parts;std::string cur;bool absolute=!p.empty()&&(p.front()=='/'||p.front()=='\\');for(char c:p){if(c=='/'||c=='\\'){if(!cur.empty()){if(cur==".."){if(!parts.empty()&&parts.back()!="..")parts.pop_back();else if(!absolute)parts.push_back(cur);}else if(cur!=".")parts.push_back(cur);cur.clear();}}else cur+=c;}if(!cur.empty()&&cur!="."){if(cur==".."&&!parts.empty()&&parts.back()!="..")parts.pop_back();else if(cur!=".."||!absolute)parts.push_back(cur);}std::string o=absolute?"/":"";for(const auto& x:parts){if(!o.empty()&&o.back()!='/')o+='/';o+=x;}return o.empty()?(absolute?"/":"."):o;}
}