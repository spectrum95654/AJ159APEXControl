#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR CALLBACK dpiDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<State*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        return onDpiInit(w, lp);
    }
    if (msg == WM_CLOSE) {
        return TRUE;
    }
    if (s && (msg == WM_DESTROY || (msg == WM_SHOWWINDOW && !wp)))
        s->picker.close();
    if (s && msg == WM_WINDOWPOSCHANGED && s->picker.hwnd())
        s->picker.reposition();
    if (s && s->loaded && msg == WM_HSCROLL) {
        const auto id = GetDlgCtrlID(reinterpret_cast<HWND>(lp));
        const bool commit = LOWORD(wp) != TB_THUMBTRACK;
        if (id == IDC_DPI_LIMIT) {
            return changeDpiLimit(w, s, id, commit);
        }
        if (id >= IDC_DPI_X_BASE && id < IDC_DPI_X_BASE + 8) {
            set(w, IDC_DPI_Y_BASE + id - IDC_DPI_X_BASE,
                std::to_wstring(50 * gdi_engine::slider_value(GetDlgItem(w, id))));
            if (commit)
                SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
            return TRUE;
        }
    }
    if (msg != WM_COMMAND || !s)
        return FALSE;
    const int id = LOWORD(wp);
    if (id == IDCANCEL) {
        return TRUE;
    }
    if (HIWORD(wp) != BN_CLICKED)
        return FALSE;
    if (id == IDC_READ) {
        return readDpi(w, s);
    }
    if (!s->loaded)
        return FALSE;
    if (id >= IDC_DPI_ENABLED_BASE && id < IDC_DPI_ENABLED_BASE + 8) {
        return toggleDpiLevel(w, id);
    }
    if (id >= IDC_DPI_ACTIVE_BASE && id < IDC_DPI_ACTIVE_BASE + 8) {
        return selectDpiLevel(w, id);
    }
    if (id >= IDC_DPI_RGB_BASE && id < IDC_DPI_RGB_BASE + 8) {
        try {
            chooseDpiColor(w, *s, static_cast<unsigned>(id - IDC_DPI_RGB_BASE));
        } catch (const std::exception& e) {
            set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
        }
        return TRUE;
    }
    if (id == IDC_RESET_DPI) {
        return resetDpiLevels(w, s);
    }
    if (id != IDC_APPLY)
        return FALSE;
    return applyDpiLevels(w, s);
}

}
