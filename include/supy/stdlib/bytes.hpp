#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::bytes {
inline std::string to_hex(const std::vector<std::uint8_t>& v){static constexpr char h[]="0123456789abcdef";std::string o;o.reserve(v.size()*2);for(auto b:v){o+=h[b>>4];o+=h[b&15];}return o;}
inline bool from_hex(std::string_view s,std::vector<std::uint8_t>& out){if(s.size()%2)return false;auto digit=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;};std::vector<std::uint8_t> tmp;for(std::size_t i=0;i<s.size();i+=2){int a=digit(s[i]),b=digit(s[i+1]);if(a<0||b<0)return false;tmp.push_back(static_cast<std::uint8_t>((a<<4)|b));}out=std::move(tmp);return true;}
}