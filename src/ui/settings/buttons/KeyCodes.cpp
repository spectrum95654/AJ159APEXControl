#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

std::wstring keyName(unsigned k) {
    if (!k)
        return L"Ninguna";
    if (k >= 4 && k <= 29)
        return std::wstring(1, wchar_t(L'A' + k - 4));
    if (k >= 30 && k <= 39)
        return std::wstring(1, wchar_t(k == 39 ? L'0' : L'1' + k - 30));
    if (k >= 0x3A && k <= 0x45)
        return L"F" + std::to_wstring(k - 0x39);
    if (k >= 0x68 && k <= 0x73)
        return L"F" + std::to_wstring(k - 0x68 + 13);
    if (k >= 0xE0 && k <= 0xE7) {
        const wchar_t* names[] = {L"Ctrl izq.", L"Shift izq.", L"Alt izq.", L"Win izq.",
                                  L"Ctrl der.", L"Shift der.", L"Alt der.", L"Win der."};
        return names[k - 0xE0];
    }
    if (k >= 0x2D && k <= 0x38 && k != 0x32) {
        const wchar_t* us[] = {L"-", L"=", L"[", L"]", L"\\", L"",
                               L";", L"'", L"`", L",", L".",  L"/"};
        return std::wstring(us[k - 0x2D]) + L" (US)";
    }
    if (k >= 0x59 && k <= 0x62)
        return L"Num " + std::to_wstring((k - 0x58) % 10);
    switch (k) {
        case 0x39:
            return L"Bloq Mayús";
        case 0x46:
            return L"Impr Pant";
        case 0x47:
            return L"Bloq Despl";
        case 0x48:
            return L"Pausa";
        case 0x49:
            return L"Insert";
        case 0x4B:
            return L"Re Pág";
        case 0x4E:
            return L"Av Pág";
        case 0x54:
            return L"Num /";
        case 0x55:
            return L"Num *";
        case 0x56:
            return L"Num -";
        case 0x57:
            return L"Num +";
        case 0x63:
            return L"Num .";
        case 0x65:
            return L"Menú";
        case 0x28:
            return L"Enter";
        case 0x29:
            return L"Esc";
        case 0x2A:
            return L"Retroceso";
        case 0x2B:
            return L"Tab";
        case 0x2C:
            return L"Espacio";
        case 0x4F:
            return L"Derecha";
        case 0x50:
            return L"Izquierda";
        case 0x51:
            return L"Abajo";
        case 0x52:
            return L"Arriba";
        case 0x4C:
            return L"Suprimir";
        case 0x4A:
            return L"Inicio";
        case 0x4D:
            return L"Fin";
    }
    return L"HID " + hex(k, 2);
}

void addKey(HWND w, int id, unsigned k) {
    const auto name = keyName(k);
    const auto row =
        SendDlgItemMessageW(w, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    if (row >= 0)
        SendDlgItemMessageW(w, id, CB_SETITEMDATA, row, k);
}

unsigned chosenKey(HWND w, int id) {
    auto row = SendDlgItemMessageW(w, id, CB_GETCURSEL, 0, 0);
    if (row < 0)
        throw std::runtime_error("Selecciona una tecla.");
    return static_cast<unsigned>(SendDlgItemMessageW(w, id, CB_GETITEMDATA, row, 0));
}

}
