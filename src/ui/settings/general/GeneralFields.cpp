#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void generalEnabled(HWND w, State& s, bool enabled) {
    s.loaded = enabled;
    for (int id : {IDC_GEN_EXPORT, IDC_GEN_IMPORT, IDC_RESET_PARAMETERS, IDC_PROFILE_BACKUP,
                   IDC_PROFILE_RESTORE, IDC_PROFILE_COPY, IDC_PROFILE_EXPORT_ONE,
                   IDC_PROFILE_IMPORT_ONE, IDC_MENU_PROFILE, IDC_MENU_BACKUP})
        EnableWindow(GetDlgItem(w, id), enabled);
    for (int id : generalIds)
        EnableWindow(GetDlgItem(w, id), enabled);
    EnableWindow(GetDlgItem(w, IDC_APPLY), enabled);
}

void generalPopulate(HWND w, State& s) {
    if (SendDlgItemMessageW(w, IDC_GEN_LOD, CB_GETCOUNT, 0, 0) == 0) {
        option(w, IDC_GEN_LOD, L"0,7 mm", 0);
        option(w, IDC_GEN_LOD, L"1 mm", 1);
        option(w, IDC_GEN_LOD, L"2 mm", 2);
    }
    for (int id : {IDC_GEN_SLEEP_BT, IDC_GEN_SLEEP_RF})
        if (SendDlgItemMessageW(w, id, CB_GETCOUNT, 0, 0) == 0) {
            option(w, id, L"Desactivado", 0);
            option(w, id, L"20 s", 20);
            for (unsigned m = 1; m <= 60; ++m)
                option(w, id, std::to_wstring(m) + L" min", m * 60);
        }
    selectOption(w, IDC_GEN_LOD, settingValue(s.block, Setting::Lod));
    set(w, IDC_GEN_DOUBLE, std::to_wstring(settingValue(s.block, Setting::DoubleClick)));
    set(w, IDC_GEN_BTNWHEEL, std::to_wstring(settingValue(s.block, Setting::ButtonToWheel)));
    selectOption(w, IDC_GEN_SLEEP_BT, settingValue(s.block, Setting::SleepBluetooth));
    selectOption(w, IDC_GEN_SLEEP_RF, settingValue(s.block, Setting::SleepReceiver));
    sliderValue(w, IDC_GEN_DEBOUNCE, IDC_GEN_DEBOUNCE_VALUE,
                settingValue(s.block, Setting::Debounce), 10);
    sliderValue(w, IDC_GEN_SCROLL, IDC_GEN_SCROLL_VALUE, settingValue(s.block, Setting::Scroll),
                255);
    checkValue(w, IDC_GEN_RIPPLE, settingValue(s.block, Setting::Ripple));

    checkValue(w, IDC_GEN_STRAIGHT, settingValue(s.block, Setting::Straight));
    set(w, IDC_CONTEXT,
        std::wstring(modeName(s.mode)) + L" | Perfil " + std::to_wstring(s.block[8] + 1));
    generalEnabled(w, s, true);
}

}
