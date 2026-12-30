#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
namespace supy::stdlib::cli {
struct Arguments { std::vector<std::string> positional; std::map<std::string,std::string> options; };
inline bool parse(const std::vector<std::string>& args,Arguments& output) {
    Arguments parsed;
    for(std::size_t i=0;i<args.size();++i) {
        const auto& arg=args[i];
        if(arg.size()>2&&arg.rfind("--",0)==0) {
            auto eq=arg.find('=');
            std::string key=arg.substr(2,eq==std::string::npos?std::string::npos:eq-2);
            if(key.empty()||parsed.options.contains(key))return false;
            std::string value;
            if(eq!=std::string::npos)value=arg.substr(eq+1);
            else if(i+1<args.size()&&args[i+1].rfind("--",0)!=0)value=args[++i];
            else value="true";
            parsed.options.emplace(std::move(key),std::move(value));
        } else parsed.positional.push_back(arg);
    }
    output=std::move(parsed); return true;
}
}
