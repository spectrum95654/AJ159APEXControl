#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

int thumbRows(HWND w) {
    RECT r{};
    GetClientRect(GetDlgItem(w, IDC_TFT_THUMBS), &r);
    const int height = MulDiv(r.bottom, 96, gdi_engine::window_dpi(w));
    return (std::max)(1, (height + 6) / 72);
}

void updateThumbScroll(HWND w, TftState& s, bool reveal) {
    if (!s.thumbScroll.hwnd())
        return;
    const auto dpi = gdi_engine::window_dpi(w);
    auto p = [dpi](int n) {
        return gdi_engine::scale(n, dpi);
    };
    const int visible = thumbRows(w);
    auto count = static_cast<int>((s.frames.size() + ThumbColumns - 1) / ThumbColumns);
    s.thumbScroll.set_range(count, visible, 1);
    if (reveal && !s.frames.empty()) {
        int row = static_cast<int>(s.index) / ThumbColumns, first = s.thumbScroll.position();
        if (row < first)
            s.thumbScroll.set_position(row);
        else if (row >= first + visible)
            s.thumbScroll.set_position(row - visible + 1);
    }
    RECT bounds{};
    GetWindowRect(GetDlgItem(w, IDC_TFT_THUMBS), &bounds);
    MapWindowPoints(nullptr, w, reinterpret_cast<POINT*>(&bounds), 2);
    s.thumbScroll.place(p(606), bounds.top, bounds.bottom - bounds.top, dpi);
    InvalidateRect(GetDlgItem(w, IDC_TFT_THUMBS), nullptr, FALSE);
}

void preview(HWND w, TftState& s) {
    InvalidateRect(GetDlgItem(w, IDC_TFT_PREVIEW), nullptr, FALSE);
    updateThumbScroll(w, s);
    auto value = s.frames.empty() ? L"Sin imagen"
                                  : L"Fotograma " + std::to_wstring(s.index + 1) + L" / " +
                                        std::to_wstring(s.frames.size());
    if (text(w, IDC_TFT_FRAME) != value)
        set(w, IDC_TFT_FRAME, value);
}

}
