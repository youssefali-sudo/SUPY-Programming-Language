#pragma once
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::csv {
inline bool parse_row(std::string_view s,std::vector<std::string>& out){std::vector<std::string> row;std::string field;bool quoted=false;for(std::size_t i=0;i<s.size();++i){char c=s[i];if(quoted){if(c=='"'&&i+1<s.size()&&s[i+1]=='"'){field+='"';++i;}else if(c=='"')quoted=false;else field+=c;}else if(c=='"'&&field.empty())quoted=true;else if(c==','){row.push_back(field);field.clear();}else field+=c;}if(quoted)return false;row.push_back(field);out=std::move(row);return true;}
}