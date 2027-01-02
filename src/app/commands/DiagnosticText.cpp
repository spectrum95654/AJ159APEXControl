#include "CommandsInternal.hpp"

namespace aj159apexcontrol::appcmd {

std::wstring hexBlock(const Block& b) {
    std::wostringstream s;
    s << std::uppercase << std::hex << std::setfill(L'0');
    for (unsigned i = 0; i < b.size(); ++i) {
        if (i % 16 == 0)
            s << std::setw(2) << i << L": ";
        s << std::setw(2) << static_cast<unsigned>(b[i]) << (i % 16 == 15 ? L"\r\n" : L" ");
    }
    return s.str();
}

std::wstring statusText(Mode mode, const Block& b, std::optional<unsigned> battery) {
    const auto label =
        mode == Mode::Receiver ? L"F7 (estado bruto):\r\n" : L"77 (estado Bluetooth):\r\n";
    return label + hexBlock(b) + L"Batería: " +
           (battery ? std::to_wstring(*battery) + L" % (última respuesta HID válida)"
                    : L"No disponible / respuesta no válida") +
           L"\r\n";
}

std::wstring d3Text(const Block& b) {
    return L"D3 (configuración):\r\n" + hexBlock(b) + describeD3(b);
}

std::wstring probeText(Protocol& p, Probe probe, unsigned profile) {
    Block b{};
    StableButtons stable{};
    if (probe == Probe::Buttons) {
        stable = p.readStableButtons(profile);
        b = stable.block;
    } else
        b = p.readProbe(probe, profile);
    std::wostringstream s;
    s << std::uppercase << std::hex << static_cast<unsigned>(probe) << L" (lectura):\r\n"
      << hexBlock(b) << std::dec;
    try {
        if (probe == Probe::Buttons) {
            s << L"Lecturas D0: " << stable.attempts << L"\r\n";
            if (!stable.consistent)
                throw std::runtime_error("D0 inconsistente o mezclado con F7; no se interpreta.");
            const auto active = p.readBlock();
            if (active[8] != profile)
                throw std::runtime_error("No se pudo confirmar el perfil de D0; no se interpreta.");
            s << L"Perfil: " << profile + 1 << L"; dos lecturas consecutivas coincidentes.\r\n"
              << describeButtons(b);
        } else if (probe == Probe::Dpi)
            s << describeDpi(b, profile);
        else
            s << describeProfile(b);
    } catch (const std::exception& e) {
        s << L"Advertencia: " << widen(e.what()) << L"\r\n";
    }
    return s.str();
}

}
