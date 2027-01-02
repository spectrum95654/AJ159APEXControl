#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

bool createMacroGrid(HWND w, MacroState& s) {
    auto old = GetDlgItem(w, IDC_MACRO_LIST);
    RECT r{};
    GetWindowRect(old, &r);
    MapWindowPoints(nullptr, w, reinterpret_cast<POINT*>(&r), 2);
    const auto font = SendMessageW(old, WM_GETFONT, 0, 0);
    DestroyWindow(old);
    const gdi_engine::GridColumn cols[] = {
        {L"N.º", 48}, {L"Código HID", 118}, {L"Evento", 284}, {L"Retardo (ms)", 170}};
    auto h = gdi_engine::create_grid(w, IDC_MACRO_LIST, cols, 4, 0, macroGridText, &s);
    if (!h)
        return false;
    gdi_engine::GridStyle st{};
    st.row_height = 22;
    st.header_height = 22;
    st.stretch_last = true;
    st.cell_selection = true;
    st.center_values = true;
    gdi_engine::grid_set_style(h, st);
    gdi_engine::grid_set_editor(h, macroGridEdit);
    gdi_engine::grid_set_edit_spec(h, macroGridSpec, gdi_engine::popup_choose_option);
    if (font)
        SendMessageW(h, WM_SETFONT, font, FALSE);
    SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(h, SW_SHOW);
    return true;
}

}
