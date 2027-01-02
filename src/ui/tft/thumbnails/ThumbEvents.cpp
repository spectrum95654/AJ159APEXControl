#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

LRESULT CALLBACK thumbsProc(HWND control, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id,
                            DWORD_PTR ref) {
    auto& s = *reinterpret_cast<TftState*>(ref);
    auto w = GetParent(control);
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(control, thumbsProc, id);
        return DefSubclassProc(control, msg, wp, lp);
    }
    if (msg == WM_MOUSEWHEEL) {
        s.thumbScroll.wheel(GET_WHEEL_DELTA_WPARAM(wp));
        InvalidateRect(control, nullptr, FALSE);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN && !s.busy) {
        POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        const auto dpi = gdi_engine::window_dpi(control);
        const int visibleCount = ThumbColumns * thumbRows(w);
        for (int i = 0; i < visibleCount; ++i) {
            auto bounds = thumbBounds(dpi, i);
            if (!PtInRect(&bounds, pt))
                continue;
            const auto frameIndex =
                static_cast<unsigned>(s.thumbScroll.position() * ThumbColumns + i);
            if (frameIndex < s.frames.size()) {
                s.playing = false;
                KillTimer(w, 1);
                s.index = frameIndex;
                resetHistory(s);
                preview(w, s);
                tftEnabled(w, s);
            }
            break;
        }
        return 0;
    }
    return DefSubclassProc(control, msg, wp, lp);
}

}
