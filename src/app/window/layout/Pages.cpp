#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

void updatePage(HWND w) {
    for (int i = 0; i < 5; ++i)
        if (i != currentPage && pages[i].window)
            ShowWindow(pages[i].window, SW_HIDE);
    bool available = currentPage == 4 ? baseAvailable : active.has_value();
    if (currentPage < 5 && available && !pages[currentPage].window) {
        if (currentPage == 4)
            pages[4] = aj159apexcontrol::createTftPage(viewport);
        else if (currentPage == 3)
            pages[3] = aj159apexcontrol::createMacroPage(viewport, *active);
        else
            pages[currentPage] = aj159apexcontrol::createEditorPage(
                viewport, *active,
                currentPage == 0   ? aj159apexcontrol::Editor::Buttons
                : currentPage == 1 ? aj159apexcontrol::Editor::Dpi
                                   : aj159apexcontrol::Editor::General);
        pageScroll.set_position(0);
    }
    for (int i = 0; i < 5; ++i)
        set_action_presentation(GetDlgItem(w, NavBase + i), navPresentation(i));
    if (currentPage < 5) {
        SetWindowTextW(pageHint, !available ? (currentPage == 4
                                                   ? L"Conecta la base TFT por USB."
                                                   : L"Conecta o mueve el mouse. Pulsa Reintentar.")
                                            : L"No se pudo crear el editor.");
        if (pages[currentPage].window) {
            EnableWindow(pages[currentPage].window, available);
            ShowWindow(pages[currentPage].window, available ? SW_SHOW : SW_HIDE);
        }
    }
    layout(w);
}

void positionPage() {
    if (currentPage >= 5 || !pages[currentPage].window || !IsWindowVisible(viewport))
        return;
    auto h = pages[currentPage].window;
    RECT r{}, v{};
    GetWindowRect(h, &r);
    GetClientRect(viewport, &v);
    const int width = r.right - r.left, height = r.bottom - r.top;
    SetWindowPos(h, nullptr, std::max(0, static_cast<int>(v.right - width) / 2),
                 -pageScroll.position(), width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

}
