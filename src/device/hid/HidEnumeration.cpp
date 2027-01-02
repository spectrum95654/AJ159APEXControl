#include "HidInternal.hpp"

namespace aj159apexcontrol::hid_detail {

bool compatibleBase(const Interface& d) {
    return d.attributes && d.caps && d.vid == 0x3151 && d.pid == 0x5007 && d.page == 0xFFFF &&
           d.usage == 2 && d.feature == 65 && d.bus != L"Bluetooth" && d.bus != L"Bluetooth LE" &&
           lower(d.path).find(L"vid_3151&pid_5007") != std::wstring::npos;
}

bool compatible(const Interface& d, Mode m) {
    if (m == Mode::Receiver)
        return compatibleBase(d);
    if (!d.attributes || !d.caps || d.vid != 0x3151)
        return false;
    if (m == Mode::Cable)
        return d.pid == 0x4026 && d.bus == L"USB" && d.page == 0xFFFF && d.usage == 2 &&
               d.feature == 65;
    return d.pid == 0x402C && d.bus == L"Bluetooth LE" && d.page == 0xFF55 && d.usage == 0x0202 &&
           d.feature == 0 && d.input == 66 && d.output == 66;
}

HANDLE open(const std::wstring& p) {
    return CreateFileW(p.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0,
                       nullptr);
}

}

namespace aj159apexcontrol {
using namespace hid_detail;

std::vector<Interface> enumerate(bool all) {
    GUID guid{};
    HidD_GetHidGuid(&guid);
    Info list{SetupDiGetClassDevsW(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE)};
    if (list.h == INVALID_HANDLE_VALUE)
        fail("Enumerar HID");
    std::vector<Interface> result;
    for (DWORD i = 0;; ++i) {
        SP_DEVICE_INTERFACE_DATA item{};
        item.cbSize = sizeof(item);
        if (!SetupDiEnumDeviceInterfaces(list.h, nullptr, &guid, i, &item)) {
            const auto err = GetLastError();
            if (err == ERROR_NO_MORE_ITEMS)
                break;
            fail("Enumerar interfaz", err);
        }
        DWORD needed = 0;
        SetupDiGetDeviceInterfaceDetailW(list.h, &item, nullptr, 0, &needed, nullptr);
        if (needed < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W))
            continue;
        std::vector<unsigned char> mem(needed);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(mem.data());
        detail->cbSize = sizeof(*detail);
        SP_DEVINFO_DATA dev{};
        dev.cbSize = sizeof(dev);
        if (!SetupDiGetDeviceInterfaceDetailW(list.h, &item, detail, needed, nullptr, &dev))
            continue;
        Interface d{};
        d.path = detail->DevicePath;
        if (!all && lower(d.path).find(L"3151") == std::wstring::npos)
            continue;
        d.instance = deviceId(dev.DevInst);
        d.bus = busOf(dev.DevInst);
        d.name = property(list.h, dev, SPDRP_FRIENDLYNAME);
        if (d.name.empty())
            d.name = property(list.h, dev, SPDRP_DEVICEDESC);
        Handle h{open(d.path)};
        if (h.h != INVALID_HANDLE_VALUE)
            inspect(h.h, d);
        else
            d.error = GetLastError();
        if (all || compatible(d, Mode::Receiver) || compatible(d, Mode::Cable) ||
            compatible(d, Mode::Bluetooth))
            result.push_back(std::move(d));
    }
    return result;
}

bool matchesMode(const Interface& d, Mode m) {
    return compatible(d, m);
}

}
