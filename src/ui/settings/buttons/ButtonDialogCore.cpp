#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR CALLBACK buttonDialogCore(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<State*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        return onButtonInit(w, lp);
    }
    if (!s)
        return FALSE;
    if (msg == WM_CLOSE)
        return TRUE;
    if (msg == WM_DPICHANGED_AFTERPARENT) {
        buttonLayout(w, *s);
        return TRUE;
    }
    if (msg == WM_DRAWITEM && wp == IDC_BUTTON_MOUSE) {
        drawMouse(*reinterpret_cast<const DRAWITEMSTRUCT*>(lp), s->selected);
        return TRUE;
    }
    if (msg == WM_NOTIFY) {
        const auto* n = reinterpret_cast<const NMHDR*>(lp);
        if (n && n->idFrom == IDC_BUTTON_MATRIX && n->code == GDI_ENGINE_GRID_SELECTION &&
            s->loaded) {
            const auto row = reinterpret_cast<const GridNotification*>(lp)->row;
            if (row >= 0 && row < 7) {
                s->selected = static_cast<unsigned>(row);
                buttonPopulate(w, *s);
            }
            return TRUE;
        }
        return FALSE;
    }
    if (msg == WM_HSCROLL && reinterpret_cast<HWND>(lp) == GetDlgItem(w, IDC_COUNTDOWN_SECONDS)) {
        s->countdown =
            static_cast<unsigned>(gdi_engine::slider_value(GetDlgItem(w, IDC_COUNTDOWN_SECONDS)));
        set(w, IDC_COUNTDOWN_VALUE, std::to_wstring(s->countdown) + L" s");
        return TRUE;
    }
    if (msg == CapturedKey && s->loaded && s->category == 1) {
        return onKeyCaptured(w, wp, lp);
    }
    if (msg != WM_COMMAND || HIWORD(wp) != BN_CLICKED)
        return FALSE;
    const int id = LOWORD(wp);
    if (id == IDCANCEL)
        return TRUE;
    if (id == IDC_FACTORY_RESET) {
        PostMessageW(GetAncestor(w, GA_ROOT), WM_COMMAND, MAKEWPARAM(IDC_FACTORY_RESET, BN_CLICKED),
                     0);
        return TRUE;
    }
    if (s->loaded && id >= IDC_BUTTON_DOT_BASE && id < IDC_BUTTON_DOT_BASE + 7) {
        s->selected = id - IDC_BUTTON_DOT_BASE;
        buttonPopulate(w, *s);
        return TRUE;
    }
    if (s->loaded && id >= IDC_BUTTON_CATEGORY_BASE && id < IDC_BUTTON_CATEGORY_BASE + 9) {
        categoryPopulate(w, *s, id - IDC_BUTTON_CATEGORY_BASE);
        return TRUE;
    }
    if (id == IDC_COUNTDOWN_APPLY && s->loaded && s->mode != Mode::Bluetooth && s->category == 7) {
        return applyCountdown(w, s);
    }
    if (id != IDC_READ && id != IDC_APPLY && id != IDC_RESET_BUTTON && id != IDC_BUTTON_DISABLE &&
        id != ButtonUndo)
        return FALSE;
    if (id != IDC_READ && !s->loaded)
        return TRUE;
    return runButtonCommand(w, s, id);
}

}
