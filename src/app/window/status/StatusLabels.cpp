#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

bool tftBusy() {
    return aj159apexcontrol::isTftBusy(pages[4]);
}

Mode selectedMode() {
    return active.value_or(Mode::Receiver);
}

void showBattery(std::optional<unsigned> value) {
    const bool visible = active && aj159apexcontrol::supportsBattery(*active);
    const auto text =
        value ? L"Batería: " + std::to_wstring(*value) + L" %" : std::wstring(L"Batería: —");
    SetWindowTextW(batteryLabel, text.c_str());
    ShowWindow(batteryLabel, visible ? SW_SHOW : SW_HIDE);
}

void showDpiLod(const aj159apexcontrol::Devices& d) {
    std::wstring dpi = L"DPI: —", lod = L"LOD: —";
    if (active && d.dpi) {
        dpi = L"DPI: " + std::to_wstring(d.dpi->x);
        if (d.dpi->x != d.dpi->y)
            dpi += L"/" + std::to_wstring(d.dpi->y);
    }
    if (active && d.lod) {
        constexpr const wchar_t* values[] = {L"0,7 mm", L"1 mm", L"2 mm"};
        lod = L"LOD: " + std::wstring(values[*d.lod]);
    }
    SetWindowTextW(dpiLabel, dpi.c_str());
    SetWindowTextW(lodLabel, lod.c_str());
}

}
