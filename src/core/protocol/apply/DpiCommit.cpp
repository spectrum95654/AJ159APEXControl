#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

bool Protocol::commitDpi(const Block& before, const Block& command, unsigned profile,
                         Block* verified) {
    if (dpiEqual(before, command)) {
        if (verified)
            *verified = before;
        return false;
    }
    if (readBlock()[8] != profile)
        throw std::runtime_error("El perfil cambió antes de escribir.");
    writeBlock(command);
    const auto after = readProbe(Probe::Dpi, profile);
    if (after[0] != 0xD4 || !dpiEqual(after, command) || readBlock()[8] != profile)
        throw std::runtime_error(
            "Escritura intentada; D4 no coincide. No se revierte automáticamente.");
    if (verified)
        *verified = after;
    return true;
}

bool Protocol::setDpi(unsigned level, unsigned dpi) {
    const auto profile = readBlock()[8];
    const auto before = readProbe(Probe::Dpi, profile);
    return commitDpi(before, buildDpiWrite(before, profile, level, dpi), profile);
}

bool Protocol::applyLevel(const Block& snapshot, unsigned level, unsigned dpi, unsigned rgb,
                          bool select) {
    return applyLevelXY(snapshot, level, dpi, dpi, rgb, select);
}

bool Protocol::applyDpiCommand(const Block& snapshot, const Block& command, Block* verified) {
    const auto profile = readBlock()[8];
    const auto before = readProbe(Probe::Dpi, profile);
    if (snapshot[0] != 0xD4 || before[0] != 0xD4 || before[1] != profile ||
        !dpiEqual(before, snapshot))
        throw std::runtime_error("D4 o perfil cambió desde la lectura; vuelve a leer.");
    return commitDpi(before, command, profile, verified);
}

bool Protocol::applyDpiTable(const Block& snapshot, const DpiTable& levels, unsigned active,
                             Block* verified) {
    return applyDpiCommand(snapshot, buildDpiTableWrite(snapshot, snapshot[1], levels, active),
                           verified);
}

bool Protocol::applyLevelXY(const Block& snapshot, unsigned level, unsigned dpi, unsigned y,
                            unsigned rgb, bool select, Block* verified) {
    return applyDpiCommand(
        snapshot, buildLevelWriteXY(snapshot, snapshot[1], level, dpi, y, rgb, select), verified);
}

}
