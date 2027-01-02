#include "PageInternal.hpp"

namespace aj159apexcontrol::page {

void paintCards(HWND h, HDC dc) {
    using namespace gdi_engine;
    const auto dpi = window_dpi(h);
    const auto t = theme_for_window(h);
    RECT r{};
    GetClientRect(h, &r);
    const int H = MulDiv(r.bottom, 96, dpi);
    auto card = [&](int x, int y, int right, int bottom) {
        rounded(dc, RECT{scale(x, dpi), scale(y, dpi), scale(right, dpi), scale(bottom, dpi)},
                scale(16, dpi), t.background, t.border);
    };
    if (GetDlgItem(h, IDC_GEN_DEBOUNCE)) {
        const int g = (std::clamp)((H - 328) / 5, 0, 14);
        card(0, 30, 620, 186 + 3 * g);
        card(0, 194 + 4 * g, 620, 258 + 4 * g);
        card(0, 266 + 5 * g, 620, 328 + 5 * g);
    } else if (GetDlgItem(h, IDC_MACRO_LIST))
        card(0, 0, 620, 74);
    else if (GetDlgItem(h, IDC_TFT_PREVIEW)) {
        card(0, 0, 620, 42);
        card(266, 48, 620, H - 32);
    }
}

LRESULT CALLBACK pageTheme(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, pageTheme, id);
        return DefSubclassProc(h, msg, wp, lp);
    }
    if (msg == WM_DRAWITEM && wp >= 630 && wp <= 632) {
        auto d = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if (d) {
            fill(d->hDC, d->rcItem, theme_for_window(h).border);
            return TRUE;
        }
    }
    if (msg == WM_ERASEBKGND) {
        RECT r{};
        GetClientRect(h, &r);
        fill(reinterpret_cast<HDC>(wp), r, theme_for_window(h).background);
        paintCards(h, reinterpret_cast<HDC>(wp));
        return 1;
    }
    if (msg == WM_DPICHANGED_AFTERPARENT) {
        layoutEditorPage(h);
        PostMessageW(GetAncestor(h, GA_ROOT), PageLayoutChanged, 0, 0);
    }
    if (msg == gdi_engine_theme_changed()) {
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        return 0;
    }
    if (msg == WM_CTLCOLORDLG || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT ||
        msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORBTN) {
        const auto t = theme_for_window(h);
        auto dc = reinterpret_cast<HDC>(wp);
        auto child = reinterpret_cast<HWND>(lp);
        const auto bg =
            (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX) ? t.surface : t.background;
        SetBkColor(dc, bg);
        SetTextColor(dc, child && !IsWindowEnabled(child) ? t.muted : t.text);
        SetDCBrushColor(dc, bg);
        const int cid = child ? GetDlgCtrlID(child) : 0;
        if (cid == IDC_GROUP_SENSOR || cid == IDC_GROUP_POWER || cid == IDC_GROUP_PROFILES ||
            cid == IDC_GROUP_TFT_FRAMES)
            SetTextColor(dc, t.accent);
        return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
    }
    return DefSubclassProc(h, msg, wp, lp);
}

}
