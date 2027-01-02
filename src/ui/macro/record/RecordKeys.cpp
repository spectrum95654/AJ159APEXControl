#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

unsigned recordHid(WPARAM key, LPARAM flags) {
    const auto v = static_cast<unsigned>(key);
    const bool extended = (flags & (1L << 24)) != 0;
    // La grabación distingue los modificadores y el Enter numérico; el resto es común.
    switch (v) {
        case VK_SHIFT:
            return MapVirtualKeyW((static_cast<unsigned>(flags) >> 16) & 255, MAPVK_VSC_TO_VK_EX) ==
                           VK_RSHIFT
                       ? 0xE5
                       : 0xE1;
        case VK_CONTROL:
            return extended ? 0xE4 : 0xE0;
        case VK_MENU:
            return extended ? 0xE6 : 0xE2;
        case VK_LWIN:
            return 0xE3;
        case VK_RWIN:
            return 0xE7;
        case VK_RETURN:
            return extended ? 0x58 : 0x28;
    }
    return vkHid(v);
}

void recordEvent(HWND control, RecordState& s, unsigned code, bool down) {
    if (!code || s.full || down == (s.held.count(code) != 0))
        return;
    const auto now = GetTickCount64();
    auto d = s.draft;
    auto held = s.held;
    if (!d.events.empty()) {
        const auto parent = GetParent(control);
        unsigned ms = static_cast<unsigned>((std::min)(65535ull, now - s.last));
        if (IsDlgButtonChecked(parent, IDC_RECORD_FIXED) == BST_CHECKED) {
            try {
                ms = number(text(parent, IDC_RECORD_DELAY), 65535);
            } catch (...) {
                SetWindowTextW(control, L"Retardo fijo inválido. Corrígelo.");
                return;
            }
        }
        d.events.back().delay = ms;
    }
    d.events.push_back({code, down, 0});
    if (down)
        held.insert(code);
    else
        held.erase(code);
    // Reserve enough room for releases, so a full buffer cannot leave keys held.
    auto test = d;
    for (auto k : held)
        test.events.push_back({k, false, 0});
    try {
        encodeMacro(test);
        s.draft = std::move(d);
        s.held = std::move(held);
        s.last = now;
        SetWindowTextW(control, (L"Eventos: " + std::to_wstring(s.draft.events.size()) +
                                 L" | pulsados: " + std::to_wstring(s.held.size()))
                                    .c_str());
    } catch (const std::exception&) {
        s.full = true;
        SetWindowTextW(control, L"Capacidad alcanzada. Guarda para completar liberaciones.");
    }
}

}
