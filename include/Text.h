#pragma once
#include <string>

namespace aj159apexcontrol {
inline std::wstring widen(const char* s) {
    std::wstring result;
    while (*s) result += static_cast<unsigned char>(*s++);
    return result;
}
}
