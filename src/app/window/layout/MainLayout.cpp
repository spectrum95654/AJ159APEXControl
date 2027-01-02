#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

void layout(HWND w) {
    if (!created)
        return;
    RECT r{};
    GetClientRect(w, &r);
    const auto dpi = window_dpi(w);
    auto px = [dpi](int n) {
        return scale(n, dpi);
    };
    const int W = r.right, H = r.bottom, margin = px(10);
    auto pos = [&](int id, int x, int y, int a, int b) {
        if (auto h = GetDlgItem(w, id))
            place(h, x, y, a, b);
    };
    header.place(W, dpi);
    if (brandWindow)
        place(brandWindow, px(header_margin), (px(header_height) - px(header_icon_size)) / 2,
              px(header_icon_size), px(header_icon_size));
    if (metricsWindow) {
        const int left = px(174), right = W - px(96);
        place(metricsWindow, left, 0, std::max(1, right - left), px(header_height));
    }
    if (loading) {
        for (int i = 0; i < 5; ++i)
            showControl(w, NavBase + i, false);
        for (int id :
             {TransportLabel, ModeBox, RefreshButton, RateLabel, Rate, Apply, ProfileBox, PageHint})
            showControl(w, id, false);
        for (auto h : {connection, batteryLabel, dpiLabel, lodLabel, viewport})
            ShowWindow(h, SW_HIDE);
        pageScroll.set_range(0, 1);
        if (loading_animation_active(w))
            set_loading_animation(w, true, loadingRing(w));
        InvalidateRect(w, nullptr, FALSE);
        return;
    }
    for (int i = 0; i < 5; ++i)
        showControl(w, NavBase + i, true);
    const int top = px(header_height) + px(4);
    for (int id : {TransportLabel, ModeBox, RefreshButton})
        showControl(w, id, false);
    for (auto h : {connection, batteryLabel, dpiLabel, lodLabel})
        ShowWindow(h, SW_HIDE);
    // Menú lateral por grupos; el contenido ocupa el resto de la ventana.
    if (!GetDlgItem(w, DeviceGroup)) {
        control(w, L"STATIC", L"Dispositivo", SS_LEFT, 0, 0, 1, 1, DeviceGroup);
        control(w, L"STATIC", L"Rendimiento", SS_LEFT, 0, 0, 1, 1, PerformanceGroup);
    }
    const int navW = px(SidebarWidth), navH = px(34), gap = px(4);
    int navY = top + px(4);
    auto group = [&](int label, std::initializer_list<int> items) {
        pos(label, margin + px(4), navY, navW - px(4), px(20));
        showControl(w, label, true);
        navY += px(22);
        for (int page : items) {
            pos(NavBase + page, margin, navY, navW, navH);
            navY += navH + gap;
        }
        navY += px(10);
    };
    group(DeviceGroup, {0, 3, 4});
    group(PerformanceGroup, {1, 2});
    const int left = margin + navW + px(8), content = W - left - margin;
    const int y = top;
    const bool general = currentPage == 2, rate = active && aj159apexcontrol::supportsRate(*active);
    const bool showProfile = currentPage <= 2 && active && pages[currentPage].window;
    showControl(w, ProfileBox, showProfile);
    for (int id : {RateLabel, Rate})
        showControl(w, id, general && rate && pages[2].window);
    showControl(w, Apply, false);
    const int bottom = H - px(6);
    const int area = std::max(px(40), bottom - y);
    const bool editor =
        currentPage < 5 && pages[currentPage].window && IsWindowEnabled(pages[currentPage].window);
    ShowWindow(viewport, editor ? SW_SHOW : SW_HIDE);
    ShowWindow(pageHint, !editor ? SW_SHOW : SW_HIDE);
    place(pageHint, left, y, content, px(38));
    if (editor) {
        if (currentPage >= 1)
            aj159apexcontrol::layoutEditorPage(pages[currentPage].window, MulDiv(area, 96, dpi));
        RECT pr{};
        GetWindowRect(pages[currentPage].window, &pr);
        const int ph = pr.bottom - pr.top;
        pageScroll.set_range(ph, area, px(28));
        const int scrollW = pageScroll.visible() ? px(16) : 0;
        place(viewport, left, y, content - scrollW, area);
        pageScroll.place(W - margin - px(14), y, area, dpi);
        positionPage();
        const int pageLeft = left + (std::max)(0, (content - scrollW - px(620)) / 2);
        if (showProfile)
            SetWindowPos(profileBox, HWND_TOP, pageLeft + px(512), y, px(108), px(24),
                         SWP_NOACTIVATE);
        if (general && rate) {
            SetWindowPos(GetDlgItem(w, RateLabel), HWND_TOP, pageLeft + px(12), y + px(64), px(132),
                         px(24), SWP_NOACTIVATE);
            SetWindowPos(combo, HWND_TOP, pageLeft + px(150), y + px(64), px(138), px(24),
                         SWP_NOACTIVATE);
        }
    } else {
        pageScroll.set_range(0, 1);
    }
    InvalidateRect(w, nullptr, FALSE);
    // Borra restos de controles recién ocultados (p. ej. el selector de perfil).
    if (editor)
        RedrawWindow(viewport, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

}
