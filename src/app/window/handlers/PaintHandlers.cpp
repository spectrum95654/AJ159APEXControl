#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT onPaint(HWND w) {
    PaintScope ps(w);
    if (ps.dc()) {
        auto t = theme_for_window(w);
        paint_region(ps.dc(), ps.dirty(), [&](HDC dc) {
            fill(dc, ps.dirty(), t.background);
            if (loading) {
                auto b = loadingRing(w);
                auto dpi = window_dpi(w);
                LoadingStyle st{};
                paint_loading_indicator(dc, b, dpi, t.accent, t.background, t.border, st,
                                        loading_phase(GetTickCount64(), st));
                RECT text{};
                GetClientRect(w, &text);
                text.top = b.bottom + scale(12, dpi);
                text.bottom = text.top + scale(24, dpi);
                DrawContext c(dc, dpi, t);
                c.text(text, startupLabel, uiFont, t.text,
                       DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            }
        });
    }
    return 0;
}

}
