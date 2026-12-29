#pragma once
#include "supy/core/source_span.hpp"
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
namespace supy {
struct SourceLocation { std::size_t line{1}; std::size_t column{1}; };
class SourceText {
public:
    SourceText(std::uint32_t id, std::string name, std::string text);
    [[nodiscard]] std::uint32_t id() const noexcept;
    [[nodiscard]] const std::string& name() const noexcept;
    [[nodiscard]] std::string_view text() const noexcept;
    [[nodiscard]] std::string_view slice(SourceSpan span) const;
    [[nodiscard]] SourceLocation locate(std::size_t byte_offset) const;
    [[nodiscard]] std::size_t line_count() const noexcept;
private:
    std::uint32_t id_;
    std::string name_;
    std::string text_;
    std::vector<std::size_t> line_starts_;
};
}
