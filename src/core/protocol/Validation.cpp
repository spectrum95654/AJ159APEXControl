#include "ProtocolInternal.hpp"

namespace aj159apexcontrol::protocol_detail {

bool supportedKey(unsigned k) {
    return (k >= 4 && k <= 0x73) || (k >= 0xE0 && k <= 0xE7);
}

bool dataEqual(const Block& a, const Block& b) {
    return std::equal(a.begin() + 8, a.end(), b.begin() + 8);
}

bool dpiEqual(const Block& a, const Block& b) {
    return std::equal(a.begin() + 1, a.begin() + 7, b.begin() + 1) && dataEqual(a, b);
}

}

namespace aj159apexcontrol {
using namespace protocol_detail;

bool validButtonAction(const ButtonAction& a) noexcept {
    if (a == ButtonAction{0, 0, 0xE3, 0x2D} || a == ButtonAction{0, 0, 0xE3, 0x2E})
        return true;
    if (a[0] == 0) {
        bool ended = false;
        for (unsigned i = 1; i < 4; ++i) {
            if (!a[i]) {
                ended = true;
                continue;
            }
            if (ended || !supportedKey(a[i]))
                return false;
            for (unsigned j = 1; j < i; ++j)
                if (a[j] == a[i])
                    return false;
        }
        return true;
    }
    if (a[0] == 1)
        return a[1] == 0 && ((a[3] == 0 && a[2] >= 0xF0 && a[2] <= 0xF4) ||
                             (a[2] == 0xF5 && (a[3] == 1 || a[3] == 255)));
    if (a[0] == 3 && a[1] == 0) {
        const auto usage = unsigned(a[2]) | (unsigned(a[3]) << 8);
        for (unsigned v : {0xB5u, 0xB6u, 0xB7u, 0xCDu, 0xE2u, 0xE9u, 0xEAu, 0x6Fu, 0x70u, 0x183u,
                           0x18Au, 0x192u, 0x194u, 0x221u, 0x223u, 0x224u, 0x227u})
            if (usage == v)
                return true;
        return false;
    }
    if (a[0] == 6)
        return a == ButtonAction{6, 0x80, 0, 0};
    if (a[0] == 8)
        return a[1] == 0 && a[2] >= 1 && a[2] <= 3 && a[3] == 0;
    if (a[0] == 0x0A)
        return a[1] == 24 && a[2] == 0 && a[3] == 0;
    if (a[0] == 9)
        return a[1] <= 2 && a[2] < 20 && a[3] == 0;
    if (a[0] == 0x14)
        return a[1] == 0 && a[3] == 0 && a[2] <= 2;
    if (a[0] == 0x0B)
        return supportedKey(a[1]) && a[1] < 0xE0 && a[2] > 0 && a[3] > 0;
    return false;
}

bool hasUsableLeftClick(const Block& buttons) noexcept {
    // A wheel direction cannot hold a button for dragging; count only physical press buttons.
    constexpr ButtonAction left{1, 0, 0xF0, 0};
    for (unsigned slot = 0; slot <= 4; ++slot)
        if (std::equal(left.begin(), left.end(), buttons.begin() + 4 * slot))
            return true;
    return false;
}

}
