#pragma once
#include <cstdint>
#include <string_view>
namespace supy::stdlib::crc32 {
inline std::uint32_t checksum(std::string_view data) noexcept {
    std::uint32_t crc=0xFFFFFFFFu;
    for(unsigned char byte:data) {
        crc^=byte;
        for(int bit=0;bit<8;++bit) crc=(crc>>1)^(0xEDB88320u & (0u-(crc&1u)));
    }
    return crc^0xFFFFFFFFu;
}
}
