#include "PageInternal.hpp"

namespace aj159apexcontrol::page {

LRESULT CALLBACK popupHeaderProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id,
                                 DWORD_PTR data) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, popupHeaderProc, id);
        const auto result = DefSubclassProc(h, m, wp, lp);
        delete reinterpret_cast<PopupHeader*>(data);
        return result;
    }
    return DefSubclassProc(h, m, wp, lp);
}

void attachHeader(HWND w) {
    using namespace gdi_engine;
    const auto dpi = window_dpi(w);
    const int top = scale(header_height, dpi);
    auto* p = new PopupHeader;
    GetWindowTextW(w, p->title, 96);
    RECT client{};
    GetClientRect(w, &client);
    std::vector<HWND> children;
    for (auto c = GetWindow(w, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT))
        children.push_back(c);
    for (auto c : children) {
        RECT r{};
        GetWindowRect(c, &r);
        MapWindowPoints(nullptr, w, reinterpret_cast<POINT*>(&r), 2);
        SetWindowPos(c, nullptr, r.left, r.top + top, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    const auto style = (GetWindowLongPtrW(w, GWL_STYLE) & ~static_cast<LONG_PTR>(WS_CAPTION)) |
                       WS_POPUP | WS_SYSMENU | WS_CLIPCHILDREN;
    const auto ex = GetWindowLongPtrW(w, GWL_EXSTYLE) & ~static_cast<LONG_PTR>(WS_EX_DLGMODALFRAME);
    SetWindowLongPtrW(w, GWL_STYLE, style);
    SetWindowLongPtrW(w, GWL_EXSTYLE, ex);
    RECT outer{0, 0, client.right, client.bottom + top};
    AdjustWindowRectEx(&outer, static_cast<DWORD>(style), FALSE, static_cast<DWORD>(ex));
    SetWindowPos(w, nullptr, 0, 0, outer.right - outer.left, outer.bottom - outer.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    const auto bg = theme_for_window(w).background;
    const bool dark = GetRValue(bg) < 128;
    const HeaderButton close[] = {{0, L"Cerrar", HeaderCommand::Close}};
    if (!p->header.create(w, {p->title, L"", nullptr, dark, close, 1}) ||
        !SetWindowSubclass(w, popupHeaderProc, 0xA15A, reinterpret_cast<DWORD_PTR>(p))) {
        delete p;
        return;
    }
    p->header.place(client.right, dpi);
    apply_window_frame(w, dark);
}

}
