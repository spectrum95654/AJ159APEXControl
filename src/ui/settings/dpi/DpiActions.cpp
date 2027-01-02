#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR onDpiInit(HWND w, LPARAM lp) {
    styleEditorPage(w);
    auto* s = reinterpret_cast<State*>(lp);
    SetWindowLongPtrW(w, DWLP_USER, lp);
    auto path = dpiSettingsPath();
    s->limitIndex =
        path.empty() ? 1 : std::min(3u, GetPrivateProfileIntW(L"UI", L"DpiLimit", 1, path.c_str()));
    s->dpiPage = w;
    dpiEnabled(w, *s, false);
    set(w, IDC_CONTEXT, L"Leyendo dispositivo...");
    PostMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_READ, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR readDpi(HWND w, State* s) {
    try {
        dpiEnabled(w, *s, false);
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        const auto d3 = p.readBlock();
        s->profile = d3[8];
        s->block = p.readProbe(Probe::Dpi, s->profile);
        if (s->block[0] != 0xD4 || s->block[1] != s->profile ||
            s->block == probeRequest(Probe::Dpi, s->profile) || p.readBlock()[8] != s->profile)
            throw std::runtime_error("D4 inválido o perfil cambiado.");
        set(w, IDC_CONTEXT, editorContext(s->mode, d3));
        dpiPopulate(w, *s);
        set(w, IDC_RESULT, L"");
    } catch (const std::exception& e) {
        dpiEnabled(w, *s, false);
        set(w, IDC_CONTEXT, L"Sin lectura válida.");
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
    }
    return TRUE;
}

INT_PTR changeDpiLimit(HWND w, State* s, int id, bool commit) {
    const auto k = static_cast<unsigned>(gdi_engine::slider_value(GetDlgItem(w, id)));
    if (k > 3)
        return TRUE;
    set(w, IDC_DPI_LIMIT_VALUE, std::to_wstring(dpiLimits[k]));
    if (!commit)
        return TRUE;
    unsigned largest = 0;
    for (auto& row : s->dpi)
        largest = std::max({largest, row.x, row.y});
    if (dpiLimits[k] < largest) {
        if (uiMessage(
                GetAncestor(w, GA_ROOTOWNER),
                L"Hay niveles guardados por encima del límite. ¿Reducir únicamente los valores que lo superan?",
                L"Límite DPI", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
            dpiRange(w, *s);
            return TRUE;
        }
        try {
            auto values = s->dpi;
            for (auto& row : values) {
                row.x = std::min(row.x, dpiLimits[k]);
                row.y = std::min(row.y, dpiLimits[k]);
            }
            const auto active = static_cast<unsigned>(s->block[2]);
            WaitCursor cursor;
            OperationLock lock;
            Hid h(s->mode);
            Protocol p(h);
            Block verified{};
            p.applyDpiTable(s->block, values, active, &verified);
            s->block = verified;
            s->limitIndex = k;
            dpiPopulate(w, *s);
            PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
        } catch (const std::exception& e) {
            dpiRange(w, *s);
            dpiEnabled(w, *s, false);
            set(w, IDC_RESULT, L"ERROR: " + widen(e.what()) + L". Pulsa nuevamente la pestaña.");
        }
        return TRUE;
    }
    s->limitIndex = k;
    saveDpiLimit(*s);
    dpiRange(w, *s);
    return TRUE;
}

INT_PTR toggleDpiLevel(HWND w, int id) {
    const auto i = static_cast<unsigned>(id - IDC_DPI_ENABLED_BASE);
    if (!checked(w, id) && checked(w, IDC_DPI_ACTIVE_BASE + i)) {
        unsigned j = 0;
        for (; j < 8; ++j)
            if (j != i && checked(w, IDC_DPI_ENABLED_BASE + j))
                break;
        if (j == 8) {
            CheckDlgButton(w, id, BST_CHECKED);
            return TRUE;
        }
        CheckDlgButton(w, IDC_DPI_ACTIVE_BASE + i, BST_UNCHECKED);
        CheckDlgButton(w, IDC_DPI_ACTIVE_BASE + j, BST_CHECKED);
    }
    dpiRowEnabled(w, i, true);
    SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR selectDpiLevel(HWND w, int id) {
    // Radio selection; apply through the verified protocol path.
    const auto i = static_cast<unsigned>(id - IDC_DPI_ACTIVE_BASE);
    for (unsigned j = 0; j < 8; ++j)
        CheckDlgButton(w, IDC_DPI_ACTIVE_BASE + j, j == i ? BST_CHECKED : BST_UNCHECKED);
    SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR resetDpiLevels(HWND w, State* s) {
    if (!confirmRestore(GetAncestor(w, GA_ROOTOWNER), L"Restaurar DPI", s->mode,
                        L"Los niveles DPI del perfil activo y el nivel seleccionado.",
                        L"Los colores de cada nivel y los demás perfiles."))
        return TRUE;
    try {
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        Block verified{};
        const bool changed = p.resetDpi(s->block, &verified);
        s->block = verified;
        dpiPopulate(w, *s);
        set(w, IDC_RESULT, changed ? L"DPI restaurados." : L"Sin cambios.");
        PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    } catch (const std::exception& e) {
        dpiEnabled(w, *s, false);
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()) + L". Pulsa nuevamente la pestaña.");
    }
    return TRUE;
}

INT_PTR applyDpiLevels(HWND w, State* s) {
    DpiTable values{};
    unsigned active = 8;
    try {
        values = dpiDraft(w, *s, active);
        buildDpiTableWrite(s->block, s->profile, values, active);
    } catch (const std::exception& e) {
        dpiPopulate(w, *s);
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
        return TRUE;
    }
    try {
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        Block verified{};
        const bool changed = p.applyDpiTable(s->block, values, active, &verified);
        s->block = verified;
        dpiPopulate(w, *s);
        set(w, IDC_RESULT, changed ? L"DPI guardados." : L"Sin cambios.");
        PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    } catch (const std::exception& e) {
        dpiEnabled(w, *s, false);
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()) + L"\r\nPulsa nuevamente la pestaña.");
    }
    return TRUE;
}

}
