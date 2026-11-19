#pragma once
#include <string>

namespace minorb {

// موقعیت یک نقطه در کد منبع (خط و ستون از ۱ شروع می‌شوند)
struct SourceLocation {
    std::string file;
    int line = 1;
    int column = 1;
};

}  // namespace minorb
