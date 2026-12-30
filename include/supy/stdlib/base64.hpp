#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace supy::stdlib::base64 {
inline constexpr std::string_view alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
inline std::string encode(const std::vector<std::uint8_t>& input) {
    std::string out; out.reserve(((input.size()+2)/3)*4);
    for(std::size_t i=0;i<input.size();i+=3) {
        const std::uint32_t a=input[i];
        const std::uint32_t b=i+1<input.size()?input[i+1]:0;
        const std::uint32_t c=i+2<input.size()?input[i+2]:0;
        const std::uint32_t n=(a<<16)|(b<<8)|c;
        out.push_back(alphabet[(n>>18)&63]); out.push_back(alphabet[(n>>12)&63]);
        out.push_back(i+1<input.size()?alphabet[(n>>6)&63]:'=');
        out.push_back(i+2<input.size()?alphabet[n&63]:'=');
    }
    return out;
}
inline bool decode(std::string_view input,std::vector<std::uint8_t>& output) {
    if(input.size()%4!=0) return false;
    std::array<int,256> map{}; map.fill(-1);
    for(std::size_t i=0;i<alphabet.size();++i) map[static_cast<unsigned char>(alphabet[i])]=static_cast<int>(i);
    std::vector<std::uint8_t> result; result.reserve((input.size()/4)*3);
    for(std::size_t i=0;i<input.size();i+=4) {
        const bool last=i+4==input.size();
        const int a=map[static_cast<unsigned char>(input[i])], b=map[static_cast<unsigned char>(input[i+1])];
        const bool pad2=input[i+2]=='=', pad3=input[i+3]=='=';
        if(a<0||b<0||(!last&&(pad2||pad3))||(pad2&&!pad3)) return false;
        const int c=pad2?0:map[static_cast<unsigned char>(input[i+2])];
        const int d=pad3?0:map[static_cast<unsigned char>(input[i+3])];
        if(c<0||d<0||(pad2&&(b&15)!=0)||(pad3&&!pad2&&(c&3)!=0)) return false;
        const std::uint32_t n=(static_cast<std::uint32_t>(a)<<18)|(static_cast<std::uint32_t>(b)<<12)|(static_cast<std::uint32_t>(c)<<6)|static_cast<std::uint32_t>(d);
        result.push_back(static_cast<std::uint8_t>((n>>16)&255));
        if(!pad2) result.push_back(static_cast<std::uint8_t>((n>>8)&255));
        if(!pad3) result.push_back(static_cast<std::uint8_t>(n&255));
    }
    output=std::move(result); return true;
}
}
