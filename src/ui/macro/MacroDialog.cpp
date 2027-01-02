#include "MacroInternal.hpp"

namespace aj159apexcontrol::macro {

INT_PTR CALLBACK macroDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<MacroState*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        return onMacroInit(w, lp);
    }
    if (!s)
        return FALSE;
    if (msg == WM_CLOSE)
        return TRUE;
    if (msg == WM_NOTIFY) {
        auto n = reinterpret_cast<const NMHDR*>(lp);
        if (n && n->idFrom == IDC_MACRO_LIST && n->code == gdi_engine::GDI_ENGINE_GRID_SELECTION &&
            s->loaded) {
            return TRUE;
        }
        return FALSE;
    }
    if (msg != WM_COMMAND)
        return FALSE;
    const int id = LOWORD(wp);
    if (id == IDCANCEL)
        return TRUE;
    if (id == IDC_MACRO_SLOT && HIWORD(wp) == CBN_SELCHANGE) {
        macroEnabled(w, *s, false);
        set(w, IDC_MACRO_REPEAT, L"");
        macroRows(w, MacroDraft{});
        SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_READ, BN_CLICKED), 0);
        return TRUE;
    }
    try {
        if (id == IDC_MENU_MACRO_FILE && s->loaded) {
            editorActionMenu(w, id, {IDC_MACRO_LOAD, IDC_MACRO_SAVE});
            return TRUE;
        }
        if (id == IDC_MENU_MACRO_CLIP && s->loaded) {
            editorActionMenu(w, id, {IDC_MACRO_COPY_TEXT, IDC_MACRO_PASTE_TEXT});
            return TRUE;
        }
        if (id == IDC_MACRO_RECORD && s->loaded) {
            return recordMacro(w);
        }
        if (id == IDC_MACRO_ERASE && s->loaded) {
            return eraseMacroSlot(w, s);
        }
        if (id == IDC_MACRO_CLEAR && s->loaded) {
            macroRows(w, MacroDraft{});
            set(w, IDC_RESULT, L"Borrador local vacío; no se borró el slot del mouse.");
            return TRUE;
        }
        if (s->loaded && id == IDC_MACRO_COPY_TEXT) {
            macroClipboardWrite(w, macroText(draftMacro(w)));
            set(w, IDC_RESULT, L"Eventos copiados en formato HID down/up ms.");
            return TRUE;
        }
        if (s->loaded && id == IDC_MACRO_PASTE_TEXT) {
            auto d = parseMacroText(w, macroClipboardRead(w));
            encodeMacro(d);
            macroRows(w, d);
            set(w, IDC_RESULT, L"Eventos pegados en el borrador local.");
            return TRUE;
        }
        if (s->loaded && (id == IDC_MACRO_ADD || id == IDC_MACRO_UPDATE || id == IDC_MACRO_REMOVE ||
                          id == IDC_MACRO_UP || id == IDC_MACRO_MOVE_DOWN || id == IDC_MACRO_SAVE ||
                          id == IDC_MACRO_LOAD)) {
            return editMacroEvents(w, id);
        }
        if (id == IDC_READ) {
            return readMacroSlot(w, s);
        }
        if (id == IDC_APPLY && s->loaded) {
            return applyMacroSlot(w, s);
        }
    } catch (const std::exception& e) {
        error(w, e);
        return TRUE;
    }
    return FALSE;
}

}
