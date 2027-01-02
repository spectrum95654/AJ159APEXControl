#pragma once
#include "core/Protocol.h"
#include <string>

namespace aj159apexcontrol {
std::wstring describeD3(const Block& b);
std::wstring describeDpi(const Block& b, unsigned profile);
std::wstring describeButtons(const Block& b);
std::wstring describeProfile(const Block& b);
}
