#pragma once
#include "core/Macro.h"
#include <array>

namespace aj159apexcontrol {
struct ProfileData {
    Block general{}, dpi{}, buttons{};
};

struct ProfileBackup {
    unsigned active = 0;
    std::array<ProfileData, 8> profiles{};
    std::array<MacroBytes, MacroSlots> macros{};
};

ProfileData readProfile(Protocol& p, unsigned profile);
ProfileBackup readProfileBackup(Protocol& p);
void validateProfileBackup(const ProfileBackup& backup);
std::vector<std::uint8_t> serializeProfileBackup(const ProfileBackup& backup);
ProfileBackup deserializeProfileBackup(const std::vector<std::uint8_t>& bytes);
std::vector<std::uint8_t> serializeSingleProfile(const ProfileData& profile);
ProfileData deserializeSingleProfile(const std::vector<std::uint8_t>& bytes);
void restoreSingleProfile(Protocol& p, Mode mode, const ProfileData& profile, unsigned to);
void copyProfile(Protocol& p, Mode mode, unsigned from, unsigned to);
void restoreProfileBackup(Protocol& p, Mode mode, const ProfileBackup& backup);
}
