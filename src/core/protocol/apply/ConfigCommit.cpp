#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

void Protocol::writeBlock(const Block& command) {
    if (io.mode() == Mode::Receiver)
        route();
    io.send(pack(command));
    io.delay(150);
}

bool Protocol::commitSetting(const Block& before, Setting setting, unsigned value) {
    return commitConfig(before, buildSettingWrite(before, setting, value));
}

bool Protocol::commitConfig(const Block& before, const Block& command, Block* verified) {
    if (dataEqual(command, before)) {
        if (verified)
            *verified = before;
        return false;
    }
    // BLE has no configurable polling rate; preserve byte 09 even if unknown.
    if (io.mode() == Mode::Receiver)
        decode(before);
    if (io.mode() == Mode::Cable && decode(before) > 1000)
        throw std::runtime_error(
            "D3 contiene una frecuencia superior al límite USB; ajústala primero.");
    writeBlock(command);
    const auto after = readBlock();
    if (!dataEqual(after, command))
        throw std::runtime_error(
            "Escritura intentada; D3 no coincide. No se revierte automáticamente.");
    if (verified)
        *verified = after;
    return true;
}

bool Protocol::applySetting(const Block& snapshot, Setting setting, unsigned value) {
    const auto before = readBlock();
    if (!dataEqual(before, snapshot) || snapshot[0] != 0xD3)
        throw std::runtime_error("D3 cambió desde la lectura; vuelve a leer.");
    return commitSetting(before, setting, value);
}

bool Protocol::applyGeneral(const Block& snapshot, const GeneralValues& values, Block* verified) {
    const auto before = readBlock();
    if (snapshot[0] != 0xD3 || !dataEqual(before, snapshot))
        throw std::runtime_error("D3 cambió desde la lectura; vuelve a leer.");
    return commitConfig(before, buildGeneralWrite(before, values), verified);
}

}
