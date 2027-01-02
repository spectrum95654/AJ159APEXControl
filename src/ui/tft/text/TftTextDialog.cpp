#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR CALLBACK tftTextDialog(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_INITDIALOG) {
        styleEditorPage(w, false);
        SetWindowLongPtrW(w, DWLP_USER, lp);
        SendDlgItemMessageW(w, IDC_TFT_TEXT_VALUE, EM_SETLIMITTEXT, 48, 0);
        return TRUE;
    }
    if (m == WM_CLOSE || (m == WM_COMMAND && LOWORD(wp) == IDCANCEL)) {
        EndDialog(w, IDCANCEL);
        return TRUE;
    }
    if (m == WM_COMMAND && LOWORD(wp) == IDOK) {
        auto* out = reinterpret_cast<std::wstring*>(GetWindowLongPtrW(w, DWLP_USER));
        *out = text(w, IDC_TFT_TEXT_VALUE);
        EndDialog(w, IDOK);
        return TRUE;
    }
    return FALSE;
}

}
