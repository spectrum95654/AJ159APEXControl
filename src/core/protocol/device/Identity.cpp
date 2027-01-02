#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

std::uint32_t decodeIdentity(const Block& b) {
    const auto id = std::uint32_t(b[1]) | (std::uint32_t(b[2]) << 8) | (std::uint32_t(b[3]) << 16) |
                    (std::uint32_t(b[4]) << 24);
    if (b[0] != 0x8F || id == 0 || id == 0xFFFFFFFFu)
        throw std::runtime_error("Identidad no confirmada.");
    return id;
}

unsigned decodeFirmware(const Block& b, Mode mode) {
    if (!supportsFirmwareRead(mode))
        throw std::runtime_error("Versión por receptor pendiente de validacion.");
    const unsigned offset = mode == Mode::Bluetooth ? 2 : 1;
    if (b[0] != (mode == Mode::Bluetooth ? 0x77 : 0x80))
        throw std::runtime_error("Respuesta versión inválida.");
    const auto version = readLe16(b, offset);
    if (version == 0 || version == 0xFFFF)
        throw std::runtime_error("Versión no confirmada.");
    return version;
}

Block Protocol::identity() {
    const Block request{0x8F, 0, 0, 0, 0, 0, 0, 0x70};
    const auto b = query(request);
    decodeIdentity(b);
    return b;
}

Block Protocol::firmware() {
    if (!supportsFirmwareRead(io.mode()))
        throw std::runtime_error("Versión por receptor pendiente de validacion.");
    const auto b =
        io.mode() == Mode::Bluetooth ? status() : query(Block{0x80, 0, 0, 0, 0, 0, 0, 0x7F});
    decodeFirmware(b, io.mode());
    return b;
}

}
