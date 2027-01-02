#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void option(HWND w, int id, const std::wstring& label, unsigned value) {
    const auto row =
        SendDlgItemMessageW(w, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    if (row < 0 || SendDlgItemMessageW(w, id, CB_SETITEMDATA, row, value) == CB_ERR)
        throw std::runtime_error("No se pudo cargar una opción.");
}

void selectOption(HWND w, int id, unsigned value) {
    const auto count = SendDlgItemMessageW(w, id, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i)
        if (SendDlgItemMessageW(w, id, CB_GETITEMDATA, i, 0) == static_cast<LRESULT>(value)) {
            select(w, id, static_cast<unsigned>(i));
            return;
        }
    // Preserve existing values outside the tested range, without inventing writable options.
    option(w, id, L"Actual (sin validar): " + std::to_wstring(value), value);
    select(w, id, static_cast<unsigned>(count));
}

unsigned optionValue(HWND w, int id) {
    const auto row = SendDlgItemMessageW(w, id, CB_GETCURSEL, 0, 0);
    const auto value = row == CB_ERR ? CB_ERR : SendDlgItemMessageW(w, id, CB_GETITEMDATA, row, 0);
    if (value < 0)
        throw std::runtime_error("Selecciona una opción válida.");
    return static_cast<unsigned>(value);
}

}
