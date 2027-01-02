#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

// Lista de las siete asignaciones, con el cambio pendiente de la fila elegida.
void refreshRows(HWND w, State& s) {
    bool dirty = false;
    for (unsigned i = 0; i < 7; ++i) {
        ButtonAction a{};
        std::copy_n(s.block.begin() + 4 * ApexButtonSlots[i], 4, a.begin());
        std::wstring text = std::wstring(buttonNames[i]) + L"  —  " +
                            (s.loaded ? actionLabel(a) : std::wstring(L"…"));
        if (s.loaded && i == s.selected)
            try {
                const auto d = draftAction(w, s);
                if (d != a) {
                    dirty = true;
                    text += L"  →  " + actionLabel(d) + L" (sin guardar)";
                }
            } catch (const std::exception&) {}
        SetDlgItemTextW(w, ButtonRow + i, text.c_str());
        buttonPresentation(w, ButtonRow + i, i == s.selected);
        EnableWindow(GetDlgItem(w, ButtonRow + i), s.loaded);
    }
    EnableWindow(GetDlgItem(w, IDC_APPLY), dirty);
    EnableWindow(GetDlgItem(w, ButtonUndo), s.loaded && s.undoRow >= 0);
}

}
