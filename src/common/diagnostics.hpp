#pragma once
#include <iostream>
#include <string>
#include <vector>

#include "source_location.hpp"

namespace minorb {

enum class Severity { Error, Warning };

struct Diagnostic {
    Severity severity;
    SourceLocation loc;
    std::string message;
};

// جمع‌آوری مشترک خطاهای لغوی و نحوی
class Diagnostics {
public:
    void error(const SourceLocation& loc, const std::string& msg) {
        items_.push_back({Severity::Error, loc, msg});
    }
    bool hasErrors() const {
        for (const auto& d : items_)
            if (d.severity == Severity::Error) return true;
        return false;
    }
    const std::vector<Diagnostic>& items() const { return items_; }
    void print(std::ostream& os) const {
        for (const auto& d : items_) {
            os << d.loc.file << ":" << d.loc.line << ":" << d.loc.column
               << ": " << (d.severity == Severity::Error ? "error" : "warning")
               << ": " << d.message << "\n";
        }
    }

private:
    std::vector<Diagnostic> items_;
};

}  // namespace minorb
