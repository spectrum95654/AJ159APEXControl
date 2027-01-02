#include "ResetInternal.hpp"

namespace aj159apexcontrol {
using namespace reset_detail;

bool Protocol::resetButton(unsigned profile, const Block& snapshot, unsigned slot) {
    return applyButton(profile, snapshot, slot, defaultButtonAction(slot));
}

bool Protocol::resetDpi(const Block& snapshot, Block* verified) {
    return applyDpiCommand(snapshot, buildDpiReset(snapshot), verified);
}

bool Protocol::resetParameters(const Block& snapshot, Block* verified) {
    // D3 parameters only: retain active profile, report rate and unknown bytes.
    return applyGeneral(snapshot, defaultParameters(snapshot), verified);
}

}
