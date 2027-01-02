#pragma once
#include "core/Protocol.h"

namespace aj159apexcontrol {
inline constexpr unsigned MacroSlots = 20;

struct MacroEvent {
    unsigned code = 0;
    bool down = false;
    unsigned delay = 0;
    int dx = 0, dy = 0;

    bool operator==(const MacroEvent& r) const noexcept {
        return code == r.code && down == r.down && delay == r.delay && dx == r.dx && dy == r.dy;
    }
};

struct MacroDraft {
    unsigned repeats = 0;
    std::vector<MacroEvent> events;

    bool operator==(const MacroDraft& r) const noexcept {
        return repeats == r.repeats && events == r.events;
    }

    bool operator!=(const MacroDraft& r) const noexcept {
        return !(*this == r);
    }
};

MacroBytes encodeMacro(const MacroDraft& draft);
MacroDraft decodeMacro(const MacroBytes& bytes);
Block macroReadPacket(unsigned slot, unsigned page);
std::vector<Block> macroWritePackets(unsigned slot, const MacroBytes& raw, bool allowEmpty = false);
Block countdownPacket(unsigned seconds);
}
