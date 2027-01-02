#pragma once
#include <windows.h>
#include <string>

namespace aj159apexcontrol {
inline std::wstring widen(const char* s) {
    const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, nullptr, 0);
    if (n > 0) {
        std::wstring result(static_cast<std::size_t>(n), L'\0');
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, result.data(), n)) {
            result.pop_back();
            return result;
        }
    }
    // Fallback for third-party errors not encoded in UTF-8.
    std::wstring result;
    while (*s)
        result += static_cast<unsigned char>(*s++);
    return result;
}

inline std::string utf8(const std::wstring& s) {
    if (s.empty())
        return {};
    const auto size = static_cast<int>(s.size());
    const int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), size, nullptr, 0, nullptr, nullptr);
    if (n <= 0)
        return {};
    std::string result(static_cast<std::size_t>(n), '\0');
    if (!WideCharToMultiByte(CP_UTF8, 0, s.data(), size, result.data(), n, nullptr, nullptr))
        return {};
    return result;
}
}
