#pragma once
// Declaraciones internas de los respaldos de perfiles.
#include "core/ProfileBackup.h"
#include <algorithm>

namespace aj159apexcontrol::backup_detail {
ButtonAction action(const Block& b, unsigned slot);
GeneralValues values(const ProfileData& s, unsigned to);
void validateProfile(const ProfileData& s, unsigned index);
void preflight(const ProfileData& src, const ProfileData& dst, Mode mode, unsigned to);
void applyProfile(Protocol& p, const ProfileData& src, unsigned to);
void selectOnFailure(Protocol& p, unsigned active) noexcept;
}
