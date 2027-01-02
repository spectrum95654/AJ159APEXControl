#pragma once
// Auxiliares internos del protocolo.
#include "core/Protocol.h"
#include "core/Macro.h"
#include <algorithm>
#include <string>

namespace aj159apexcontrol::protocol_detail {
void checksum(Block& b);
std::uint8_t encode(int hz);
bool supportedKey(unsigned k);
bool dataEqual(const Block& a, const Block& b);
bool dpiEqual(const Block& a, const Block& b);
}
