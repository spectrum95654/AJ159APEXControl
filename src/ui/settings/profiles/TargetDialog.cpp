#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR CALLBACK targetDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<TargetState*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        s = reinterpret_cast<TargetState*>(lp);
        SetWindowLongPtrW(w, DWLP_USER, lp);
        styleEditorPage(w, false);
        for (unsigned i = 0; i < 8; ++i)
            if (i != s->from)
                option(w, IDC_PROFILE_TARGET, L"Perfil " + std::to_wstring(i + 1), i);
        select(w, IDC_PROFILE_TARGET, 0);
        return TRUE;
    }
    if (msg == WM_CLOSE || (msg == WM_COMMAND && LOWORD(wp) == IDCANCEL)) {
        EndDialog(w, IDCANCEL);
        return TRUE;
    }
    if (s && msg == WM_COMMAND && LOWORD(wp) == IDOK) {
        s->to = optionValue(w, IDC_PROFILE_TARGET);
        EndDialog(w, IDOK);
        return TRUE;
    }
    return FALSE;
}

}
