#pragma once
#include <string>
#include "core/Protocol.h"

namespace aj159apexcontrol {
std::wstring execute(const std::wstring& cmd, int hz = 0, Mode mode = Mode::Receiver,
                     int* observedRate = nullptr,
                     std::optional<unsigned>* observedBattery = nullptr);
std::wstring restoreFactory(Mode mode);
int autoClock();
}
