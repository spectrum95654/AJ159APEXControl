#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

LRESULT CALLBACK captureProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, captureProc, id);
        return DefSubclassProc(h, m, wp, lp);
    }
    if (m == WM_GETDLGCODE) {
        const auto* msg = reinterpret_cast<const MSG*>(lp);
        if (msg && msg->wParam != VK_TAB)
            return DLGC_WANTALLKEYS;
    }
    if (m == WM_KEYDOWN || m == WM_SYSKEYDOWN) {
        if (wp == VK_TAB)
            return DefSubclassProc(h, m, wp, lp);
        const auto k = vkHid(static_cast<unsigned>(wp));
        if (k) {
            unsigned mods = 0;
            for (unsigned i = 0; i < 4; ++i) {
                const int vks[] = {VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN};
                if ((GetKeyState(vks[i]) & 0x8000) || (i == 3 && (GetKeyState(VK_RWIN) & 0x8000)))
                    mods |= 1u << i;
            }
            SendMessageW(GetParent(h), CapturedKey, k, mods);
        }
        return 0;
    }
    if (m == WM_CHAR || m == WM_SYSCHAR)
        return 0;
    return DefSubclassProc(h, m, wp, lp);
}

}
