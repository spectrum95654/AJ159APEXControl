#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR CALLBACK buttonDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<State*>(GetWindowLongPtrW(w, DWLP_USER));
    if (s && s->loaded && msg == WM_COMMAND && HIWORD(wp) == BN_CLICKED &&
        LOWORD(wp) >= ButtonRow && LOWORD(wp) < ButtonRow + 7) {
        s->selected = LOWORD(wp) - ButtonRow;
        buttonPopulate(w, *s);
        refreshRows(w, *s);
        return TRUE;
    }
    const auto result = buttonDialogCore(w, msg, wp, lp);
    s = reinterpret_cast<State*>(GetWindowLongPtrW(w, DWLP_USER));
    if (s && (msg == WM_INITDIALOG || msg == WM_COMMAND || msg == CapturedKey))
        refreshRows(w, *s);
    return result;
}

}
