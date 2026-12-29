#pragma once
#include <cstddef>
#include <string_view>
namespace supy::stdlib::encoding {
inline bool valid_utf8(std::string_view s) noexcept {std::size_t i=0;while(i<s.size()){unsigned char c=s[i++];if(c<=0x7f)continue;unsigned n=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:99;if(n==99||i+n>s.size())return false;unsigned char first=s[i];if((c==0xe0&&first<0xa0)||(c==0xed&&first>=0xa0)||(c==0xf0&&first<0x90)||(c==0xf4&&first>=0x90))return false;for(unsigned j=0;j<n;++j)if((static_cast<unsigned char>(s[i++])&0xc0)!=0x80)return false;}return true;}
}