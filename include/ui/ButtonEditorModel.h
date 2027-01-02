#pragma once
#include "core/Protocol.h"

namespace aj159apexcontrol {
// UI-only classification. Unknown assignments remain accessible as raw HEX.
inline unsigned buttonActionCategory(const ButtonAction& a) noexcept {
    if (a[0] == 1 || a == ButtonAction{})
        return 0;
    if (a[0] == 3 || a[0] == 6 || a == ButtonAction{0, 0, 0xE3, 0x2D} ||
        a == ButtonAction{0, 0, 0xE3, 0x2E})
        return 2;
    if (a[0] == 0 && validButtonAction(a))
        return 1;
    if (a[0] == 9)
        return 3;
    if (a[0] == 0x14)
        return 4;
    if (a[0] == 8)
        return 5;
    if (a[0] == 0x0B)
        return 6;
    if (a[0] == 0x0A)
        return 7;
    return 8;
}

inline bool buttonActionAvailable(Mode mode, unsigned row, const ButtonAction& a) noexcept {
    if (row >= ApexButtonSlots.size() || !validButtonAction(a))
        return false;
    if (row >= 5 && a[0] == 9 && a[1] == 2)
        return false;
    if (mode == Mode::Bluetooth && a[0] == 0x0A)
        return false;
    return true;
}

inline ButtonAction keyboardDraft(unsigned modifiers, const std::array<unsigned, 3>& keys) {
    ButtonAction a{};
    unsigned n = 1;
    auto append = [&](unsigned k) {
        if (!k)
            return;
        if (k > 255)
            throw std::runtime_error("Código HID inválido.");
        for (unsigned i = 1; i < n; ++i)
            if (a[i] == k)
                return;
        if (n >= 4)
            throw std::runtime_error("Máximo tres códigos HID, incluidos modificadores.");
        a[n++] = static_cast<std::uint8_t>(k);
    };
    constexpr unsigned mods[] = {0xE0, 0xE2, 0xE1, 0xE3};
    for (unsigned i = 0; i < 4; ++i)
        if (modifiers & (1u << i))
            append(mods[i]);
    for (auto k : keys)
        append(k);
    if (n == 1 || !validButtonAction(a))
        throw std::runtime_error("Combinación no válida.");
    return a;
}
}
