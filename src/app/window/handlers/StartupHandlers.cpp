#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT onCreate(HWND w) {
    settingsPath = themePath();
    dark = !settingsPath.empty() &&
           GetPrivateProfileIntW(L"UI", L"Dark", 0, settingsPath.c_str()) != 0;
    set_window_theme(w, dark);
    apply_window_frame(w, dark);
    uiFont = create_font(window_dpi(w));
    const HeaderButton hb[] = {{ThemeButton, L"Cambiar tema", HeaderCommand::Action, themeIcon},
                               {Credits, L"Créditos", HeaderCommand::Action, infoIcon},
                               {0, L"Cerrar", HeaderCommand::Close}};
    if (!header.create(w, {L"AjazzControl", L"",
                           LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_ICON)),
                           dark, hb, 3}))
        return -1;
    brandWindow = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1,
                                  header.hwnd(), nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!brandWindow || !SetWindowSubclass(brandWindow, brandProc, 1, 0))
        return -1;
    metricsWindow = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 1, 1,
                                    header.hwnd(), nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!metricsWindow || !SetWindowSubclass(metricsWindow, metricsProc, 1, 0))
        return -1;
    control(w, L"STATIC", L"Transporte", 0, 0, 0, 1, 1, TransportLabel);
    connection =
        control(w, L"STATIC", L"Detectando...", SS_CENTERIMAGE | SS_ENDELLIPSIS, 0, 0, 1, 1);
    batteryLabel = control(w, L"STATIC", L"Batería: —", SS_LEFT, 0, 0, 1, 1);
    dpiLabel = control(w, L"STATIC", L"DPI: —", SS_LEFT, 0, 0, 1, 1);
    lodLabel = control(w, L"STATIC", L"LOD: —", SS_LEFT, 0, 0, 1, 1);
    ShowWindow(batteryLabel, SW_HIDE);
    profileBox =
        control(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0, 0, 1, 1, ProfileBox);
    for (unsigned i = 1; i <= 8; ++i) {
        auto name = L"Perfil " + std::to_wstring(i);
        SendMessageW(profileBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    }
    EnableWindow(profileBox, FALSE);
    for (int i = 0; i < 5; ++i) {
        auto h = create_action_button(w, NavBase + i, navNames[i], navPresentation(i));
        if (!h)
            return -1;
        if (uiFont)
            SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont), FALSE);
    }
    WNDCLASSW vc{};
    vc.lpfnWndProc = viewportProc;
    vc.hInstance = GetModuleHandleW(nullptr);
    vc.lpszClassName = L"AjazzControl.Viewport";
    RegisterClassW(&vc);
    viewport = CreateWindowExW(WS_EX_CONTROLPARENT, vc.lpszClassName, L"",
                               WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 1, 1, w, nullptr,
                               vc.hInstance, nullptr);
    if (!viewport || !pageScroll.create(w, ScrollId, Axis::Vertical, theme_for_window(w)))
        return -1;
    pageHint = control(w, L"BUTTON", L"Detectando...", WS_TABSTOP, 0, 0, 1, 1, PageHint);
    control(w, L"STATIC", L"Frecuencia (Hz)", SS_CENTERIMAGE, 0, 0, 1, 1, RateLabel);
    combo = control(w, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 0, 0, 1, 1, Rate);
    control(w, L"BUTTON", L"Aplicar frecuencia", WS_TABSTOP, 0, 0, 1, 1, Apply);
    if (!combo || !profileBox || !connection || !batteryLabel || !dpiLabel || !lodLabel ||
        !pageHint)
        return -1;
    created = true;
    set_window_palette(w, appTheme(dark));
    updatePage(w);
    DEV_BROADCAST_DEVICEINTERFACE_W filter{};
    filter.dbcc_size = sizeof(filter);
    filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
    HidD_GetHidGuid(&filter.dbcc_classguid);
    notifications = RegisterDeviceNotificationW(w, &filter, DEVICE_NOTIFY_WINDOW_HANDLE);
    PostMessageW(w, Startup, 0, 0);
    return 0;
}

LRESULT onStartup(HWND w) {
    set_loading_animation(w, true, loadingRing(w));
    try {
        startupWorker = std::thread([w] {
            try {
                syncGuiClock();
                PostMessageW(w, StartupPhase, 1, 0);
                try {
                    aj159apexcontrol::ensureClockTask();
                } catch (const std::exception& e) {
                    startupError = L"No se pudo registrar el reloj automático: " + widen(e.what());
                }
                PostMessageW(w, StartupPhase, 2, 0);
                startupDevices = aj159apexcontrol::detectDevices(true, true);
            } catch (const std::exception& e) {
                startupError = L"ERROR: " + widen(e.what());
            }
            PostMessageW(w, StartupFinished, 0, 0);
        });
    } catch (const std::exception& e) {
        startupError = L"ERROR: " + widen(e.what());
        PostMessageW(w, StartupFinished, 0, 0);
    }
    return 0;
}

LRESULT onStartupFinished(HWND w) {
    if (startupWorker.joinable())
        startupWorker.join();
    set_loading_animation(w, false);
    loading = false;
    refreshDevices(w, true, &startupDevices);
    if (!startupError.empty())
        show(startupError);
    if (refreshAfterStartup) {
        refreshAfterStartup = false;
        PostMessageW(w, Refresh, 0, 0);
    }
    return 0;
}

}
