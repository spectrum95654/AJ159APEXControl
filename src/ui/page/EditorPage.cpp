#include "PageInternal.hpp"

namespace aj159apexcontrol {
using namespace page;

void styleEditorPage(HWND page, bool embedded) {
    SetWindowSubclass(page, pageTheme, 0xA159, 0);
    if (!(GetWindowLongPtrW(page, GWL_STYLE) & WS_CHILD))
        if (auto owner = GetWindow(page, GW_OWNER))
            gdi_engine::set_window_palette(page, gdi_engine::theme_for_window(owner));
    std::vector<HWND> children;
    for (auto h = GetWindow(page, GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
        children.push_back(h);
    for (auto h : children) {
        wchar_t cls[64]{};
        GetClassNameW(h, cls, 64);
        const auto st = GetWindowLongPtrW(h, GWL_STYLE);
        if (lstrcmpiW(cls, L"Static") == 0 &&
            ((st & SS_TYPEMASK) == SS_LEFT || (st & SS_TYPEMASK) == SS_CENTER ||
             (st & SS_TYPEMASK) == SS_RIGHT))
            SetWindowLongPtrW(h, GWL_STYLE, st | SS_CENTERIMAGE);
        replaceControl(page, h, cls);
    }
    if (!(GetWindowLongPtrW(page, GWL_STYLE) & WS_CHILD))
        attachHeader(page);
    if (embedded) {
        layoutEditorPage(page);
        ShowWindow(GetDlgItem(page, IDCANCEL), SW_HIDE);
        EnableWindow(GetDlgItem(page, IDCANCEL), FALSE);
    }
}

void editorActionMenu(HWND page, int anchor, std::initializer_list<int> ids) {
    std::vector<std::wstring> labels;
    std::vector<gdi_engine::PopupItem> items;
    labels.reserve(ids.size());
    items.reserve(ids.size());
    for (auto id : ids) {
        auto h = GetDlgItem(page, id);
        if (!h)
            continue;
        wchar_t label[128]{};
        GetWindowTextW(h, label, 128);
        labels.emplace_back(label);
        items.push_back(
            {static_cast<unsigned>(id), labels.back().c_str(), IsWindowEnabled(h) != FALSE});
    }
    if (items.empty())
        return;
    const auto id = gdi_engine::popup_menu(GetDlgItem(page, anchor), items.data(),
                                           static_cast<int>(items.size()));
    if (id && IsWindow(page) && IsWindowVisible(page) && IsWindowEnabled(GetDlgItem(page, id)))
        PostMessageW(page, WM_COMMAND, MAKEWPARAM(id, BN_CLICKED), 0);
}

void destroyEditorPage(EditorPage& page) {
    if (page.window && IsWindow(page.window))
        DestroyWindow(page.window);
    page.window = nullptr;
    page.state.reset();
}

}
