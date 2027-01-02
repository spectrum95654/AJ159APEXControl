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

ActionPresentation navPresentation(int page) {
    ActionPresentation a{};
    a.custom_glyph = navGlyphs[page];
    a.layout.position = ActionIconPosition::Left;
    a.layout.radius = 8;
    a.layout.icon_size = 16;
    a.layout.padding = 4;
    a.layout.gap = 6;
    a.selected = currentPage == page;
    return a;
}

}
