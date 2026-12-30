#pragma once
#include <cstdint>
#include <cstddef>
#include <optional>
#include <string_view>
namespace supy::stdlib::color {
struct Rgba { std::uint8_t r{},g{},b{},a{255}; friend bool operator==(const Rgba&,const Rgba&)=default; };
inline int hex(char c) { if(c>='0'&&c<='9')return c-'0'; if(c>='a'&&c<='f')return c-'a'+10; if(c>='A'&&c<='F')return c-'A'+10; return -1; }
inline std::optional<Rgba> from_hex(std::string_view s) {
    if(!s.empty()&&s.front()=='#') s.remove_prefix(1);
    if(s.size()!=6&&s.size()!=8) return std::nullopt;
    std::uint8_t v[4]={0,0,0,255};
    for(std::size_t i=0;i<s.size()/2;++i){int a=hex(s[i*2]),b=hex(s[i*2+1]);if(a<0||b<0)return std::nullopt;v[i]=static_cast<std::uint8_t>((a<<4)|b);}
    return Rgba{v[0],v[1],v[2],v[3]};
}
}
