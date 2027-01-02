#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void drawTftFrame(TftState& s, HDC dc, RECT b, const TftRgb& rgb) {
    if (!s.previewDib.ensure_rect(dc, 128, 128))
        return;
    GdiFlush();
    auto* bits = s.previewDib.bits();
    for (size_t i = 0; i < 128 * 128; ++i)
        bits[i] = (std::uint32_t(rgb[3 * i]) << 16) | (std::uint32_t(rgb[3 * i + 1]) << 8) |
                  rgb[3 * i + 2];
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchBlt(dc, b.left, b.top, b.right - b.left, b.bottom - b.top, s.previewDib.dc(), 0, 0, 128,
               128, SRCCOPY);
}

RECT thumbBounds(unsigned dpi, int index) {
    const int x = gdi_engine::scale((index % ThumbColumns) * 84, dpi),
              y = gdi_engine::scale((index / ThumbColumns) * 72, dpi);
    return {x, y, x + gdi_engine::scale(78, dpi), y + gdi_engine::scale(66, dpi)};
}

void drawThumbnails(HWND control, HDC dc, RECT b, TftState& s) {
    using namespace gdi_engine;
    auto t = theme_for_window(control);
    auto dpi = window_dpi(control);
    auto px = [dpi](int n) {
        return scale(n, dpi);
    };
    fill(dc, b, t.background);
    auto font = reinterpret_cast<HFONT>(SendMessageW(control, WM_GETFONT, 0, 0));
    DrawContext c(dc, dpi, t);
    for (int i = 0, n = ThumbColumns * thumbRows(GetParent(control)); i < n; ++i) {
        const auto index = static_cast<unsigned>(s.thumbScroll.position() * ThumbColumns + i);
        if (index >= s.frames.size())
            break;
        auto r = thumbBounds(dpi, i);
        const bool active = index == s.index;
        rounded(dc, r, px(6), active ? t.selected : t.surface, active ? t.accent : t.border);
        RECT img{r.left + px(15), r.top + px(3), r.left + px(63), r.top + px(51)};
        drawTftFrame(s, dc, img, s.frames[index]);
        wchar_t label[8]{};
        swprintf_s(label, L"%u", index + 1);
        c.text({r.left, r.top + px(51), r.right, r.bottom}, label, font, t.text,
               DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    }
}

}
