#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

unsigned sleepNumber(HWND w, int id, unsigned old) {
    const auto value = optionValue(w, id);
    if (value != old && !validSleep(value))
        throw std::runtime_error("Suspensión no válida.");
    return value;
}

unsigned parameterNumber(HWND w, int id, unsigned old) {
    const auto value = dpiNumber(w, id);
    if (value != old && (value < 1 || value > 255))
        throw std::runtime_error("Parámetro: 1–255.");
    return value;
}

GeneralValues generalValues(HWND w, const State& s) {
    return {static_cast<unsigned>(SendDlgItemMessageW(w, IDC_GEN_DEBOUNCE, TBM_GETPOS, 0, 0)),
            settingValue(s.block, Setting::Profile),
            static_cast<unsigned>(SendDlgItemMessageW(w, IDC_GEN_SCROLL, TBM_GETPOS, 0, 0)),
            checkedValue(w, IDC_GEN_RIPPLE, settingValue(s.block, Setting::Ripple)),
            optionValue(w, IDC_GEN_LOD),
            checkedValue(w, IDC_GEN_STRAIGHT, settingValue(s.block, Setting::Straight)),
            sleepNumber(w, IDC_GEN_SLEEP_BT, settingValue(s.block, Setting::SleepBluetooth)),
            sleepNumber(w, IDC_GEN_SLEEP_RF, settingValue(s.block, Setting::SleepReceiver)),
            parameterNumber(w, IDC_GEN_DOUBLE, settingValue(s.block, Setting::DoubleClick)),
            parameterNumber(w, IDC_GEN_BTNWHEEL, settingValue(s.block, Setting::ButtonToWheel))};
}

}
