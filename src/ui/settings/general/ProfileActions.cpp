#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

INT_PTR exportOrImportProfile(HWND w, State* s, int id) {
    if (!s->loaded)
        return TRUE;
    try {
        if (s->mode == Mode::Bluetooth)
            throw std::runtime_error("Usa USB o 2.4 GHz.");
        const bool save = id == IDC_PROFILE_EXPORT_ONE;
        auto path = backupPath(w, save, true);
        if (path.empty())
            return TRUE;
        ProfileData data;
        if (!save) {
            std::ifstream f(std::filesystem::path(path), std::ios::binary);
            std::vector<std::uint8_t> bytes(4 + 3 * 64);
            f.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
            if (!f || f.peek() != std::char_traits<char>::eof())
                throw std::runtime_error("Longitud AJF inválida.");
            data = deserializeSingleProfile(bytes);
            if (uiMessage(
                    GetAncestor(w, GA_ROOTOWNER),
                    L"Importar parámetros, DPI y botones al perfil activo. Las referencias de macro se conservan, pero no se reemplazan los slots compartidos. Puede quedar parcialmente aplicado si hay un error. ¿Continuar?",
                    L"Importar perfil", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
                return TRUE;
        }
        generalEnabled(w, *s, false);
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        const auto target = s->block[8];
        if (p.readBlock()[8] != target)
            throw std::runtime_error("Perfil cambiado; actualiza.");
        if (save) {
            auto bytes = serializeSingleProfile(readProfile(p, target));
            std::ofstream f(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            if (!f)
                throw std::runtime_error("No se guardó el perfil.");
        } else
            restoreSingleProfile(p, s->mode, data, target);
        s->block = p.readBlock();
        generalPopulate(w, *s);
        set(w, IDC_RESULT,
            save ? L"Perfil AJF guardado; slots de macro no incluidos."
                 : L"Perfil importado con relecturas.");
        PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    } catch (const std::exception& e) {
        generalEnabled(w, *s, false);
        set(w, IDC_RESULT, L"ERROR: " + widen(e.what()) + L". Pulsa nuevamente la pestaña.");
    }
    return TRUE;
}

INT_PTR backupRestoreOrCopy(HWND w, State* s, int id) {
    if (!s->loaded)
        return TRUE;
    try {
        if (s->mode == Mode::Bluetooth)
            throw std::runtime_error(
                "Usa USB o 2.4 GHz para operaciones de perfiles y respaldo integral.");
        auto owner = GetAncestor(w, GA_ROOTOWNER);
        TargetState target{s->block[8], 0};
        std::wstring path;
        ProfileBackup backup;
        if (id == IDC_PROFILE_COPY) {
            if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_PROFILE_TARGET),
                                owner, targetDialog, reinterpret_cast<LPARAM>(&target)) != IDOK)
                return TRUE;
        } else {
            path = backupPath(w, id == IDC_PROFILE_BACKUP);
            if (path.empty())
                return TRUE;
            if (id == IDC_PROFILE_RESTORE) {
                std::ifstream f(std::filesystem::path(path), std::ios::binary);
                std::vector<std::uint8_t> data(5 + 8 * 3 * 64 + MacroSlots * 256);
                f.read(reinterpret_cast<char*>(data.data()), data.size());
                if (!f || f.peek() != std::char_traits<char>::eof())
                    throw std::runtime_error("Longitud AJB inválida.");
                backup = deserializeProfileBackup(data);
            }
        }
        if (id == IDC_PROFILE_RESTORE
                ? !confirmRestore(
                      owner, L"Restaurar respaldo", s->mode,
                      L"Parámetros, DPI, botones y macros de los ocho perfiles. Los slots vacíos pueden borrarse.",
                      L"El archivo de respaldo. Si la operación falla, revisa el estado del mouse.")
                : uiMessage(
                      owner,
                      id == IDC_PROFILE_BACKUP
                          ? L"Se seleccionarán temporalmente los ocho perfiles y se leerán 20 slots. Guarda los cambios pendientes antes de continuar."
                          : L"Se copiarán parámetros, DPI y botones al destino. Los slots de macro son compartidos. No es una transacción atómica.",
                      L"Operación de perfiles", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
            return TRUE;
        generalEnabled(w, *s, false);
        WaitCursor cursor;
        OperationLock lock;
        Hid h(s->mode);
        Protocol p(h);
        if (p.readBlock()[8] != target.from)
            throw std::runtime_error("El perfil activo cambió; actualiza.");
        if (id == IDC_PROFILE_BACKUP) {
            auto data = serializeProfileBackup(readProfileBackup(p));
            std::ofstream f(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(data.data()), data.size());
            if (!f)
                throw std::runtime_error("No se guardó el respaldo.");
        } else if (id == IDC_PROFILE_COPY)
            copyProfile(p, s->mode, target.from, target.to);
        else
            restoreProfileBackup(p, s->mode, backup);
        s->block = p.readBlock();
        generalPopulate(w, *s);
        set(w, IDC_RESULT,
            id == IDC_PROFILE_BACKUP ? L"Respaldo AJB guardado."
                                     : L"Operación completada con relecturas.");
        PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    } catch (const std::exception& e) {
        generalEnabled(w, *s, false);
        set(w, IDC_RESULT,
            L"ERROR: " + widen(e.what()) +
                L". Pulsa nuevamente la pestaña; no hay reversión automática de escrituras.");
    }
    return TRUE;
}

}
