#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

std::wstring macroClipboardRead(HWND w) {
    if (!OpenClipboard(w))
        throw std::runtime_error("Portapapeles ocupado.");
    ClipboardClose close;
    auto h = GetClipboardData(CF_UNICODETEXT);
    if (!h || GlobalSize(h) > 65536)
        throw std::runtime_error("Texto de macro ausente o demasiado largo.");
    auto b = static_cast<const wchar_t*>(GlobalLock(h));
    if (!b)
        throw std::runtime_error("No se leyó el portapapeles.");
    const auto max = GlobalSize(h) / sizeof(wchar_t);
    size_t n = 0;
    while (n < max && b[n])
        ++n;
    std::wstring result;
    try {
        if (n == max)
            throw std::runtime_error("Texto sin terminador.");
        result.assign(b, n);
    } catch (...) {
        GlobalUnlock(h);
        throw;
    }
    GlobalUnlock(h);
    return result;
}

void macroClipboardWrite(HWND w, const std::wstring& value) {
    if (!OpenClipboard(w))
        throw std::runtime_error("Portapapeles ocupado.");
    ClipboardClose close;
    auto h = GlobalAlloc(GMEM_MOVEABLE, (value.size() + 1) * sizeof(wchar_t));
    if (!h)
        throw std::runtime_error("Sin memoria.");
    auto b = static_cast<wchar_t*>(GlobalLock(h));
    if (!b) {
        GlobalFree(h);
        throw std::runtime_error("No se pudo copiar.");
    }
    std::copy(value.c_str(), value.c_str() + value.size() + 1, b);
    GlobalUnlock(h);
    if (!EmptyClipboard() || !SetClipboardData(CF_UNICODETEXT, h)) {
        GlobalFree(h);
        throw std::runtime_error("No se pudo copiar.");
    }
}

}
