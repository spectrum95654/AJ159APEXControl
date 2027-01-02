#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

unsigned recordHid(WPARAM key, LPARAM flags) {
    const auto v = static_cast<unsigned>(key);
    if (v >= 'A' && v <= 'Z')
        return v - 'A' + 4;
    if (v >= '1' && v <= '9')
        return v - '1' + 30;
    if (v == '0')
        return 39;
    if (v >= VK_F1 && v <= VK_F12)
        return v - VK_F1 + 0x3A;
    if (v >= VK_F13 && v <= VK_F24)
        return v - VK_F13 + 0x68;
    if (v >= VK_NUMPAD1 && v <= VK_NUMPAD9)
        return 0x59 + v - VK_NUMPAD1;
    switch (v) {
        case VK_SHIFT:
            return MapVirtualKeyW((static_cast<unsigned>(flags) >> 16) & 255, MAPVK_VSC_TO_VK_EX) ==
                           VK_RSHIFT
                       ? 0xE5
                       : 0xE1;
        case VK_CONTROL:
            return flags & (1L << 24) ? 0xE4 : 0xE0;
        case VK_MENU:
            return flags & (1L << 24) ? 0xE6 : 0xE2;
        case VK_LWIN:
            return 0xE3;
        case VK_RWIN:
            return 0xE7;
        case VK_RETURN:
            return flags & (1L << 24) ? 0x58 : 0x28;
        case VK_ESCAPE:
            return 0x29;
        case VK_BACK:
            return 0x2A;
        case VK_TAB:
            return 0x2B;
        case VK_SPACE:
            return 0x2C;
        case VK_LEFT:
            return 0x50;
        case VK_RIGHT:
            return 0x4F;
        case VK_UP:
            return 0x52;
        case VK_DOWN:
            return 0x51;
        case VK_DELETE:
            return 0x4C;
        case VK_HOME:
            return 0x4A;
        case VK_END:
            return 0x4D;
        case VK_INSERT:
            return 0x49;
        case VK_PRIOR:
            return 0x4B;
        case VK_NEXT:
            return 0x4E;
        case VK_NUMPAD0:
            return 0x62;
        case VK_DECIMAL:
            return 0x63;
        case VK_ADD:
            return 0x57;
        case VK_SUBTRACT:
            return 0x56;
        case VK_MULTIPLY:
            return 0x55;
        case VK_DIVIDE:
            return 0x54;
        case VK_CAPITAL:
            return 0x39;
        case VK_OEM_MINUS:
            return 0x2D;
        case VK_OEM_PLUS:
            return 0x2E;
        case VK_OEM_4:
            return 0x2F;
        case VK_OEM_6:
            return 0x30;
        case VK_OEM_5:
            return 0x31;
        case VK_OEM_1:
            return 0x33;
        case VK_OEM_7:
            return 0x34;
        case VK_OEM_3:
            return 0x35;
        case VK_OEM_COMMA:
            return 0x36;
        case VK_OEM_PERIOD:
            return 0x37;
        case VK_OEM_2:
            return 0x38;
        case VK_OEM_102:
            return 0x64;
    }
    return 0;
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
