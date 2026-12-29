#include "supy/source/source_text.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>
namespace supy {
SourceText::SourceText(std::uint32_t id, std::string name, std::string text)
    : id_(id), name_(std::move(name)), text_(std::move(text)), line_starts_{0} {
    for (std::size_t i = 0; i < text_.size(); ++i) {
        if (text_[i] == '\\n') line_starts_.push_back(i + 1);
    }
}
std::uint32_t SourceText::id() const noexcept { return id_; }
const std::string& SourceText::name() const noexcept { return name_; }
std::string_view SourceText::text() const noexcept { return text_; }
std::string_view SourceText::slice(SourceSpan span) const {
    if (span.source_id != id_ || !span.valid() || span.end > text_.size())
        throw std::out_of_range("source span is outside this source");
    return std::string_view(text_).substr(span.begin, span.size());
}
SourceLocation SourceText::locate(std::size_t offset) const {
    if (offset > text_.size()) throw std::out_of_range("source offset is out of range");
    const auto it = std::upper_bound(line_starts_.begin(), line_starts_.end(), offset);
    const auto index = static_cast<std::size_t>(it - line_starts_.begin() - 1);
    return {index + 1, offset - line_starts_[index] + 1};
}
std::size_t SourceText::line_count() const noexcept { return line_starts_.size(); }
}
