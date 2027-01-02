#include "SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void add(HWND w, int id, const wchar_t* s) {
    SendDlgItemMessageW(w, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s));
}

void select(HWND w, int id, unsigned i) {
    SendDlgItemMessageW(w, id, CB_SETCURSEL, i, 0);
}

unsigned index(HWND w, int id, unsigned count) {
    auto i = SendDlgItemMessageW(w, id, CB_GETCURSEL, 0, 0);
    if (i < 0 || static_cast<unsigned>(i) >= count)
        throw std::runtime_error("Selección inválida.");
    return static_cast<unsigned>(i);
}

std::wstring get(HWND w, int id) {
    wchar_t b[128]{};
    GetDlgItemTextW(w, id, b, 128);
    return b;
}

std::wstring hex(unsigned v, unsigned width) {
    std::wostringstream o;
    o << std::uppercase << std::hex << std::setw(width) << std::setfill(L'0') << v;
    return o.str();
}

std::wstring editorContext(Mode mode, const Block& d3) {
    auto text = std::wstring(modeName(mode)) + L" | Perfil " + std::to_wstring(d3[8] + 1);
    if (supportsRate(mode))
        text += L" | Frecuencia almacenada: " + std::to_wstring(decode(d3)) + L" Hz";
    return text;
}

bool checked(HWND w, int id) {
    return IsDlgButtonChecked(w, id) == BST_CHECKED;
}

}
