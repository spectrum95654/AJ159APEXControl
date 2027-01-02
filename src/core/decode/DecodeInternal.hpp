#pragma once
// Declaraciones internas de la interpretación de respuestas.
#include "core/Decode.h"
#include <sstream>
#include <iomanip>

namespace aj159apexcontrol::decode_detail {
std::wstring hex(unsigned v, unsigned width = 2);
std::wstring on(bool v);
std::wstring standby(unsigned v);
std::wstring key(unsigned v);
std::wstring action(unsigned a, unsigned b, unsigned c, unsigned d);
}
