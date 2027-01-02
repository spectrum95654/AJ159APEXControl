#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

LRESULT CALLBACK canvasProc(HWND control, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id,
                            DWORD_PTR ref) {
    auto& s = *reinterpret_cast<TftState*>(ref);
    HWND w = GetParent(control);
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(control, canvasProc, id);
        return DefSubclassProc(control, msg, wp, lp);
    }
    if (msg == WM_CAPTURECHANGED) {
        s.drawing = false;
        s.tool = 0;
        return DefSubclassProc(control, msg, wp, lp);
    }
    if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MOUSEMOVE ||
        msg == WM_LBUTTONUP || msg == WM_RBUTTONUP) {
        if (s.busy || s.frames.empty())
            return DefSubclassProc(control, msg, wp, lp);
        RECT r{};
        GetClientRect(control, &r);
        const int n = (std::min)(r.right - r.left, r.bottom - r.top);
        if (n <= 0)
            return 0;
        const int x = std::clamp(GET_X_LPARAM(lp) * 128 / n, 0, 127),
                  y = std::clamp(GET_Y_LPARAM(lp) * 128 / n, 0, 127);
        if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) {
            if (s.drawing)
                return 0;
            try {
                s.playing = false;
                KillTimer(w, 1);
                s.drawing = true;
                s.erase = msg == WM_RBUTTONDOWN || s.eraserSelected;
                s.lastX = x;
                s.lastY = y;
                s.startX = x;
                s.startY = y;
                if (!s.tool || s.erase) {
                    s.tool = 0;
                    rememberFrame(s);
                }
                SetCapture(control);
            } catch (...) {
                s.drawing = false;
                return 0;
            }
        }
        if (s.drawing) {
            const bool finish = msg == WM_LBUTTONUP || msg == WM_RBUTTONUP;
            if (!s.tool) {
                const int ax = s.lastX, ay = s.lastY;
                paintLine(s, x, y);
                RECT dirty{(std::min)(ax, x) * n / 128, (std::min)(ay, y) * n / 128,
                           ((std::max)(ax, x) + 1) * n / 128 + 1,
                           ((std::max)(ay, y) + 1) * n / 128 + 1};
                InvalidateRect(control, &dirty, FALSE);
            } else {
                s.region = {static_cast<unsigned>((std::min)(s.startX, x)),
                            static_cast<unsigned>((std::min)(s.startY, y)),
                            static_cast<unsigned>((std::max)(s.startX, x) + 1),
                            static_cast<unsigned>((std::max)(s.startY, y) + 1)};
                s.regionValid = true;
                if (finish) {
                    try {
                        if (s.tool == 1) {
                            rememberFrame(s);
                            auto& f = s.frames[s.index];
                            for (unsigned yy = s.region.top; yy < s.region.bottom; ++yy)
                                for (unsigned xx = s.region.left; xx < s.region.right; ++xx)
                                    if (xx == s.region.left || xx + 1 == s.region.right ||
                                        yy == s.region.top || yy + 1 == s.region.bottom) {
                                        const auto k = 3 * (yy * 128 + xx);
                                        f[k] = GetRValue(s.color);
                                        f[k + 1] = GetGValue(s.color);
                                        f[k + 2] = GetBValue(s.color);
                                    }
                        } else if (s.tool == 2) {
                            rememberFrame(s);
                            auto& f = s.frames[s.index];
                            const auto old = f;
                            const unsigned rw = s.region.right - s.region.left,
                                           rh = s.region.bottom - s.region.top;
                            for (unsigned yy = 0; yy < 128; ++yy)
                                for (unsigned xx = 0; xx < 128; ++xx) {
                                    const auto src = 3 * ((s.region.top + yy * rh / 128) * 128 +
                                                          s.region.left + xx * rw / 128);
                                    std::copy_n(old.begin() + src, 3,
                                                f.begin() + 3 * (yy * 128 + xx));
                                }
                            s.regionValid = false;
                        }
                    } catch (const std::exception& e) {
                        error(w, e);
                    }
                    s.tool = 0;
                }
            }
            if (s.tool || finish || s.regionValid)
                preview(w, s);
            if (finish) {
                s.drawing = false;
                ReleaseCapture();
                tftEnabled(w, s);
            }
        }

        return 0;
    }
    return DefSubclassProc(control, msg, wp, lp);
}

}
