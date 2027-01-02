#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR onGeneralInit(HWND w, LPARAM lp) {
    styleEditorPage(w);
    auto* s = reinterpret_cast<State*>(lp);
    SetWindowLongPtrW(w, DWLP_USER, lp);
    for (int id : {IDC_GEN_SLEEP_BT, IDC_GEN_SLEEP_RF})
        SendDlgItemMessageW(w, id, EM_SETLIMITTEXT, 5, 0);
    for (int id : {IDC_GEN_DOUBLE, IDC_GEN_BTNWHEEL})
        SendDlgItemMessageW(w, id, EM_SETLIMITTEXT, 3, 0);
    generalEnabled(w, *s, false);
    set(w, IDC_CONTEXT, L"Leyendo configuración...");
    PostMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_READ, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR onGeneralSlider(HWND w, State* s, WPARAM wp, LPARAM lp) {
    if (reinterpret_cast<HWND>(lp) == GetDlgItem(w, IDC_GEN_DEBOUNCE))
        sliderLabel(w, IDC_GEN_DEBOUNCE, IDC_GEN_DEBOUNCE_VALUE);
    else if (reinterpret_cast<HWND>(lp) == GetDlgItem(w, IDC_GEN_SCROLL))
        sliderLabel(w, IDC_GEN_SCROLL, IDC_GEN_SCROLL_VALUE);
    if (s->loaded && LOWORD(wp) != TB_THUMBTRACK)
        SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR readOrApplyGeneral(HWND w, State* s, int id) {
    GeneralValues draft{};
    if (id == IDC_APPLY) {
        try {
            draft = generalValues(w, *s);
            buildGeneralWrite(s->block, draft);
        } catch (const std::exception& e) {
            set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
            return TRUE;
        }
    }
    WaitCursor cursor;
    try {
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        if (id == IDC_READ) {
            generalEnabled(w, *s, false);
            s->block = p.readBlock();
            generalPopulate(w, *s);
            set(w, IDC_RESULT, L"");
        } else {
            Block verified{};
            const bool changed = p.applyGeneral(s->block, draft, &verified);
            s->block = verified;
            generalPopulate(w, *s);
            set(w, IDC_RESULT, changed ? L"Parámetros guardados." : L"Sin cambios.");
            PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
        }
    } catch (const std::exception& e) {
        generalEnabled(w, *s, false);
        set(w, IDC_CONTEXT, L"Configuración sin verificar. Pulsa nuevamente la pestaña.");
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
    }
    return TRUE;
}

INT_PTR resetGeneralParameters(HWND w, State* s) {
    if (!s->loaded)
        return TRUE;
    if (!confirmRestore(GetAncestor(w, GA_ROOTOWNER), L"Restaurar parámetros", s->mode,
                        L"Los parámetros del perfil activo.",
                        L"Perfil activo, frecuencia de sondeo, DPI y botones."))
        return TRUE;
    try {
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        Block verified{};
        const bool changed = p.resetParameters(s->block, &verified);
        s->block = verified;
        generalPopulate(w, *s);
        set(w, IDC_RESULT, changed ? L"Parámetros restaurados." : L"Sin cambios.");
        PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    } catch (const std::exception& e) {
        generalEnabled(w, *s, false);
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()) + L". Pulsa nuevamente la pestaña.");
    }
    return TRUE;
}

INT_PTR exportOrImportParameters(HWND w, State* s, int id) {
    if (!s->loaded)
        return TRUE;
    try {
        auto path = parameterPath(w, id == IDC_GEN_EXPORT);
        if (path.empty())
            return TRUE;
        if (id == IDC_GEN_EXPORT) {
            auto v = generalValues(w, *s);
            buildGeneralWrite(s->block, v);
            std::ofstream f(std::filesystem::path(path), std::ios::trunc);
            f << "AJAPEX-PARAMETERS-1\n";
            for (auto n : v)
                f << n << '\n';
            if (!f)
                throw std::runtime_error("No se pudo exportar.");
            set(w, IDC_RESULT, L"Parámetros exportados. No incluye DPI, botones ni macros.");
        } else {
            std::ifstream f{std::filesystem::path(path)};
            std::string header;
            std::getline(f, header);
            if (header != "AJAPEX-PARAMETERS-1")
                throw std::runtime_error("Archivo de parámetros inválido.");
            GeneralValues v{};
            for (auto& n : v)
                if (!(f >> n))
                    throw std::runtime_error("Archivo incompleto.");
            std::string extra;
            if (f >> extra)
                throw std::runtime_error("Datos adicionales inesperados.");
            v[1] = settingValue(s->block, Setting::Profile);
            if (uiMessage(GetAncestor(w, GA_ROOTOWNER),
                          L"¿Aplicar los parámetros importados al perfil activo?",
                          L"Importar parámetros",
                          MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                stageParameters(w, *s, v);
                SendMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
            }
        }
    } catch (const std::exception& e) {
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
    }
    return TRUE;
}

}
