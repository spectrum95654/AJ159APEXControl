#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

Block buildWrite(const Block& current, int hz) {
    decode(current);
    Block b = current;
    b[0] = 0x53;
    b[9] = encode(hz);
    checksum(b);
    return b;
}

Block buildD3Write(const Block& current, unsigned offset, unsigned value) {
    if (current[0] != 0xD3 || current[8] > 7)
        throw std::runtime_error("D3 inválido.");
    if (!((offset == 8 && value <= 7) || (offset == 10 && value >= 1 && value <= 10)))
        throw std::runtime_error("Parámetro D3 no autorizado.");
    Block b = current;
    b[0] = 0x53;
    b[offset] = static_cast<std::uint8_t>(value);
    checksum(b);
    return b;
}

}
