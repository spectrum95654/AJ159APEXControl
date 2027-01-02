#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

BtReport packBluetooth(const Report& p) {
    BtReport b{};
    b[0] = 6;
    if (p[1] == 0x77)
        b[1] = 0x77;
    else {
        b[1] = 0x55;
        std::copy(p.begin() + 1, p.end(), b.begin() + 2);
    }
    return b;
}

std::optional<Report> unpackBluetoothReply(const BtReport& b, std::uint8_t expected) {
    if (b[0] != 6)
        return std::nullopt;
    Report p{};
    if (expected == 0x77) {
        if (b[1] == 0x88)
            throw std::runtime_error("Mouse Bluetooth suspendido.");
        if (b[1] != 0x77 || std::all_of(b.begin() + 2, b.end(), [](auto v) {
                return v == 0;
            }))
            return std::nullopt;
        std::copy_n(b.begin() + 1, 64, p.begin() + 1);
        return p;
    }
    // D0 and 96 return raw 64-byte bodies, not an echoed command byte.
    // 96 has no slot/page discriminator; verified twice and decoded before any write.
    if (b[1] != 0x55 || (expected != 0xD0 && expected != 0x96 && b[2] != expected))
        return std::nullopt;
    std::copy_n(b.begin() + 2, 64, p.begin() + 1);
    return p;
}

}
