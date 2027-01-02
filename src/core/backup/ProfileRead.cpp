#include "BackupInternal.hpp"

namespace aj159apexcontrol {
using namespace backup_detail;

ProfileData readProfile(Protocol& p, unsigned profile) {
    if (profile > 7)
        throw std::runtime_error("Perfil: 1–8.");
    p.setProfile(profile);
    ProfileData d;
    d.general = p.readBlock();
    d.dpi = p.readProbe(Probe::Dpi, profile);
    const auto second = p.readProbe(Probe::Dpi, profile);
    auto b = p.readStableButtons(profile);
    if (!b.consistent || second != d.dpi || p.readBlock() != d.general)
        throw std::runtime_error("Lectura de perfil inconsistente.");
    d.buttons = b.block;
    validateProfile(d, profile);
    return d;
}

ProfileBackup readProfileBackup(Protocol& p) {
    ProfileBackup b;
    b.active = p.readBlock()[8];
    try {
        for (unsigned i = 0; i < 8; ++i)
            b.profiles[i] = readProfile(p, i);
        p.setProfile(b.active);
        for (unsigned i = 0; i < MacroSlots; ++i) {
            b.macros[i] = p.readMacro(i);
            if (p.readMacro(i) != b.macros[i])
                throw std::runtime_error("Macro cambió durante respaldo.");
        }
        validateProfileBackup(b);
        return b;
    } catch (...) {
        selectOnFailure(p, b.active);
        throw;
    }
}

}
