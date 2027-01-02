#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

Block buildButtonWrite(unsigned profile, unsigned slot, const std::array<std::uint8_t, 4>& action) {
    if (profile > 7 || !writableButtonSlot(slot) || !validButtonAction(action))
        throw std::runtime_error("Botón o asignación no autorizados.");
    if ((slot == 14 || slot == 15) && action[0] == 9 && action[1] == 2)
        throw std::runtime_error("La rueda no admite macros mientras se pulsa.");
    Block b{};
    b[0] = 0x50;
    b[1] = static_cast<std::uint8_t>(profile);
    b[2] = static_cast<std::uint8_t>(slot);
    std::copy(action.begin(), action.end(), b.begin() + 8);
    checksum(b);
    return b;
}

}
