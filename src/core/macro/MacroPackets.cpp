#include "MacroCodecInternal.hpp"

namespace aj159apexcontrol {
using namespace macro_codec;

Block macroReadPacket(unsigned slot, unsigned page) {
    slotCheck(slot);
    if (page >= 4)
        throw std::runtime_error("Página macro: 0–3.");
    Block b{};
    b[0] = 0x96;
    b[1] = static_cast<std::uint8_t>(slot);
    b[2] = static_cast<std::uint8_t>(page);
    check(b);
    return b;
}

std::vector<Block> macroWritePackets(unsigned slot, const MacroBytes& raw, bool allowEmpty) {
    slotCheck(slot);
    const auto draft = decodeMacro(raw);
    if (draft.events.empty() && (!allowEmpty || draft.repeats != 0))
        throw std::runtime_error("No se escriben macros vacías.");
    unsigned used = 256;
    while (used && raw[used - 1] == 0)
        --used;
    if (used > 255)
        throw std::runtime_error("Longitud macro no representable.");
    const unsigned chunks = (std::max)(1u, (used + 55) / 56);
    std::vector<Block> result;
    for (unsigned i = 0; i < chunks; ++i) {
        Block b{};
        b[0] = 0x16;
        b[1] = static_cast<std::uint8_t>(slot);
        b[2] = static_cast<std::uint8_t>(i);
        b[3] = static_cast<std::uint8_t>(used);
        b[4] = i + 1 == chunks ? 1 : 0;
        check(b);
        std::copy_n(raw.begin() + 56 * i, (std::min)(56u, used - 56 * i), b.begin() + 8);
        result.push_back(b);
    }
    return result;
}

Block countdownPacket(unsigned seconds) {
    if (seconds < 1 || seconds > 90)
        throw std::runtime_error("Cuenta regresiva: 1–90 segundos.");
    Block b{};
    b[0] = 0x55;
    b[8] = static_cast<std::uint8_t>(seconds);
    check(b);
    return b;
}

}
