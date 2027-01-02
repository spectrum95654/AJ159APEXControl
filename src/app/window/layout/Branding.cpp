#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

RECT loadingRing(HWND w) {
    RECT r{};
    GetClientRect(w, &r);
    auto n = scale(34, window_dpi(w));
    const int x = (r.right - n) / 2, y = (r.bottom - n) / 2 - scale(15, window_dpi(w));
    return {x, y, x + n, y + n};
}

LRESULT CALLBACK brandProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, brandProc, id);
        return DefSubclassProc(h, m, wp, lp);
    }
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == gdi_engine_theme_changed()) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_PAINT) {
        PaintScope ps(h);
        paint_frame(h, ps.dc(), [&](HDC dc) {
            RECT b{};
            GetClientRect(h, &b);
            auto t = theme_for_window(h);
            fill(dc, b, t.background);
            draw_ui_glyph(dc, b.right / 2, b.bottom / 2, (std::min)(b.right, b.bottom),
                          Glyph::Crosshair, t.text, t.background);
        });
        return 0;
    }
    return DefSubclassProc(h, m, wp, lp);
}

}
