#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

bool refreshDevices(HWND w, bool manualStatus, const aj159apexcontrol::Devices* prepared) {
    if (tftBusy() || refreshing)
        return true;
    refreshing = true;

    struct RefreshGuard {
        ~RefreshGuard() {
            refreshing = false;
        }
    } guard;

    const auto previous = active;
    const auto previousProfile = observedProfile;
    const auto n = 0;
    aj159apexcontrol::Devices devices;
    std::wstring status;
    try {
        devices = prepared ? *prepared : aj159apexcontrol::detectDevices(n == 0, manualStatus);
        if (n == 0)
            active = devices.active;
        else {
            const auto mode = n == 1 ? Mode::Receiver : n == 2 ? Mode::Cable : Mode::Bluetooth;
            active = devices.count[static_cast<unsigned>(mode)] == 1 ? std::optional<Mode>(mode)
                                                                     : std::nullopt;
        }
        status = active              ? std::wstring(aj159apexcontrol::modeName(*active))
                 : devices.ambiguous ? L"Varias interfaces; desconecta las que no uses"
                                     : L"Sin respuesta; mueve el mouse";
        status += devices.base() ? L" | Base: conectada" : L" | Base: no disponible";
    } catch (const std::exception& e) {
        active.reset();
        status = L"Detección: " + widen(e.what());
    }
    SetWindowTextW(connection, status.c_str());
    const bool updateDetails = manualStatus || previous != active;
    if (!prepared && active &&
        ((n != 0 && updateDetails) || (n == 0 && !manualStatus && previous != active))) {
        try {
            auto summary = aj159apexcontrol::readDeviceSummary(*active);
            devices.battery = summary.battery;
            devices.rate = summary.rate;
            devices.lod = summary.lod;
            devices.dpi = summary.dpi;
            devices.profile = summary.profile;
        } catch (const std::exception&) {
            devices.battery.reset();
            devices.rate.reset();
            devices.lod.reset();
            devices.dpi.reset();
            devices.profile.reset();
        }
    }
    if (n == 0 || updateDetails || !active || !aj159apexcontrol::supportsBattery(*active))
        showBattery(devices.battery);
    if (updateDetails || !active)
        showDpiLod(devices);
    const bool rate = active && aj159apexcontrol::supportsRate(*active);
    if (previous != active || SendMessageW(combo, CB_GETCOUNT, 0, 0) == 0) {
        std::vector<std::wstring> values;
        std::vector<const wchar_t*> labels;
        if (rate)
            for (int hz : aj159apexcontrol::Rates)
                if (aj159apexcontrol::supportsRate(*active, hz))
                    values.push_back(std::to_wstring(hz));
        for (const auto& v : values)
            labels.push_back(v.c_str());
        replace_dropdown_items(combo, labels.data(), static_cast<int>(labels.size()), -1);
    }
    if (rate && (updateDetails || SendMessageW(combo, CB_GETCURSEL, 0, 0) == CB_ERR))
        selectRate(devices.rate.value_or(0));
    if (!updateDetails && active == headerDevices.active) {
        if (!devices.dpi)
            devices.dpi = headerDevices.dpi;
        if (!devices.rate)
            devices.rate = headerDevices.rate;
        if (!devices.lod)
            devices.lod = headerDevices.lod;
        if (!devices.battery)
            devices.battery = headerDevices.battery;
    }
    headerDevices = devices;
    headerDevices.active = active;
    if (metricsWindow)
        InvalidateRect(metricsWindow, nullptr, FALSE);
    baseAvailable = devices.base();
    if (!active)
        observedProfile.reset();
    else if (devices.profile)
        observedProfile = devices.profile;
    if (previous != active && !devices.profile)
        observedProfile.reset();
    if (previous != active ||
        (previousProfile && observedProfile && previousProfile != observedProfile))
        invalidateMousePages();
    if (profileBox) {
        EnableWindow(profileBox, active && observedProfile.has_value());
        SendMessageW(
            profileBox, CB_SETCURSEL,
            observedProfile ? static_cast<WPARAM>(*observedProfile) : static_cast<WPARAM>(-1), 0);
    }
    for (int id : {RateLabel, Rate, Apply})
        EnableWindow(GetDlgItem(w, id), rate);
    if (created)
        updatePage(w);
    return previous == active;
}

}
