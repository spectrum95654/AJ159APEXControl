#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

DpiTable readDpiTable(const Block& current) {
    if (current[0] != 0xD4 || current[1] > 7 || current[2] > 7)
        throw std::runtime_error("D4 inválido.");
    DpiTable levels{};
    for (unsigned i = 0; i < levels.size(); ++i) {
        levels[i] = {readLe16(current, 8 + 2 * i), readLe16(current, 24 + 2 * i),
                     (unsigned(current[40 + 3 * i]) << 16) | (unsigned(current[41 + 3 * i]) << 8) |
                         current[42 + 3 * i]};
    }
    return levels;
}

Block buildDpiTableWrite(const Block& current, unsigned profile, const DpiTable& levels,
                         unsigned active) {
    const auto old = readDpiTable(current);
    if (profile > 7 || current[1] != profile || active >= levels.size())
        throw std::runtime_error("D4 o perfil inválido.");
    Block b = current;
    b[0] = 0x54;
    for (unsigned i = 0; i < levels.size(); ++i) {
        const auto& v = levels[i];
        const auto valid = [](unsigned value, unsigned previous) {
            return value <= 65535 && (value == previous || value == 0 || validDpi(value));
        };
        if ((v.x == 0) != (v.y == 0) || !valid(v.x, old[i].x) || !valid(v.y, old[i].y) ||
            v.rgb > 0xFFFFFF)
            throw std::runtime_error("Nivel " + std::to_string(i + 1) +
                                     ": ambos ejes en cero o DPI válidos (50–42000, paso 50).");
        // Only expand the previously identified 06 layout. Never shrink.
        if (v.x && i >= b[3]) {
            if (b[3] != 6)
                throw std::runtime_error("Campo 03 de D4 desconocido; ampliación cancelada.");
            b[3] = 8;
        }
        if (v.x && b[3] > 8)
            throw std::runtime_error("Campo 03 de D4 desconocido; escritura cancelada.");
        for (unsigned o : {8u + 2 * i, 24u + 2 * i}) {
            const auto value = o < 24 ? v.x : v.y;
            b[o] = static_cast<std::uint8_t>(value);
            b[o + 1] = static_cast<std::uint8_t>(value >> 8);
        }
        for (unsigned j = 0; j < 3; ++j)
            b[40 + 3 * i + j] = static_cast<std::uint8_t>(v.rgb >> (16 - 8 * j));
    }
    if (!levels[active].x || !levels[active].y)
        throw std::runtime_error("Elige un nivel activo habilitado.");
    b[2] = static_cast<std::uint8_t>(active);
    checksum(b);
    return b;
}

}
