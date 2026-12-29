#pragma once
#include <cstddef>
#include <cstdint>
namespace supy {
struct SourceSpan {
    std::uint32_t source_id{0};
    std::size_t begin{0};
    std::size_t end{0};
    [[nodiscard]] constexpr bool valid() const noexcept { return begin <= end; }
    [[nodiscard]] constexpr std::size_t size() const noexcept { return valid() ? end - begin : 0; }
};
}
