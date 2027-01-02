#pragma once
// Declaraciones internas de los comandos de la aplicación.
#include "core/Text.h"
#include "app/App.h"
#include "device/Hid.h"
#include "core/Decode.h"
#include "app/Automation.h"
#include "device/DeviceManager.h"
#include "core/Macro.h"
#include <sstream>
#include <iomanip>
#include <cwchar>

namespace aj159apexcontrol::appcmd {
std::wstring hexBlock(const Block& b);
std::wstring clock(Protocol& p);
std::wstring statusText(Mode mode, const Block& b, std::optional<unsigned> battery);
std::wstring d3Text(const Block& b);
std::wstring probeText(Protocol& p, Probe probe, unsigned profile = 0);

template <class F> void append(std::wstring& out, const wchar_t* label, F f) {
    try {
        out += f();
    } catch (const std::exception& e) {
        out += std::wstring(label) + L": ERROR: " + widen(e.what()) + L"\r\n";
    }
    out += L"\r\n";
}
}
