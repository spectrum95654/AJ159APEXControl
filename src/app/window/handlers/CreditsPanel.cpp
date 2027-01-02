#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT showCredits() {
    PopupPanelConfig cfg{};
    cfg.title = L"Créditos";
    cfg.width = 374;
    cfg.height = 114;
    cfg.initialize = [](HWND panel, RECT b, unsigned dpi, void*) noexcept {
        ActionPresentation a{};
        a.glyph = Action::Close;
        a.show_icon = true;
        a.show_text = false;
        a.layout.radius = 6;
        a.layout.icon_size = 12;
        a.layout.padding = 2;
        auto close = create_action_button(panel, 301, L"Cerrar", a);
        if (!close)
            return false;
        place(close, b.right - scale(24, dpi), b.top, scale(24, dpi), scale(24, dpi));
        return true;
    };
    cfg.message = [](HWND panel, UINT m, WPARAM wp, LPARAM, LRESULT& result, void*) noexcept {
        if (m == WM_COMMAND && LOWORD(wp) == 301) {
            PostMessageW(panel, WM_CLOSE, 0, 0);
            result = 0;
            return true;
        }
        return false;
    };
    cfg.paint = [](HDC dc, RECT b, unsigned dpi, const Theme& t, void*) noexcept {
        auto px = [dpi](int n) {
            return scale(n, dpi);
        };
        GdiOwner<HFONT> f(create_font(dpi)), small(create_font(dpi, 11)),
            slogan(create_font(dpi, 13));
        DrawContext c(dc, dpi, t);
        c.text({b.left + px(5), b.top, b.right - px(30), b.top + px(24)},
               L"AjazzControl v" AJ_VERSION_WIDE L" x64", f.get(), t.text);
        draw_ui_glyph(dc, b.left + px(36), b.top + px(66), px(58), Glyph::Crosshair, t.text,
                      t.surface);
        const wchar_t* lines[] = {
            L"Control integral. Eficiencia nativa.", L"Desarrollado por Abel Elias Ledo Amachi",
            L"C++ nativo · Win32 · x64 · GDIEngine", L"a.ledo.amachi@gmail.com",
            L"Proyecto independiente, no afiliado a AJAZZ."};
        for (int i = 0; i < 5; ++i) {
            const int y = b.top + px(26 + 15 * i);
            c.text({b.left + px(72), y, b.right - px(2), y + px(15)}, lines[i],
                   i == 0   ? slogan.get()
                   : i == 4 ? small.get()
                            : f.get(),
                   i == 0   ? t.accent
                   : i == 4 ? t.muted
                            : t.text,
                   DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
    };
    show_popup_panel(header.button(1), cfg);
    return 0;
}

}
