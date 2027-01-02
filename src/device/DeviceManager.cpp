#include "device/DeviceManager.h"
#include "device/Hid.h"
#include <algorithm>

namespace aj159apexcontrol {
namespace {
void configSummary(Protocol& p, Mode mode, Devices& result, const Block& d3, bool details) {
    if (supportsRate(mode)) {
        try {
            const auto rate = decode(d3);
            if (supportsRate(mode, rate))
                result.rate = rate;
        } catch (const std::exception&) {}
    }
    result.lod = activeLod(d3);
    if (d3[0] == 0xD3 && d3[8] < 8)
        result.profile = d3[8];
    if (details) {
        try {
            result.dpi = activeDpi(p.readProbe(Probe::Dpi, d3[8]), d3[8]);
        } catch (const std::exception&) {}
    }
}
}

const wchar_t* modeName(Mode mode) noexcept {
    switch (mode) {
        case Mode::Cable:
            return L"USB cableado";
        case Mode::Bluetooth:
            return L"Bluetooth LE";
        default:
            return L"2.4 GHz";
    }
}

Devices detectDevices(bool probe, bool details) {
    Devices result;
    const auto list = enumerate();
    for (const auto& d : list)
        for (auto mode : {Mode::Receiver, Mode::Cable, Mode::Bluetooth})
            if (matchesMode(d, mode))
                ++result.count[static_cast<unsigned>(mode)];
    if (!probe ||
        std::none_of(result.count.begin(), result.count.end(),
                     [](unsigned n) {
                         return n != 0;
                     }) ||
        std::any_of(result.count.begin(), result.count.end(), [](unsigned n) {
            return n > 1;
        })) {
        chooseDevice(result, [](Mode) {
            return false;
        });
        return result;
    }
    OperationLock lock;
    chooseDevice(result, [&](Mode mode) {
        try {
            Hid h(mode, list);
            Protocol p(h);
            if (mode == Mode::Cable) {
                configSummary(p, mode, result, p.readBlock(), details);
                return true;
            }
            const auto status = p.status();
            if (mode == Mode::Receiver) {
                if (!looksLikeStatus(status))
                    return false;
                // A cached F7 alone does not prove that the mouse is reachable.
                const auto d3 = p.readBlock();
                result.battery = batteryPercent(mode, status);
                configSummary(p, mode, result, d3, details);
                return true;
            }
            if (status[0] != 0x77)
                return false;
            result.battery = batteryPercent(mode, status);
            if (details) {
                try {
                    configSummary(p, mode, result, p.readBlock(), true);
                } catch (const std::exception&) {}
            }
            return true;
        } catch (const std::exception&) {
            return false;
        }
    });
    return result;
}

Devices readDeviceSummary(Mode mode) {
    Devices result;
    OperationLock lock;
    Hid h(mode);
    Protocol p(h);
    if (supportsBattery(mode)) {
        try {
            result.battery = batteryPercent(mode, p.status());
        } catch (const std::exception&) {}
    }
    try {
        configSummary(p, mode, result, p.readBlock(), true);
    } catch (const std::exception&) {}
    return result;
}
}
