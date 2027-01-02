#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

bool Protocol::commitButton(const Block& before, const Block& command, unsigned profile,
                            unsigned slot, const ButtonAction& action) {
    auto expected = before;
    std::copy(action.begin(), action.end(), expected.begin() + 4 * slot);
    if (expected == before)
        return false;
    if (!hasUsableLeftClick(expected))
        throw std::runtime_error(
            "Conserva al menos un botón físico pulsable con la función Clic izquierdo. Asígnala a otro botón primero.");
    if (readBlock()[8] != profile)
        throw std::runtime_error("El perfil cambió antes de escribir.");
    writeBlock(command);
    const auto after = readStableButtons(profile);
    if (!after.consistent || after.block != expected || readBlock()[8] != profile)
        throw std::runtime_error(
            "Escritura intentada; D0 no coincide. No se revierte automáticamente.");
    return true;
}

bool Protocol::applyButton(unsigned profile, const Block& snapshot, unsigned slot,
                           const ButtonAction& action) {
    // Validate the requested write before performing I/O.
    const auto command = buildButtonWrite(profile, slot, action);
    if (readBlock()[8] != profile)
        throw std::runtime_error("El perfil cambió; vuelve a leer.");
    const auto before = readStableButtons(profile);
    if (!before.consistent || before.block != snapshot)
        throw std::runtime_error("D0 cambió o es inconsistente; vuelve a leer.");
    return commitButton(before.block, command, profile, slot, action);
}

}
