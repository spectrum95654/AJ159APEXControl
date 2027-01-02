#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

std::wstring themePath() noexcept {
    try {
        const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", nullptr, 0);
        if (!size)
            return {};
        std::wstring env(size, L'\0');
        const auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", env.data(), size);
        if (!n || n >= size)
            return {};
        env.resize(n);
        std::error_code ec;
        auto dir = std::filesystem::path(env) / L"GDIEngineApps" / L"AjazzControl";
        std::filesystem::create_directories(dir, ec);
        if (ec)
            return {};
        return (dir / L"settings.ini").wstring();
    } catch (...) {
        return {};
    }
}

void themeIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void*) {
    draw_list_glyph(dc, dark ? ListGlyph::Sun : ListGlyph::Moon, r, ink, paper);
}

void infoIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void*) {
    draw_list_glyph(dc, ListGlyph::Info, r, ink, paper);
}

namespace {
template <Glyph G> void navIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper) {
    draw_ui_glyph(dc, (r.left + r.right) / 2, (r.top + r.bottom) / 2, r.bottom - r.top, G, ink,
                  paper);
}

// El control segmentado solo avisa al cambiar; un clic en la página activa debe recargarla.
LRESULT CALLBACK navProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    const int before = segmented_selection(h);
    const auto result = DefSubclassProc(h, m, wp, lp);
    if (m == WM_LBUTTONUP && segmented_selection(h) == before) {
        RECT r{};
        GetClientRect(h, &r);
        const POINT p{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        if (PtInRect(&r, p) && p.y * 5 / r.bottom == before)
            PostMessageW(GetParent(h), WM_COMMAND,
                         MAKEWPARAM(NavBase, GDI_ENGINE_SEGMENT_CHANGED),
                         reinterpret_cast<LPARAM>(h));
    }
    return result;
}
}

bool createNavigation(HWND w) {
    const wchar_t* labels[5]{};
    for (int i = 0; i < 5; ++i)
        labels[i] = navNames[navOrder[i]];
    auto h = create_navigation(w, NavBase, labels, 5, 0);
    if (!h)
        return false;
    const PopupIconPainter icons[] = {navIcon<Glyph::Mouse>, navIcon<Glyph::Report>,
                                      navIcon<Glyph::Monitor>, navIcon<Glyph::Gauge>,
                                      navIcon<Glyph::Wrench>};
    for (int i = 0; i < 5; ++i)
        set_segment_icon(h, i, icons[i]);
    if (uiFont)
        SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont), FALSE);
    return SetWindowSubclass(h, navProc, 1, 0) != FALSE;
}

void selectNavigation(HWND w) {
    for (int i = 0; i < 5; ++i)
        if (navOrder[i] == currentPage)
            set_segmented_selection(GetDlgItem(w, NavBase), i);
}

}
