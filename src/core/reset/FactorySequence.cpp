#include "ResetInternal.hpp"

namespace aj159apexcontrol {
using namespace reset_detail;

void Protocol::clearTftImages() {
    // qpa.setFlashChipErase is the official Clear Screen handler. Only direct
    // APEX base (Hid Receiver verifies VID/PID/usage), never routed to mouse.
    readTftVersion();
    try {
        send({0xAC, 0, 0, 0, 0, 0, 0, 0x53});
        io.delay(150);
        const auto ack = receive();
        if (ack[0] != 0xAC || ack[1] != 0xAA || ack[2] != 0xAA || ack[3] != 0x55 || ack[4] != 0x55)
            throw std::runtime_error("AC sin confirmación AA AA 55 55.");
        // Official UI waits ~55 s after acceptance. Not device completion proof.
        io.delay(55000);
    } catch (const std::exception& e) {
        throw std::runtime_error(
            std::string(
                "Borrado TFT intentado, resultado no confirmado. No repitas automáticamente. ") +
            e.what());
    }
}

Block Protocol::factoryReset() {
    // Read-only preflight using the SAME no-FE/F6 path as verification.
    // If it fails, no destructive command has been issued.
    readConfig(false);
    if (io.mode() == Mode::Receiver)
        waitReady(false);
    try {
        send({0x02, 0, 0, 0, 0, 0, 0, 0xFD});
        // Captured USB completion ~117 ms; BLE ~159 ms. Allow margin.
        // BLE receive already discards asynchronous 66 notices when reading D3.
        io.delay(350);
        const auto restored = readConfig(false);
        if (restored != factoryD3)
            throw std::runtime_error("D3 difiere de la referencia de fábrica capturada.");
        for (unsigned profile = 0; profile < 8; ++profile) {
            const auto dpi = query(probeRequest(Probe::Dpi, profile), false);
            // Profile 1 is the captured raw reference. Other profiles are
            // checked against the same DPI defaults, not unverified headers.
            if (dpi[0] != 0xD4 || dpi[1] != profile || dpi[2] != factoryDpi[2] ||
                !std::equal(dpi.begin() + 8, dpi.end(), factoryDpi.begin() + 8))
                throw std::runtime_error("D4 perfil " + std::to_string(profile + 1) +
                                         " difiere de la referencia DPI de fábrica del perfil 1.");
            const auto buttons = stableButtons(profile, false);
            if (!buttons.consistent || buttons.block != factoryD0)
                throw std::runtime_error("D0 perfil " + std::to_string(profile + 1) +
                                         " no coincide con la referencia de fábrica.");
        }
        if (readConfig(false) != restored)
            throw std::runtime_error("D3 cambió durante la verificación.");
        return restored;
    } catch (const std::exception& e) {
        throw std::runtime_error(
            std::string(
                "Restauración intentada; resultado no confirmado. No repitas la operación sin verificar. ") +
            e.what());
    }
}

}
