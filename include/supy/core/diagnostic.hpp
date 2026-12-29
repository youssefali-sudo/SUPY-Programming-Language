#pragma once
#include "supy/core/source_span.hpp"
#include <string>
#include <utility>
#include <vector>
namespace supy {
enum class DiagnosticSeverity { Note, Warning, Error };
struct Diagnostic {
    DiagnosticSeverity severity{DiagnosticSeverity::Error};
    std::string code;
    std::string message;
    SourceSpan span{};
};
class DiagnosticBag {
public:
    void add(Diagnostic diagnostic);
    void error(std::string code, std::string message, SourceSpan span = {});
    void warning(std::string code, std::string message, SourceSpan span = {});
    [[nodiscard]] const std::vector<Diagnostic>& all() const noexcept;
    [[nodiscard]] bool has_errors() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
private:
    std::vector<Diagnostic> diagnostics_;
};
}
