#include "BackupInternal.hpp"

namespace aj159apexcontrol {
using namespace backup_detail;

std::vector<std::uint8_t> serializeProfileBackup(const ProfileBackup& b) {
    validateProfileBackup(b);
    std::vector<std::uint8_t> out{'A', 'J', 'B', '1', static_cast<std::uint8_t>(b.active)};
    for (const auto& p : b.profiles)
        for (const auto* block : {&p.general, &p.dpi, &p.buttons})
            out.insert(out.end(), block->begin(), block->end());
    for (const auto& m : b.macros)
        out.insert(out.end(), m.begin(), m.end());
    return out;
}

ProfileBackup deserializeProfileBackup(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() != 5 + 8 * 3 * 64 + MacroSlots * 256 || bytes[0] != 'A' || bytes[1] != 'J' ||
        bytes[2] != 'B' || bytes[3] != '1')
        throw std::runtime_error("Archivo AJB1 inválido.");
    ProfileBackup b;
    b.active = bytes[4];
    auto i = bytes.begin() + 5;
    for (auto& p : b.profiles)
        for (auto* block : {&p.general, &p.dpi, &p.buttons}) {
            std::copy_n(i, 64, block->begin());
            i += 64;
        }
    for (auto& m : b.macros) {
        std::copy_n(i, 256, m.begin());
        i += 256;
    }
    validateProfileBackup(b);
    return b;
}

std::vector<std::uint8_t> serializeSingleProfile(const ProfileData& p) {
    validateProfile(p, p.general[8]);
    std::vector<std::uint8_t> bytes{'A', 'J', 'F', '1'};
    for (const auto* b : {&p.general, &p.dpi, &p.buttons})
        bytes.insert(bytes.end(), b->begin(), b->end());
    return bytes;
}

ProfileData deserializeSingleProfile(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() != 4 + 3 * 64 || bytes[0] != 'A' || bytes[1] != 'J' || bytes[2] != 'F' ||
        bytes[3] != '1')
        throw std::runtime_error("Archivo AJF inválido.");
    ProfileData p;
    auto i = bytes.begin() + 4;
    for (auto* b : {&p.general, &p.dpi, &p.buttons}) {
        std::copy_n(i, 64, b->begin());
        i += 64;
    }
    validateProfile(p, p.general[8]);
    return p;
}

}
