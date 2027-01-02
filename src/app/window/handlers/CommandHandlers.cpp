#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT onCommand(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (loading && LOWORD(wp) != ThemeButton && LOWORD(wp) != Credits)
        return 0;
    if (LOWORD(wp) == ProfileBox && HIWORD(wp) == CBN_SELCHANGE) {
        return onProfileChanged(w);
    }
    if (LOWORD(wp) == Rate && HIWORD(wp) == CBN_SELCHANGE) {
        return onRateChanged(w);
    }
    if (LOWORD(wp) == NavBase && HIWORD(wp) == GDI_ENGINE_SEGMENT_CHANGED) {
        const int slot = segmented_selection(GetDlgItem(w, NavBase));
        return slot >= 0 && slot < 5 ? onNavigate(w, NavBase + navOrder[slot]) : 0;
    }
    if (HIWORD(wp) != BN_CLICKED)
        return DefWindowProcW(w, m, wp, lp);
    {
        const int id = LOWORD(wp);
        if (id == ThemeButton) {
            if (set_window_theme(w, !dark) && !settingsPath.empty())
                WritePrivateProfileStringW(L"UI", L"Dark", dark ? L"1" : L"0",
                                           settingsPath.c_str());
            return 0;
        }
        if (id == Credits) {
            return showCredits();
        }
        if (tftBusy()) {
            MessageBeep(MB_ICONWARNING);
            return 0;
        }
        if (id == RefreshButton || id == PageHint) {
            // Explicit refresh discards the local draft and reloads the current mouse editor.
            if (currentPage < 4)
                aj159apexcontrol::destroyEditorPage(pages[currentPage]);

            refreshDevices(w, true);
            return 0;
        }

        if (id == Apply || id == FactoryReset) {
            const bool unchanged = refreshDevices(w);
            if (!active || (id == Apply && !IsWindowEnabled(GetDlgItem(w, id))) ||
                (id == FactoryReset && currentPage != 0)) {
                show(L"Transporte no disponible. Mueve el mouse y reintenta.");
                return 0;
            }
            if (!unchanged) {
                show(id == Apply ? L"El transporte cambió. Selecciona nuevamente la frecuencia."
                                 : L"El transporte cambió. Revisa la conexión antes de restaurar.");
                return 0;
            }
        }
    }
    switch (LOWORD(wp)) {
        case FactoryReset:
            return onFactoryReset(w);
        case Apply:
            return onApplyRate();
    }
    return DefWindowProcW(w, m, wp, lp);
}

LRESULT onNavigate(HWND w, int id) {
    if (tftBusy()) {
        MessageBeep(MB_ICONWARNING);
        selectNavigation(w);
        return 0;
    }
    notice.close();
    if (currentPage == id - NavBase && currentPage < 4) {
        aj159apexcontrol::destroyEditorPage(pages[currentPage]);
        refreshDevices(w, true);
    }
    currentPage = id - NavBase;
    pageScroll.set_position(0);
    updatePage(w);
    return 0;
}

LRESULT onProfileChanged(HWND w) {
    auto i = SendMessageW(profileBox, CB_GETCURSEL, 0, 0);
    if (tftBusy() || !active || !observedProfile || i < 0 || i > 7) {
        SendMessageW(
            profileBox, CB_SETCURSEL,
            observedProfile ? static_cast<WPARAM>(*observedProfile) : static_cast<WPARAM>(-1), 0);
        return 0;
    }
    if (static_cast<unsigned>(i) == *observedProfile)
        return 0;
    if (!refreshDevices(w, true) || !active)
        return 0;
    try {
        aj159apexcontrol::execute(L"--set-profile", static_cast<int>(i) + 1, *active);
        invalidateMousePages();
    } catch (const std::exception& e) {
        show(L"ERROR: " + widen(e.what()));
    }
    refreshDevices(w, true);
    return 0;
}

LRESULT onRateChanged(HWND w) {
    if (!tftBusy() && active) {
        auto i = SendMessageW(combo, CB_GETCURSEL, 0, 0);
        wchar_t value[16]{};
        if (i >= 0 && SendMessageW(combo, CB_GETLBTEXT, i, reinterpret_cast<LPARAM>(value)) > 0) {
            const auto hz = static_cast<int>(wcstol(value, nullptr, 10));
            if (aj159apexcontrol::supportsRate(*active, hz)) {
                perform(L"--set-rate", hz);
                PostMessageW(w, Refresh, 0, 0);
            }
        }
    }
    return 0;
}

LRESULT onApplyRate() {
    auto i = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (i < 0) {
        show(L"Selecciona primero una frecuencia.");
        return 0;
    }
    wchar_t value[16]{};
    if (SendMessageW(combo, CB_GETLBTEXT, i, reinterpret_cast<LPARAM>(value)) > 0) {
        const int hz = static_cast<int>(wcstol(value, nullptr, 10));
        if (active && aj159apexcontrol::supportsRate(*active, hz))
            perform(L"--set-rate", hz);
    }
    return 0;
}

LRESULT onFactoryReset(HWND w) {
    const auto mode = selectedMode();
    if (!aj159apexcontrol::confirmRestore(
            w, L"Restaurar de fábrica", mode,
            L"Todos los ajustes personalizados del mouse y sus ocho perfiles.",
            L"La pantalla de la base, que se gestiona por separado."))
        return 0;
    SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    invalidateMousePages();

    const auto old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    try {
        const auto done = aj159apexcontrol::restoreFactory(mode);
        show(done);
        if (aj159apexcontrol::supportsRate(mode))
            selectRate(1000);
        SetCursor(old);
        aj159apexcontrol::uiMessage(w, done.c_str(), L"Restauración completada",
                                    MB_OK | MB_ICONINFORMATION);
        PostMessageW(w, Refresh, 0, 0);
    } catch (const std::exception& e) {
        const auto error = widen(e.what());
        show(L"ERROR: " + error);
        SetCursor(old);
        aj159apexcontrol::uiMessage(w, error.c_str(), L"No se completó la restauración",
                                    MB_OK | MB_ICONERROR);
    }
    return 0;
}

}
