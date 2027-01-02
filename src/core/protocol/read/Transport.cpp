#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

void Protocol::send(std::initializer_list<std::uint8_t> bytes) {
    Block b{};
    if (bytes.size() > b.size())
        throw std::runtime_error("Paquete demasiado largo.");
    std::copy(bytes.begin(), bytes.end(), b.begin());
    io.send(pack(b));
}

Block Protocol::receive() {
    const auto p = io.receive();
    if (p[0] != 0)
        throw std::runtime_error("Report ID inesperado.");
    Block b{};
    std::copy(p.begin() + 1, p.end(), b.begin());
    return b;
}

void Protocol::waitReady(bool reading) {
    for (int n = 0; n < 5; ++n) {
        io.delay(100);
        const auto b = status();
        if ((b[6] == 2 || b[6] == 3) && b[4] == 0 && (reading ? b[0] == 1 : b[5] == 1))
            return;
    }
    throw std::runtime_error(
        reading ? "No se recibió confirmación de lectura. Mueve el mouse e intenta de nuevo."
                : "Mouse no disponible. Enciéndelo en modo 2.4G y muévelo.");
}

void Protocol::route() {
    waitReady(false);
    io.delay(10);
    send({0xF6, 0x05});
    io.delay(10);
    send({0xFE, 0x40});
    io.delay(10);
}

Block Protocol::query(const Block& request, bool legacyRoute) {
    if (io.mode() == Mode::Receiver) {
        if (legacyRoute)
            route();
        else
            waitReady(false);
        io.send(pack(request));
        io.delay(10);
        waitReady(true);
        io.delay(10);
        send({0xFC});
        io.delay(10);
    } else {
        io.send(pack(request));
        if (io.mode() == Mode::Cable)
            io.delay(30);
    }
    return receive();
}

}
