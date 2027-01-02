#pragma once
// Declaraciones internas de la comunicación HID.
#include "device/Hid.h"
#include <setupapi.h>
#include <cfgmgr32.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cwctype>
#include <string>
#include <algorithm>

namespace aj159apexcontrol::hid_detail {
[[noreturn]] void fail(const char* what, DWORD error = GetLastError());

struct Handle {
    HANDLE h;

    ~Handle() {
        if (h && h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
};

struct Info {
    HDEVINFO h;

    ~Info() {
        if (h != INVALID_HANDLE_VALUE)
            SetupDiDestroyDeviceInfoList(h);
    }
};

struct Preparsed {
    PHIDP_PREPARSED_DATA p = nullptr;

    ~Preparsed() {
        if (p)
            HidD_FreePreparsedData(p);
    }
};

std::wstring lower(std::wstring s);
std::wstring deviceId(DEVINST node);
std::wstring busOf(DEVINST node);
std::wstring property(HDEVINFO set, SP_DEVINFO_DATA& dev, DWORD prop);
void inspect(HANDLE h, Interface& d);
bool compatibleBase(const Interface& d);
bool compatible(const Interface& d, Mode m);
HANDLE open(const std::wstring& p);
}
