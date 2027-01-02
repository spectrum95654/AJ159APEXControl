#include "MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

bool editorGridChild(HWND h) {
    for (auto p = h; p && p != viewport; p = GetParent(p)) {
        const int id = GetDlgCtrlID(p);
        if (id == IDC_TFT_THUMBS || id == IDC_MACRO_LIST)
            return true;
    }
    return false;
}

int gui(HINSTANCE instance, int showCmd) {
    INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),
                                  ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
    if (!InitCommonControlsEx(&controls))
        return 1;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wnd;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON),
                                               GetSystemMetrics(SM_CYSMICON), LR_SHARED));
    if (!wc.hIconSm)
        wc.hIconSm = wc.hIcon;
    wc.lpszClassName = L"AjazzControlWindow";
    if (!RegisterClassExW(&wc))
        return 1;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    const auto dpi = GetDpiForSystem();
    HWND w = CreateWindowW(wc.lpszClassName, L"AjazzControl", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           scale(CompactWidth, dpi), scale(ClientHeight, dpi), nullptr, nullptr,
                           instance, nullptr);
    if (!w) {
        if (uiFont) {
            DeleteObject(uiFont);
            uiFont = nullptr;
        }
        return 1;
    }
    ShowWindow(w, showCmd);
    MSG msg{};
    BOOL rc;
    while ((rc = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
        update_focus_input(msg);
        if (msg.message == WM_MOUSEWHEEL && currentPage < 5 && pageScroll.visible() && viewport &&
            (msg.hwnd == viewport || IsChild(viewport, msg.hwnd))) {
            wchar_t cls[64]{};
            GetClassNameW(msg.hwnd, cls, 64);
            if (!is_rounded_dropdown(msg.hwnd) && lstrcmpiW(cls, L"Edit") != 0 &&
                !editorGridChild(msg.hwnd) && lstrcmpiW(cls, TRACKBAR_CLASSW) != 0 &&
                pageScroll.wheel(GET_WHEEL_DELTA_WPARAM(msg.wParam))) {
                positionPage();
                continue;
            }
        }
        const auto beforeFocus = GetFocus();
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (GetFocus() != beforeFocus && currentPage < 5 && pageScroll.visible() &&
            pages[currentPage].window) {
            auto focused = GetFocus();
            if (focused && IsChild(pages[currentPage].window, focused)) {
                RECT fr{}, vr{};
                GetWindowRect(focused, &fr);
                GetWindowRect(viewport, &vr);
                const int old = pageScroll.position();
                int next = old;
                if (fr.top < vr.top)
                    next += fr.top - vr.top;
                else if (fr.bottom > vr.bottom)
                    next += fr.bottom - vr.bottom;
                if (pageScroll.set_position(next) != old)
                    positionPage();
            }
        }
    }
    if (IsWindow(w))
        DestroyWindow(w);
    if (uiFont) {
        DeleteObject(uiFont);
        uiFont = nullptr;
    }
    return rc == -1 ? 1 : static_cast<int>(msg.wParam);
}

}
