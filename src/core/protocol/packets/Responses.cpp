#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

Block probeRequest(Probe probe, unsigned profile) {
    if (probe != Probe::Dpi && probe != Probe::Buttons && probe != Probe::Profile)
        throw std::runtime_error("Consulta no autorizada.");
    if (profile > 7 || (probe == Probe::Profile && profile != 0))
        throw std::runtime_error("Perfil no admitido.");
    Block b{};
    b[0] = static_cast<std::uint8_t>(probe);
    b[1] = static_cast<std::uint8_t>(profile);
    checksum(b);
    return b;
}

bool looksLikeStatus(const Block& b) noexcept {
    return (b[0] == 0 || b[0] == 1) && b[1] == 0 && b[2] <= 100 && b[4] == 0 && b[5] == 1 &&
           (b[6] == 2 || b[6] == 3);
}

bool batteryAvailable(const Block& b) noexcept {
    return b[0] == 0 && looksLikeStatus(b);
}

std::optional<unsigned> batteryPercent(Mode mode, const Block& b) noexcept {
    if (mode == Mode::Receiver && batteryAvailable(b))
        return b[2];
    if (mode == Mode::Bluetooth && b[0] == 0x77 && b[1] <= 100)
        return b[1];
    return std::nullopt;
}

unsigned readLe16(const Block& b, std::size_t offset) {
    if (offset >= b.size() - 1)
        throw std::runtime_error("Offset fuera del bloque.");
    return static_cast<unsigned>(b[offset]) | (static_cast<unsigned>(b[offset + 1]) << 8);
}

int decode(const Block& b) {
    if (b[0] != 0xD3)
        throw std::runtime_error("Respuesta inesperada: no es D3.");
    for (std::size_t i = 0; i < Codes.size(); ++i)
        if (b[9] == Codes[i])
            return Rates[i];
    throw std::runtime_error("Código de frecuencia desconocido: " + std::to_string(b[9]));
}

}
