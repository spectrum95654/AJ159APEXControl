#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

bool Protocol::setRate(int hz) {
    if (!supportsRate(io.mode(), hz))
        throw std::runtime_error("Frecuencia no habilitada en este transporte.");
    const auto before = readBlock();
    if (decode(before) == hz)
        return false;
    const auto command = buildWrite(before, hz);
    if (io.mode() == Mode::Receiver)
        route();
    try {
        io.send(pack(command));
        io.delay(150);
        Block after{};
        bool confirmed = false;
        for (int attempt = 0; attempt < 3; ++attempt) {
            after = readBlock();
            if (decode(after) == hz) {
                confirmed = true;
                break;
            }
            if (attempt < 2)
                io.delay(150);
        }
        if (!confirmed)
            throw std::runtime_error("Frecuencia solicitada no confirmada.");
        for (std::size_t i = 8; i < 64; ++i)
            if (i != 9 && before[i] != after[i])
                throw std::runtime_error("Otro byte D3 cambio: posición " + std::to_string(i) +
                                         ". Revisa los ajustes.");
    } catch (const std::exception& e) {
        throw std::runtime_error(
            std::string("Escritura intentada; no se revierte automáticamente. ") + e.what());
    }
    return true;
}

bool Protocol::setDebounce(unsigned ms) {
    return commitSetting(readBlock(), Setting::Debounce, ms);
}

bool Protocol::setProfile(unsigned profile) {
    return commitSetting(readBlock(), Setting::Profile, profile);
}

bool Protocol::setForward(bool mute) {
    const auto profile = readBlock()[8];
    const auto before = readStableButtons(profile);
    if (!before.consistent)
        throw std::runtime_error("D0 inconsistente; escritura cancelada.");
    const ButtonAction action = mute ? ButtonAction{3, 0, 0xE2, 0} : ButtonAction{1, 0, 0xF4, 0};
    return commitButton(before.block, buildButtonWrite(profile, 3, action), profile, 3, action);
}

}
