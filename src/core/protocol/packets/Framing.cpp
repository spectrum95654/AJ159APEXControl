#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol::protocol_detail {

void checksum(Block& b) {
    unsigned s = 0;
    for (unsigned i = 0; i < 7; ++i)
        s += b[i];
    b[7] = static_cast<std::uint8_t>(255 - (s & 255));
}

std::uint8_t encode(int hz) {
    for (std::size_t i = 0; i < Rates.size(); ++i)
        if (Rates[i] == hz)
            return Codes[i];
    throw std::runtime_error("Frecuencia no admitida.");
}

}

namespace aj159apexcontrol {
using namespace protocol_detail;

Report pack(const Block& b) {
    Report p{};
    std::copy(b.begin(), b.end(), p.begin() + 1);
    return p;
}

Report clockPacket(unsigned y, unsigned m, unsigned d, unsigned h, unsigned min, unsigned s) {
    if (y > 65535 || m < 1 || m > 12 || d < 1 || d > 31 || h > 23 || min > 59 || s > 59)
        throw std::runtime_error("Fecha u hora inválida.");
    Report p{};
    p[1] = 0x28;
    p[8] = 0xD7;
    p[9] = static_cast<std::uint8_t>(y >> 8);
    p[10] = static_cast<std::uint8_t>(y);
    p[11] = static_cast<std::uint8_t>(m);
    p[12] = static_cast<std::uint8_t>(d);
    p[13] = static_cast<std::uint8_t>(h);
    p[14] = static_cast<std::uint8_t>(min);
    p[15] = static_cast<std::uint8_t>(s);
    return p;
}

}
