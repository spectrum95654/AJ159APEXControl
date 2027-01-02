#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

void Protocol::setCountdown(unsigned seconds) {
    if (io.mode() == Mode::Bluetooth)
        throw std::runtime_error("Cuenta regresiva aún no validada por BLE.");
    const auto cmd = countdownPacket(seconds);
    readBlock();
    writeBlock(cmd);
}

Block Protocol::readTftVersion() {
    if (io.mode() != Mode::Receiver)
        throw std::runtime_error("Consulta TFT exclusiva de la base.");
    const Block request{0xAD, 0, 0, 0, 0, 0, 0, 0x52};
    io.send(pack(request));
    io.delay(5);
    const auto b = receive();
    if (b[0] != 0xAD || b == request)
        throw std::runtime_error("Respuesta AD inválida o eco de consulta.");
    const auto oled = readLe16(b, 1), flash = readLe16(b, 3);
    if ((oled == 0 || oled == 0xFFFF) && (flash == 0 || flash == 0xFFFF))
        throw std::runtime_error("Versiones TFT/flash no confirmadas.");
    return b;
}

void Protocol::syncClock(unsigned y, unsigned m, unsigned d, unsigned h, unsigned min, unsigned s) {
    if (io.mode() != Mode::Receiver)
        throw std::runtime_error("Reloj exclusivo de la base.");
    io.send(clockPacket(y, m, d, h, min, s));
}

}
