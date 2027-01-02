#include "UiHelpers.hpp"

namespace aj159apexcontrol::uicommon {

void set(HWND w, int id, const std::wstring& s) {
    if (id == IDC_RESULT)
        pageStatus(w, s.c_str());
    else
        SetDlgItemTextW(w, id, s.c_str());
}

std::wstring text(HWND w, int id) {
    const int n = GetWindowTextLengthW(GetDlgItem(w, id));
    std::wstring s(static_cast<size_t>(n) + 1, L'\0');
    const int k = GetDlgItemTextW(w, id, s.data(), n + 1);
    s.resize(k);
    return s;
}

unsigned number(const std::wstring& s, unsigned max) {
    if (s.empty() || s.size() > 5 || s.find_first_not_of(L"0123456789") != std::wstring::npos)
        throw std::runtime_error("Introduce un número válido.");
    const auto n = std::stoul(s);
    if (n > max)
        throw std::runtime_error("Número fuera de rango.");
    return static_cast<unsigned>(n);
}

unsigned selection(HWND w, int id, unsigned count) {
    const auto v = SendDlgItemMessageW(w, id, CB_GETCURSEL, 0, 0);
    if (v < 0 || static_cast<unsigned>(v) >= count)
        throw std::runtime_error("Selección inválida.");
    return static_cast<unsigned>(v);
}

void items(HWND w, int id, unsigned count) {
    for (unsigned i = 1; i <= count; ++i) {
        const auto s = std::to_wstring(i);
        SendDlgItemMessageW(w, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.c_str()));
    }
    SendDlgItemMessageW(w, id, CB_SETCURSEL, 0, 0);
}

void error(HWND w, const std::exception& e) {
    set(w, IDC_RESULT, L"ERROR: " + widen(e.what()));
}

bool confirm(HWND w, const wchar_t* msg) {
    return aj159apexcontrol::uiMessage(GetAncestor(w, GA_ROOTOWNER), msg, L"Confirmar operación",
                                       MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

}
