#include "BackupInternal.hpp"

namespace aj159apexcontrol::backup_detail {

ButtonAction action(const Block& b, unsigned slot) {
    ButtonAction a{};
    std::copy_n(b.begin() + 4 * slot, 4, a.begin());
    return a;
}

GeneralValues values(const ProfileData& s, unsigned to) {
    GeneralValues v{};
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = settingValue(s.general, GeneralFields[i]);
    v[1] = to;
    return v;
}

void validateProfile(const ProfileData& s, unsigned index) {
    if (index > 7 || s.general[0] != 0xD3 || s.general[8] != index || s.dpi[0] != 0xD4 ||
        s.dpi[1] != index)
        throw std::runtime_error("Identidad de perfil inválida.");
    auto d = readDpiTable(s.dpi);
    if (!d[s.dpi[2]].x || !d[s.dpi[2]].y)
        throw std::runtime_error("Nivel activo deshabilitado.");
    for (auto slot : ApexButtonSlots)
        buildButtonWrite(index, slot, action(s.buttons, slot));
    if (!hasUsableLeftClick(s.buttons))
        throw std::runtime_error("Respaldo sin clic izquierdo físico.");
}

void preflight(const ProfileData& src, const ProfileData& dst, Mode mode, unsigned to) {
    buildGeneralWrite(dst.general, values(src, to));
    buildSettingWrite(dst.general, Setting::PowerSave,
                      settingValue(src.general, Setting::PowerSave));
    buildDpiTableWrite(dst.dpi, to, readDpiTable(src.dpi), src.dpi[2]);
    if (src.general[9] != dst.general[9] && !supportsRate(mode, decode(src.general)))
        throw std::runtime_error("Frecuencia de respaldo no admitida en este transporte.");
    for (auto slot : ApexButtonSlots)
        buildButtonWrite(to, slot, action(src.buttons, slot));
}

}

namespace aj159apexcontrol {
using namespace backup_detail;

void validateProfileBackup(const ProfileBackup& b) {
    if (b.active > 7)
        throw std::runtime_error("Perfil activo inválido.");
    for (unsigned i = 0; i < 8; ++i)
        validateProfile(b.profiles[i], i);
    for (const auto& m : b.macros)
        decodeMacro(m);
}

}
