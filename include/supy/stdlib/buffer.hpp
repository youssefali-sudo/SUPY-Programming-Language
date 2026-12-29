#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
namespace supy::stdlib {
class ByteBuffer {
 std::vector<std::uint8_t> data_; std::size_t pos_{0};
public:
 explicit ByteBuffer(std::vector<std::uint8_t> d={}):data_(std::move(d)){}
 void write_u32(std::uint32_t v){for(unsigned i=0;i<4;++i)data_.push_back(static_cast<std::uint8_t>(v>>(8*i)));}
 std::optional<std::uint32_t> read_u32(){if(pos_>data_.size()||data_.size()-pos_<4)return std::nullopt;std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=static_cast<std::uint32_t>(data_[pos_++])<<(8*i);return v;}
 const std::vector<std::uint8_t>& data()const noexcept{return data_;}
 std::size_t position()const noexcept{return pos_;}
};
}