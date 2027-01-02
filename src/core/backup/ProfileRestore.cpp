#include "BackupInternal.hpp"

namespace aj159apexcontrol::backup_detail {

void applyProfile(Protocol& p, const ProfileData& src, unsigned to) {
    auto dst = readProfile(p, to);
    p.applyGeneral(dst.general, values(src, to));
    if (settingValue(src.general, Setting::PowerSave) !=
        settingValue(dst.general, Setting::PowerSave))
        p.applySetting(p.readBlock(), Setting::PowerSave,
                       settingValue(src.general, Setting::PowerSave));
    if (src.general[9] != dst.general[9])
        p.setRate(decode(src.general));
    p.applyDpiTable(dst.dpi, readDpiTable(src.dpi), src.dpi[2]);
    // Install left-click assignments first; never remove the last physical left click.
    constexpr ButtonAction left{1, 0, 0xF0, 0};
    for (bool first : {true, false})
        for (auto slot : ApexButtonSlots) {
            const auto a = action(src.buttons, slot);
            if ((a == left) != first)
                continue;
            if (a == action(dst.buttons, slot))
                continue;
            p.applyButton(to, dst.buttons, slot, a);
            std::copy(a.begin(), a.end(), dst.buttons.begin() + 4 * slot);
        }
}

void selectOnFailure(Protocol& p, unsigned active) noexcept {
    try {
        p.setProfile(active);
    } catch (...) {}
}

}

namespace aj159apexcontrol {
using namespace backup_detail;

void restoreSingleProfile(Protocol& p, Mode mode, const ProfileData& src, unsigned to) {
    if (mode == Mode::Bluetooth || to > 7)
        throw std::runtime_error("Importación de perfil: USB/2.4G.");
    validateProfile(src, src.general[8]);
    const auto active = p.readBlock()[8];
    try {
        auto dst = readProfile(p, to);
        preflight(src, dst, mode, to);
        applyProfile(p, src, to);
        p.setProfile(active);
    } catch (...) {
        selectOnFailure(p, active);
        throw;
    }
}

void copyProfile(Protocol& p, Mode mode, unsigned from, unsigned to) {
    if (mode == Mode::Bluetooth || from > 7 || to > 7 || from == to)
        throw std::runtime_error("Copia: USB/2.4G y dos perfiles distintos.");
    const auto active = p.readBlock()[8];
    try {
        const auto src = readProfile(p, from), dst = readProfile(p, to);
        preflight(src, dst, mode, to);
        applyProfile(p, src, to);
        p.setProfile(active);
    } catch (...) {
        selectOnFailure(p, active);
        throw;
    }
}

void restoreProfileBackup(Protocol& p, Mode mode, const ProfileBackup& b) {
    if (mode == Mode::Bluetooth)
        throw std::runtime_error("Restauración de macros no validada por BLE.");
    validateProfileBackup(b);
    const auto old = readProfileBackup(p);
    try {
        for (unsigned i = 0; i < 8; ++i)
            preflight(b.profiles[i], old.profiles[i], mode, i);
        for (unsigned i = 0; i < MacroSlots; ++i) {
            const auto d = decodeMacro(b.macros[i]);
            if (d != decodeMacro(old.macros[i])) {
                macroWritePackets(i, b.macros[i], true);
            }
        }
        for (unsigned i = 0; i < MacroSlots; ++i)
            if (decodeMacro(b.macros[i]) != decodeMacro(old.macros[i]))
                p.applyMacro(i, old.macros[i], b.macros[i], nullptr, true);
        for (unsigned i = 0; i < 8; ++i)
            applyProfile(p, b.profiles[i], i);
        p.setProfile(b.active);
    } catch (...) {
        selectOnFailure(p, old.active);
        throw;
    }
}

}
