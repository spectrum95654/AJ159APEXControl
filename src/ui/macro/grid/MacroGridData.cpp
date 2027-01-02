#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

void macroEnabled(HWND w, MacroState& s, bool loaded) {
    s.loaded = loaded;
    for (int id : {IDC_MACRO_REPEAT,    IDC_MACRO_COPY_TEXT, IDC_MACRO_PASTE_TEXT, IDC_MACRO_UPDATE,
                   IDC_APPLY,           IDC_MACRO_LIST,      IDC_MACRO_CODE,       IDC_MACRO_DOWN,
                   IDC_MACRO_DELAY,     IDC_MACRO_ADD,       IDC_MACRO_REMOVE,     IDC_MACRO_UP,
                   IDC_MACRO_MOVE_DOWN, IDC_MACRO_SAVE,      IDC_MACRO_LOAD,       IDC_MACRO_CLEAR,
                   IDC_MACRO_RECORD,    IDC_MACRO_X,         IDC_MACRO_Y,          IDC_MACRO_ERASE,
                   IDC_MENU_MACRO_FILE, IDC_MENU_MACRO_CLIP})
        EnableWindow(GetDlgItem(w, id), loaded);
}

void macroGridText(void* context, int row, int col, wchar_t* b, int cap) noexcept {
    auto& s = *static_cast<MacroState*>(context);
    if (cap < 1)
        return;
    b[0] = 0;
    if (row < 0 || static_cast<size_t>(row) >= s.rows.size())
        return;
    const auto& e = s.rows[row];
    if (col == 0) {
        swprintf_s(b, cap, L"%d", row + 1);
        return;
    }
    --col;
    if (col == 0)
        swprintf_s(b, cap, L"%02X", e.code);
    else if (col == 1) {
        if (e.code == 0xF9)
            swprintf_s(b, cap, L"X %d / Y %d", e.dx, e.dy);
        else
            lstrcpynW(b, e.down ? L"Pulsar" : L"Liberar", cap);
    } else
        swprintf_s(b, cap, L"%u", e.delay);
}

void macroRows(HWND w, const MacroDraft& d) {
    auto* s = reinterpret_cast<MacroState*>(GetWindowLongPtrW(w, DWLP_USER));
    if (!s)
        return;
    s->rows = d.events;
    auto grid = GetDlgItem(w, IDC_MACRO_LIST);
    gdi_engine::grid_set_rows(grid, static_cast<int>(s->rows.size()));
    InvalidateRect(grid, nullptr, FALSE);
}

}
