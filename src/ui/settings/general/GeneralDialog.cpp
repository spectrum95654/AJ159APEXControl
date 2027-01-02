#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR CALLBACK generalDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<State*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        return onGeneralInit(w, lp);
    }
    if (msg == WM_CLOSE) {
        return TRUE;
    }
    if (!s)
        return FALSE;
    if (msg == WM_HSCROLL) {
        return onGeneralSlider(w, s, wp, lp);
    }
    if (msg != WM_COMMAND)
        return FALSE;
    const int id = LOWORD(wp);
    if (id == IDCANCEL) {
        return TRUE;
    }
    if (s->loaded &&
        ((HIWORD(wp) == CBN_SELCHANGE &&
          (id == IDC_GEN_LOD || id == IDC_GEN_SLEEP_BT || id == IDC_GEN_SLEEP_RF)) ||
         (HIWORD(wp) == BN_CLICKED && (id == IDC_GEN_RIPPLE || id == IDC_GEN_STRAIGHT)) ||
         (HIWORD(wp) == EN_KILLFOCUS && (id == IDC_GEN_DOUBLE || id == IDC_GEN_BTNWHEEL)))) {
        SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
        return TRUE;
    }
    if (id == IDC_MENU_PROFILE && s->loaded) {
        editorActionMenu(
            w, id,
            {IDC_PROFILE_EXPORT_ONE, IDC_PROFILE_IMPORT_ONE, IDC_GEN_EXPORT, IDC_GEN_IMPORT});
        return TRUE;
    }
    if (id == IDC_MENU_BACKUP && s->loaded) {
        editorActionMenu(w, id, {IDC_PROFILE_BACKUP, IDC_PROFILE_RESTORE});
        return TRUE;
    }
    if (id == IDC_PROFILE_EXPORT_ONE || id == IDC_PROFILE_IMPORT_ONE) {
        return exportOrImportProfile(w, s, id);
    }
    if (id == IDC_PROFILE_BACKUP || id == IDC_PROFILE_RESTORE || id == IDC_PROFILE_COPY) {
        return backupRestoreOrCopy(w, s, id);
    }
    if (id == IDC_GEN_EXPORT || id == IDC_GEN_IMPORT) {
        return exportOrImportParameters(w, s, id);
    }
    if (id == IDC_RESET_PARAMETERS) {
        return resetGeneralParameters(w, s);
    }
    if (id != IDC_READ && id != IDC_APPLY)
        return FALSE;
    if (id == IDC_APPLY && !s->loaded)
        return TRUE;
    return readOrApplyGeneral(w, s, id);
}

}
