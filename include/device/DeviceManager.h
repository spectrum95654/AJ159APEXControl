#pragma once
#include "core/Protocol.h"
#include <optional>
#include <array>

namespace aj159apexcontrol {
struct DpiAxes {
    unsigned x, y;
};

// Decode only a non-echo D4 for the requested profile with a valid active level.
inline std::optional<DpiAxes> activeDpi(const Block& b, unsigned profile) {
    if (profile > 7 || b[0] != 0xD4 || b[1] != profile || b[2] > 7)
        return std::nullopt;
    const auto x = readLe16(b, 8 + 2 * b[2]), y = readLe16(b, 24 + 2 * b[2]);
    if (!x || !y)
        return std::nullopt;
    return DpiAxes{x, y};
}

inline std::optional<unsigned> activeLod(const Block& b) {
    if (b[0] != 0xD3 || b[8] > 7 || b[0x34] > 2 || b == Block{0xD3, 0, 0, 0, 0, 0, 0, 0x2C})
        return std::nullopt;
    return b[0x34];
}

struct Devices {
    std::array<unsigned, 3> count{}; // indexed by Mode
    std::optional<Mode> active;
    std::optional<unsigned> battery; // from the successful availability probe
    std::optional<int> rate;         // decoded from the existing D3 availability probe
    std::optional<unsigned> lod;
    std::optional<unsigned> profile;
    std::optional<DpiAxes> dpi;
    bool ambiguous = false;

    bool base() const noexcept {
        return count[0] == 1;
    }
};

// Portable policy; the caller supplies a bounded read-only availability probe.
template <class ProbeFn> void chooseDevice(Devices& devices, ProbeFn&& available) {
    devices.active.reset();
    devices.battery.reset();
    devices.rate.reset();
    devices.lod.reset();
    devices.profile.reset();
    devices.dpi.reset();
    devices.ambiguous = false;
    for (auto n : devices.count)
        if (n > 1) {
            devices.ambiguous = true;
            return;
        }
    for (auto mode : {Mode::Cable, Mode::Receiver, Mode::Bluetooth}) {
        if (devices.count[static_cast<unsigned>(mode)] == 1 && available(mode)) {
            devices.active = mode;
            return;
        }
    }
}

Devices detectDevices(bool probe = true, bool details = false);
Devices readDeviceSummary(Mode mode);
const wchar_t* modeName(Mode mode) noexcept;
}
