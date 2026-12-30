#pragma once
#include <map>
#include <string>
#include <string_view>
#include <cctype>
#include <utility>
namespace supy::stdlib::ini {
using Section=std::map<std::string,std::string>;
using Document=std::map<std::string,Section>;
inline std::string trim(std::string_view s) {
    auto a=s.find_first_not_of(" \t\r"), b=s.find_last_not_of(" \t\r");
    if(a==std::string_view::npos)return {};
    return std::string(s.substr(a,b-a+1));
}
inline bool parse(std::string_view source,Document& output) {
    Document parsed; std::string section; std::size_t pos=0;
    while(pos<=source.size()) {
        auto end=source.find('\n',pos); if(end==std::string_view::npos)end=source.size();
        auto line=trim(source.substr(pos,end-pos)); pos=end+1;
        if(line.empty()||line[0]==';'||line[0]=='#') { if(end==source.size())break; continue; }
        if(line.front()=='['&&line.back()==']'&&line.size()>2) { section=trim(std::string_view(line).substr(1,line.size()-2)); if(section.empty())return false; parsed[section]; }
        else {
            auto eq=line.find('='); if(eq==std::string::npos)return false;
            auto key=trim(std::string_view(line).substr(0,eq)), value=trim(std::string_view(line).substr(eq+1));
            if(key.empty())return false;
            if(!parsed[section].emplace(std::move(key),std::move(value)).second)return false;
        }
        if(end==source.size())break;
    }
    output=std::move(parsed); return true;
}
inline const std::string* get(const Document& doc,std::string_view section,std::string_view key) {
    auto s=doc.find(std::string(section)); if(s==doc.end())return nullptr;
    auto v=s->second.find(std::string(key)); return v==s->second.end()?nullptr:&v->second;
}
}
