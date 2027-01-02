#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

LRESULT CALLBACK recordProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto& s = *reinterpret_cast<RecordState*>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, recordProc, id);
        return DefSubclassProc(h, m, wp, lp);
    }
    if (m == WM_GETDLGCODE)
        return DLGC_WANTALLKEYS | DLGC_WANTCHARS;
    if (m == WM_KEYDOWN || m == WM_SYSKEYDOWN || m == WM_KEYUP || m == WM_SYSKEYUP) {
        recordEvent(h, s, recordHid(wp, lp), m == WM_KEYDOWN || m == WM_SYSKEYDOWN);
        return 0;
    }
    if (m == WM_CHAR || m == WM_SYSCHAR || m == WM_CONTEXTMENU)
        return 0;
    unsigned code = 0;
    bool down = false;
    switch (m) {
        case WM_LBUTTONDOWN:
            down = true;
            [[fallthrough]];
        case WM_LBUTTONUP:
            code = 0xF0;
            break;
        case WM_RBUTTONDOWN:
            down = true;
            [[fallthrough]];
        case WM_RBUTTONUP:
            code = 0xF1;
            break;
        case WM_MBUTTONDOWN:
            down = true;
            [[fallthrough]];
        case WM_MBUTTONUP:
            code = 0xF2;
            break;
        case WM_XBUTTONDOWN:
            down = true;
            [[fallthrough]];
        case WM_XBUTTONUP:
            code = GET_XBUTTON_WPARAM(wp) == XBUTTON1 ? 0xF3 : 0xF4;
            break;
    }
    if (code) {
        SetFocus(h);
        recordEvent(h, s, code, down);
        return m == WM_XBUTTONDOWN || m == WM_XBUTTONUP ? TRUE : 0;
    }
    return DefSubclassProc(h, m, wp, lp);
}

INT_PTR CALLBACK recordDialog(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<RecordState*>(GetWindowLongPtrW(w, DWLP_USER));
    if (m == WM_INITDIALOG) {
        s = reinterpret_cast<RecordState*>(lp);
        SetWindowLongPtrW(w, DWLP_USER, lp);
        styleEditorPage(w, false);
        auto h = GetDlgItem(w, IDC_RECORD_SURFACE);
        if (!SetWindowSubclass(h, recordProc, 1, reinterpret_cast<DWORD_PTR>(s))) {
            EndDialog(w, IDCANCEL);
            return TRUE;
        }
        set(w, IDC_RECORD_DELAY, L"100");
        SetWindowTextW(h, L"Graba aquí. Solo se capturan eventos de esta área.");
        SetFocus(h);
        return FALSE;
    }
    if (m == WM_CLOSE || (m == WM_COMMAND && LOWORD(wp) == IDCANCEL)) {
        EndDialog(w, IDCANCEL);
        return TRUE;
    }
    if (s && m == WM_COMMAND && LOWORD(wp) == IDOK) {
        for (auto code : s->held)
            s->draft.events.push_back({code, false, 0});
        s->held.clear();
        EndDialog(w, IDOK);
        return TRUE;
    }
    return FALSE;
}

}
