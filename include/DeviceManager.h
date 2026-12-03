#pragma once
#include "Protocol.h"
#include <optional>
#include <array>
namespace aj159apexcontrol {
struct Devices {
    std::array<unsigned,3> count{}; // indexed by Mode
    std::optional<Mode> active;
    std::optional<unsigned> battery; // from the successful availability probe
    std::optional<int> rate; // decoded from the existing D3 availability probe
    bool ambiguous=false;
    bool base() const noexcept { return count[0]==1; }
};
// Portable policy; the caller supplies a bounded read-only availability probe.
template<class ProbeFn> void chooseDevice(Devices& devices,ProbeFn&& available){
    devices.active.reset();devices.battery.reset();devices.rate.reset();devices.ambiguous=false;
    for(auto n:devices.count)if(n>1){devices.ambiguous=true;return;}
    for(auto mode:{Mode::Cable,Mode::Receiver,Mode::Bluetooth}){
        if(devices.count[static_cast<unsigned>(mode)]==1&&available(mode)){devices.active=mode;return;}
    }
}
Devices detectDevices(bool probe=true);
std::optional<unsigned> readDeviceBattery(Mode mode);
std::optional<int> readDeviceRate(Mode mode);
const wchar_t* modeName(Mode mode) noexcept;
}
