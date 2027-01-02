#include "PageInternal.hpp"

namespace aj159apexcontrol::page {

ActionPresentation presentation(int id) {
    ActionPresentation a{};
    a.show_icon = false;
    a.layout.radius = 6;
    if (id == IDC_APPLY) {
        a.glyph = Action::Apply;
        a.role = ActionRole::Primary;
    }
    if (id == IDC_READ) {
        a.glyph = Action::Refresh;
    }
    if (id == IDC_RESET_BUTTON || id == IDC_RESET_DPI || id == IDC_RESET_PARAMETERS) {
        a.glyph = Action::Restore;
    }
    if (id == IDC_FACTORY_RESET || id == IDC_RESET_DPI || id == IDC_RESET_PARAMETERS) {
        a.glyph = Action::Restore;
        a.role = ActionRole::Danger;
        a.show_icon = true;
        a.show_text = false;
        a.icon_color = RGB(209, 52, 56);
        a.layout.icon_size = 14;
        a.layout.padding = 2;
    }
    if (id == IDC_MENU_PROFILE || id == IDC_MENU_BACKUP || id == IDC_MENU_TFT_FILE ||
        id == IDC_MENU_MACRO_FILE || id == IDC_MENU_MACRO_CLIP) {
        a.show_icon = true;
        a.custom_glyph = Glyph::ArrowDown;
        a.layout.position = ActionIconPosition::Right;
        a.layout.icon_size = 12;
        a.layout.gap = 4;
    }
    if (id == IDC_MACRO_RECORD) {
        a.custom_glyph = Glyph::Record;
        a.show_icon = true;
        a.icon_color = RGB(209, 52, 56);
        a.layout.icon_size = 14;
    }
    if (id == IDC_COUNTDOWN_APPLY) {
        a.glyph = Action::Apply;
        a.role = ActionRole::Primary;
    }
    if (id == IDC_MACRO_ERASE || id == IDC_TFT_CLEAR_DEVICE) {
        a.glyph = Action::Delete;
        a.role = ActionRole::Danger;
    }
    auto icon = [&](Glyph g) {
        a.show_icon = true;
        a.show_text = false;
        a.custom_glyph = g;
        a.layout.icon_size = 14;
        a.layout.padding = 2;
    };
    switch (id) {
        case IDC_MACRO_ADD:
            icon(Glyph::Add);
            break;
        case IDC_MACRO_UPDATE:
            icon(Glyph::Edit);
            break;
        case IDC_MACRO_REMOVE:
            icon(Glyph::Remove);
            break;
        case IDC_MACRO_UP:
            icon(Glyph::ArrowUp);
            break;
        case IDC_MACRO_MOVE_DOWN:
            icon(Glyph::ArrowDown);
            break;
        case IDC_MACRO_CLEAR:
            icon(Glyph::Eraser);
            break;
        case IDC_MACRO_ERASE:
            icon(Glyph::Delete);
            a.icon_color = RGB(209, 52, 56);
            break;
        case IDC_MENU_MACRO_FILE:
            icon(Glyph::FolderOpen);
            a.painter = menuIcon<Glyph::FolderOpen>;
            a.layout.icon_size = 22;
            break;
        case IDC_MENU_MACRO_CLIP:
            icon(Glyph::Copy);
            a.painter = menuIcon<Glyph::Copy>;
            a.layout.icon_size = 22;
            break;
        case IDC_MENU_TFT_FILE:
            icon(Glyph::FolderOpen);
            break;
        case IDC_PROFILE_COPY:
            a.show_icon = true;
            a.custom_glyph = Glyph::Copy;
            a.layout.icon_size = 14;
            break;
        case IDC_TFT_CLEAR_DEVICE:
            a.show_icon = true;
            a.show_text = true;
            a.custom_glyph = Glyph::Delete;
            a.layout.icon_size = 14;
            break;
        case IDC_TFT_PARTIAL:
            a.show_icon = true;
            a.custom_glyph = Glyph::Selection;
            a.layout.icon_size = 14;
            break;
        case IDC_TFT_NEW:
            icon(Glyph::FileAdd);
            break;
        case IDC_TFT_PEN:
            icon(Glyph::Brush);
            break;
        case IDC_TFT_ERASER:
            icon(Glyph::Eraser);
            break;
        case IDC_TFT_RECT:
            icon(Glyph::Rectangle);
            break;
        case IDC_TFT_TEXT:
            icon(Glyph::Text);
            break;
        case IDC_TFT_CROP:
            icon(Glyph::Crop);
            break;
        case IDC_TFT_COLOR:
            icon(Glyph::Palette);
            break;
        case IDC_TFT_UNDO:
            icon(Glyph::Undo);
            break;
        case IDC_TFT_REDO:
            icon(Glyph::Redo);
            break;
        case IDC_TFT_ROTATE:
            icon(Glyph::RotateRight);
            break;
        case IDC_TFT_FLIP:
            icon(Glyph::FlipHorizontal);
            break;
        case IDC_TFT_CLEAR_LOCAL:
            icon(Glyph::Delete);
            break;
        case IDC_TFT_APPEND:
            icon(Glyph::Add);
            break;
        case IDC_TFT_DUP:
            icon(Glyph::Copy);
            break;
        case IDC_TFT_REMOVE:
            icon(Glyph::Remove);
            break;
        case IDC_TFT_LEFT:
        case IDC_TFT_PREV:
            icon(Glyph::ChevronLeft);
            break;
        case IDC_TFT_RIGHT:
        case IDC_TFT_NEXT:
            icon(Glyph::ChevronRight);
            break;
        case IDC_TFT_PLAY:
            icon(Glyph::Play);
            break;
        default:
            break;
    }
    return a;
}

void replaceControl(HWND page, HWND old, const wchar_t* cls) {
    const int id = GetDlgCtrlID(old);
    if (id <= 0)
        return;
    const auto style = static_cast<DWORD>(GetWindowLongPtrW(old, GWL_STYLE));
    const bool button = lstrcmpiW(cls, L"Button") == 0, combo = lstrcmpiW(cls, L"ComboBox") == 0,
               slider = lstrcmpiW(cls, TRACKBAR_CLASSW) == 0;
    const bool toggle =
        button && (id == IDC_GEN_RIPPLE || id == IDC_GEN_STRAIGHT || id == IDC_GEN_POWER);
    const bool radio = button && id >= IDC_DPI_ACTIVE_BASE && id < IDC_DPI_ACTIVE_BASE + 8;
    if (button && !toggle && !radio) {
        const auto kind = style & BS_TYPEMASK;
        if (kind == BS_AUTOCHECKBOX || kind == BS_AUTO3STATE || kind == BS_CHECKBOX ||
            kind == BS_3STATE) {
            rounded_checkbox::attach(old);
            return;
        }
        if (kind != BS_PUSHBUTTON && kind != BS_DEFPUSHBUTTON)
            return;
    }
    if (!button && !combo && !slider) {
        if (lstrcmpiW(cls, L"Edit") == 0 && !(style & ES_MULTILINE))
            style_input(old);
        return;
    }
    RECT r{};
    GetWindowRect(old, &r);
    MapWindowPoints(nullptr, page, reinterpret_cast<POINT*>(&r), 2);
    const auto font = SendMessageW(old, WM_GETFONT, 0, 0);
    wchar_t text[512]{};
    GetWindowTextW(old, text, 512);
    SetWindowLongPtrW(old, GWLP_ID, 0);
    HWND next = nullptr;
    if (toggle)
        next = create_toggle(page, id, text, false);
    else if (radio)
        next = create_radio(page, id, text, id == IDC_DPI_ACTIVE_BASE, false);
    else if (button) {
        auto a = presentation(id);
        if (id == IDC_APPLY && GetDlgItem(page, IDC_TFT_PREVIEW)) {
            a.show_icon = true;
            a.custom_glyph = Glyph::Monitor;
            a.layout.icon_size = 14;
        }
        next = create_action_button(page, id, text, a);
    }
    if (combo)
        next = create_rounded_dropdown(
            page, id, theme_for_window(page),
            style & (WS_VISIBLE | WS_TABSTOP | WS_DISABLED | WS_GROUP | CBS_SORT));
    if (slider)
        next = create_slider(page, id, 1, 255, 1);
    if (!next) {
        SetWindowLongPtrW(old, GWLP_ID, id);
        return;
    }
    if (font)
        SendMessageW(next, WM_SETFONT, font, FALSE);
    const int height = combo ? scale(dropdown_anchor_height, window_dpi(page)) : r.bottom - r.top;
    SetWindowPos(next, old, r.left, r.top, r.right - r.left, height, SWP_NOACTIVATE);
    EnableWindow(next, (style & WS_DISABLED) == 0);
    ShowWindow(next, (style & WS_VISIBLE) ? SW_SHOW : SW_HIDE);
    DestroyWindow(old);
}

}
