#include "MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT CALLBACK viewportProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_ERASEBKGND) {
        RECT r{};
        GetClientRect(w, &r);
        fill(reinterpret_cast<HDC>(wp), r, theme_for_window(w).background);
        return 1;
    }
    return DefWindowProcW(w, m, wp, lp);
}

LRESULT CALLBACK wnd(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    LRESULT frameResult = 0;
    if (window_frame_message(w, m, wp, lp, frameResult))
        return frameResult;
    if (m == gdi_engine_theme_changed()) {
        dark = wp != 0;
        header.set_dark(dark);
        header.invalidate_button(0);
        apply_window_frame(w, dark);
        static bool applying = false;
        if (!applying) {
            applying = true;
            set_window_palette(w, appTheme(dark));
            applying = false;
        }
        set_container_background(w, theme_for_window(w).background);
        pageScroll.set_theme(theme_for_window(w));
        RedrawWindow(w, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        return 0;
    }
    switch (m) {
        case WM_CREATE:
            return onCreate(w);
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                LiveLayoutScope scope;
                layout(w);
            }
            return 0;
        case WM_DPICHANGED: {
            const auto r = reinterpret_cast<RECT*>(lp);
            SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            layout(w);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto info = reinterpret_cast<MINMAXINFO*>(lp);
            const auto dpi = window_dpi(w);
            info->ptMinTrackSize.x = scale(660, dpi);
            info->ptMinTrackSize.y = scale(480, dpi);
            return 0;
        }
        case WM_NOTIFY: {
            const auto* n = reinterpret_cast<const NMHDR*>(lp);
            if (n && n->idFrom == ScrollId && n->code == GDI_ENGINE_SCROLL_CHANGED) {
                positionPage();
                return 0;
            }
            break;
        }
        case WM_MOUSEWHEEL:
            if (currentPage < 5 && pageScroll.wheel(GET_WHEEL_DELTA_WPARAM(wp))) {
                positionPage();
                return 0;
            }
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            return onPaint(w);
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORBTN: {
            auto t = theme_for_window(w);
            auto dc = reinterpret_cast<HDC>(wp);
            auto h = reinterpret_cast<HWND>(lp);
            auto bg = t.background;
            SetTextColor(dc, h && !IsWindowEnabled(h) ? t.muted : t.text);
            SetBkColor(dc, bg);
            SetDCBrushColor(dc, bg);
            return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
        }
        case WM_CLOSE:
            if (loading || tftBusy()) {
                MessageBeep(MB_ICONWARNING);
                return 0;
            }
            break;
        case WM_QUERYENDSESSION:
            return loading || tftBusy() ? FALSE : TRUE;
        case Startup:
            return onStartup(w);
        case StartupPhase:
            startupLabel = wp == 1 ? L"Comprobando inicio automático…" : L"Detectando dispositivo…";
            InvalidateRect(w, nullptr, FALSE);
            return 0;
        case StartupFinished:
            return onStartupFinished(w);
        case WM_DEVICECHANGE:
            if (wp == DBT_DEVICEARRIVAL || wp == DBT_DEVICEREMOVECOMPLETE ||
                wp == DBT_DEVNODES_CHANGED)
                PostMessageW(w, Refresh, 0, 0);
            break;
        case WM_ACTIVATE:
            break;
        case aj159apexcontrol::PageLayoutChanged:
            layout(w);
            return 0;
        case aj159apexcontrol::PageStatus:
            return onPageStatus(wp, lp);
        case aj159apexcontrol::PageChanged:
        case Refresh: {
            if (loading) {
                refreshAfterStartup = true;
                return 0;
            }
            MSG pending{};
            while (PeekMessageW(&pending, w, Refresh, Refresh, PM_REMOVE)) {}
            if (IsWindowEnabled(w))
                refreshDevices(w, true);
            return 0;
        }
        case WM_COMMAND:
            return onCommand(w, m, wp, lp);
        case WM_DESTROY:
            created = false;
            set_loading_animation(w, false);
            if (startupWorker.joinable())
                startupWorker.join();
            notice.close();
            for (auto& p : pages)
                aj159apexcontrol::destroyEditorPage(p);
            pageScroll.destroy();
            header.destroy();
            if (notifications)
                UnregisterDeviceNotification(notifications);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

}
