#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

HWND control(HWND parent, LPCWSTR type, LPCWSTR text, DWORD style, int x, int y, int w, int h,
             int id, DWORD ex) {
    HWND c = nullptr;
    if (lstrcmpiW(type, L"BUTTON") == 0 && id > 0) {
        ActionPresentation a{};
        a.show_icon = false;
        a.layout.radius = 6;
        if (id == Apply) {
            a.glyph = Action::Apply;
            a.role = ActionRole::Primary;
        }
        c = create_action_button(parent, id, text, a);
    } else if (lstrcmpiW(type, L"COMBOBOX") == 0)
        c = create_rounded_dropdown(parent, id, theme_for_window(parent), WS_VISIBLE | WS_TABSTOP);
    else
        c = CreateWindowExW(ex, type, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                            GetModuleHandleW(nullptr), nullptr);
    if (c) {
        place(c, x, y, w, h);
        if (uiFont)
            SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont), FALSE);
    }
    return c;
}

void invalidateMousePages() {
    for (unsigned i = 0; i < 4; ++i)
        aj159apexcontrol::destroyEditorPage(pages[i]);
}

void showControl(HWND w, int id, bool visible) {
    if (auto h = GetDlgItem(w, id))
        ShowWindow(h, visible ? SW_SHOW : SW_HIDE);
}

}
