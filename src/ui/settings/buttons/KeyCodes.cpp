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

unsigned vkHid(unsigned v) {
    if (v >= 'A' && v <= 'Z')
        return v - 'A' + 4;
    if (v >= '1' && v <= '9')
        return v - '1' + 30;
    if (v == '0')
        return 39;
    if (v >= VK_F1 && v <= VK_F12)
        return v - VK_F1 + 0x3A;
    if (v >= VK_F13 && v <= VK_F24)
        return v - VK_F13 + 0x68;
    constexpr unsigned more[][2] = {
        {VK_OEM_MINUS, 0x2D}, {VK_OEM_PLUS, 0x2E},   {VK_OEM_4, 0x2F},    {VK_OEM_6, 0x30},
        {VK_OEM_5, 0x31},     {VK_OEM_1, 0x33},      {VK_OEM_7, 0x34},    {VK_OEM_3, 0x35},
        {VK_OEM_COMMA, 0x36}, {VK_OEM_PERIOD, 0x37}, {VK_OEM_2, 0x38},    {VK_CAPITAL, 0x39},
        {VK_SCROLL, 0x47},    {VK_PAUSE, 0x48},      {VK_INSERT, 0x49},   {VK_PRIOR, 0x4B},
        {VK_NEXT, 0x4E},      {VK_DIVIDE, 0x54},     {VK_MULTIPLY, 0x55}, {VK_SUBTRACT, 0x56},
        {VK_ADD, 0x57},       {VK_NUMPAD0, 0x62},    {VK_DECIMAL, 0x63},  {VK_APPS, 0x65}};
    for (const auto& m : more)
        if (m[0] == v)
            return m[1];
    if (v >= VK_NUMPAD1 && v <= VK_NUMPAD9)
        return v - VK_NUMPAD1 + 0x59;
    switch (v) {
        case VK_RETURN:
            return 0x28;
        case VK_ESCAPE:
            return 0x29;
        case VK_BACK:
            return 0x2A;
        case VK_TAB:
            return 0x2B;
        case VK_SPACE:
            return 0x2C;
        case VK_LEFT:
            return 0x50;
        case VK_RIGHT:
            return 0x4F;
        case VK_UP:
            return 0x52;
        case VK_DOWN:
            return 0x51;
        case VK_DELETE:
            return 0x4C;
        case VK_HOME:
            return 0x4A;
        case VK_END:
            return 0x4D;
    }
    return 0;
}

}
