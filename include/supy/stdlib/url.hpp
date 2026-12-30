#pragma once
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
namespace supy::stdlib::url {
inline std::string encode_component(std::string_view input) {
    constexpr char hex[]="0123456789ABCDEF";
    std::string out;
    for (unsigned char c : input) {
        if ((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~') out+=static_cast<char>(c);
        else { out+='%'; out+=hex[c>>4]; out+=hex[c&15]; }
    }
    return out;
}
inline int hex_value(char c) {
    if(c>='0'&&c<='9') return c-'0';
    if(c>='A'&&c<='F') return c-'A'+10;
    if(c>='a'&&c<='f') return c-'a'+10;
    return -1;
}
inline bool decode_component(std::string_view input,std::string& output) {
    std::string decoded;
    decoded.reserve(input.size());
    for(std::size_t i=0;i<input.size();++i) {
        if(input[i]=='+') { decoded+=' '; continue; }
        if(input[i]=='%') {
            if(i+2>=input.size()) return false;
            int a=hex_value(input[i+1]), b=hex_value(input[i+2]);
            if(a<0||b<0) return false;
            decoded+=static_cast<char>((a<<4)|b); i+=2;
        } else decoded+=input[i];
    }
    output=std::move(decoded); return true;
}
}
