#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

Block Protocol::status() {
    if (io.mode() == Mode::Bluetooth) {
        send({0x77});
        return receive();
    }
    if (!supportsBattery(io.mode()))
        throw std::runtime_error("Batería no disponible por USB cableado.");
    io.delay(10);
    send({0xF7});
    io.delay(10);
    return receive();
}

Block Protocol::readBlock() {
    return readConfig(true);
}

Block Protocol::readConfig(bool legacyRoute) {
    Block request{0xD3, 0, 0, 0, 0, 0, 0, 0x2C};
    auto b = query(request, legacyRoute);
    if (b[0] != 0xD3 || b[8] > 7 || b == request)
        throw std::runtime_error("Respuesta D3 inválida, eco o perfil fuera de rango.");
    return b;
}

Block Protocol::readProbe(Probe probe, unsigned profile) {
    const auto request = probeRequest(probe, profile); // validate before I/O
    if (probe == Probe::Profile && io.mode() != Mode::Receiver)
        throw std::runtime_error("85 no validado en este transporte; usa D3.");
    return query(request);
}

StableButtons Protocol::readStableButtons(unsigned profile) {
    return stableButtons(profile, true);
}

StableButtons Protocol::stableButtons(unsigned profile, bool legacyRoute) {
    const auto request = probeRequest(Probe::Buttons, profile);
    StableButtons result{};
    Block previous{};
    bool have = false;
    for (unsigned i = 0; i < 4; ++i) {
        result.block = query(request, legacyRoute);
        ++result.attempts;
        if (result.block == request || looksLikeStatus(result.block) ||
            std::all_of(result.block.begin(), result.block.end(), [](auto v) {
                return v == 0;
            })) {
            have = false;
            continue;
        }
        if (have && previous == result.block) {
            result.consistent = true;
            return result;
        }
        previous = result.block;
        have = true;
    }
    return result;
}

int Protocol::readRate() {
    if (!supportsRate(io.mode()))
        throw std::runtime_error("Frecuencia no disponible por Bluetooth.");
    return decode(readBlock());
}

}
