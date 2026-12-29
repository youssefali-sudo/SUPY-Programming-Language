#include "supy/core/diagnostic.hpp"
#include <algorithm>
#include <utility>
namespace supy {
void DiagnosticBag::add(Diagnostic diagnostic) { diagnostics_.push_back(std::move(diagnostic)); }
void DiagnosticBag::error(std::string code, std::string message, SourceSpan span) {
    add({DiagnosticSeverity::Error, std::move(code), std::move(message), span});
}
void DiagnosticBag::warning(std::string code, std::string message, SourceSpan span) {
    add({DiagnosticSeverity::Warning, std::move(code), std::move(message), span});
}
const std::vector<Diagnostic>& DiagnosticBag::all() const noexcept { return diagnostics_; }
bool DiagnosticBag::has_errors() const noexcept {
    return std::any_of(diagnostics_.begin(), diagnostics_.end(), [](const Diagnostic& d) {
        return d.severity == DiagnosticSeverity::Error;
    });
}
std::size_t DiagnosticBag::size() const noexcept { return diagnostics_.size(); }
}
