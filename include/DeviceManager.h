#pragma once
#include "Protocol.h"
#include <optional>
#include <array>
namespace aj159apexcontrol {
struct Devices {
    std::array<unsigned,3> count{}; // indexed by Mode
    std::optional<Mode> active;
    bool ambiguous=false;
    bool base() const noexcept { return count[0]==1; }
};
// Portable policy; the caller supplies a bounded read-only availability probe.
template<class ProbeFn> void chooseDevice(Devices& devices,ProbeFn&& available){
    devices.active.reset();devices.ambiguous=false;
    for(auto n:devices.count)if(n>1){devices.ambiguous=true;return;}
    for(auto mode:{Mode::Cable,Mode::Receiver,Mode::Bluetooth}){
        if(devices.count[static_cast<unsigned>(mode)]==1&&available(mode)){devices.active=mode;return;}
    }
}
Devices detectDevices(bool probe=true);
const wchar_t* modeName(Mode mode) noexcept;
}
