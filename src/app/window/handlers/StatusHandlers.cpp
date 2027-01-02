#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT onPageStatus(WPARAM wp, LPARAM lp) {
    if (currentPage < 5 && lp &&
        (pages[currentPage].window == reinterpret_cast<HWND>(wp) ||
         (!pages[currentPage].window && GetParent(reinterpret_cast<HWND>(wp)) == viewport))) {
        const std::wstring text = reinterpret_cast<const wchar_t*>(lp);
        if (!text.empty() && text.rfind(L"Leyendo", 0) != 0 && text.rfind(L"Enviados", 0) != 0 &&
            text.rfind(L"Borrando", 0) != 0 && text.rfind(L"Enviando", 0) != 0 &&
            text.rfind(L"Combinación capturada", 0) != 0 && text != L"Sin cambios.")
            show(text);
    }
    return 0;
}

}
