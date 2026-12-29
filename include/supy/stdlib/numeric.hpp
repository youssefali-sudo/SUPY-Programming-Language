#pragma once
#include <charconv>
#include <cstdint>
#include <string_view>
#include <system_error>
#include <optional>
namespace supy::stdlib::numeric {
inline std::optional<std::int64_t> parse_i64(std::string_view s) noexcept {if(s.empty())return std::nullopt;std::int64_t v{};auto r=std::from_chars(s.data(),s.data()+s.size(),v);if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size())return std::nullopt;return v;}
}