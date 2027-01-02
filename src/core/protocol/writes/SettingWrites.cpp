#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

unsigned settingValue(const Block& b, Setting setting) {
    if (b[0] != 0xD3 || b[8] > 7)
        throw std::runtime_error("D3 inválido.");
    switch (setting) {
        case Setting::Debounce:
            return b[10];
        case Setting::Profile:
            return b[8];
        case Setting::DoubleClick:
            return b[14];
        case Setting::ButtonToWheel:
            return b[16];
        case Setting::PowerSave:
            return (b[12] & 16) != 0;
        case Setting::Scroll:
            return b[15];
        case Setting::Ripple:
            return (b[12] & 4) != 0;
        case Setting::Lod:
            return b[0x34];
        case Setting::Straight:
            return b[0x35];
        case Setting::SleepBluetooth:
            return readLe16(b, 0x28);
        case Setting::SleepReceiver:
            return readLe16(b, 0x2C);
    }
    throw std::runtime_error("Parámetro desconocido.");
}

Block buildSettingWrite(const Block& current, Setting setting, unsigned value) {
    settingValue(current, setting);
    Block b = current;
    b[0] = 0x53;
    switch (setting) {
        case Setting::Debounce:
            return buildD3Write(current, 10, value);
        case Setting::Profile:
            return buildD3Write(current, 8, value);
        case Setting::DoubleClick:
        case Setting::ButtonToWheel:
            if (value < 1 || value > 255)
                throw std::runtime_error("Parámetro: 1-255.");
            b[setting == Setting::DoubleClick ? 14 : 16] = static_cast<std::uint8_t>(value);
            break;
        case Setting::Scroll:
            if (value < 1 || value > 255)
                throw std::runtime_error("Scroll: 1-255 ms.");
            b[15] = static_cast<std::uint8_t>(value);
            break;
        case Setting::PowerSave:
            if (value > 1)
                throw std::runtime_error("Ahorro: 0 o 1.");
            b[12] = static_cast<std::uint8_t>((b[12] & ~16u) | (value ? 16u : 0u));
            break;
        case Setting::Ripple:
            if (value > 1)
                throw std::runtime_error("Ripple: 0 o 1.");
            b[12] = static_cast<std::uint8_t>((b[12] & ~4u) | (value ? 4u : 0u));
            break;
        case Setting::Lod:
            if (value > 2)
                throw std::runtime_error("LOD: 0, 1 o 2.");
            b[0x34] = static_cast<std::uint8_t>(value);
            break;
        case Setting::Straight:
            if (value > 1)
                throw std::runtime_error("Straight: 0 o 1.");
            b[0x35] = static_cast<std::uint8_t>(value);
            break;
        case Setting::SleepBluetooth:
        case Setting::SleepReceiver: {
            // Official APEX descriptor: 0–60 minutes; retain the observed 20 s.
            if (!validSleep(value))
                throw std::runtime_error("Suspensión: desactivada, 20 s o 1–60 minutos.");
            unsigned o = setting == Setting::SleepBluetooth ? 0x28 : 0x2C;
            b[o] = static_cast<std::uint8_t>(value);
            b[o + 1] = static_cast<std::uint8_t>(value >> 8);
            break;
        }
        default:
            throw std::runtime_error("Parámetro desconocido.");
    }
    checksum(b);
    return b;
}

Block buildGeneralWrite(const Block& current, const GeneralValues& values) {
    Block b = current;
    for (std::size_t i = 0; i < GeneralFields.size(); ++i) {
        if (settingValue(current, GeneralFields[i]) == values[i])
            continue;
        b[0] = 0xD3;
        b = buildSettingWrite(b, GeneralFields[i], values[i]);
    }
    b[0] = 0x53;
    checksum(b);
    return b;
}

}
