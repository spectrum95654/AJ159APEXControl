#include "HidInternal.hpp"

namespace aj159apexcontrol::hid_detail {

[[noreturn]] void fail(const char* what, DWORD error) {
    throw std::runtime_error(std::string(what) + " (Win32 " + std::to_string(error) + ")");
}

std::wstring lower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) {
        return static_cast<wchar_t>(std::towlower(c));
    });
    return s;
}

std::wstring deviceId(DEVINST node) {
    wchar_t id[MAX_DEVICE_ID_LEN]{};
    return CM_Get_Device_IDW(node, id, MAX_DEVICE_ID_LEN, 0) == CR_SUCCESS ? id : L"";
}

std::wstring busOf(DEVINST node) {
    bool usb = false, bt = false, ble = false;
    for (unsigned i = 0; i < 24; ++i) {
        const auto id = lower(deviceId(node));
        if (id.rfind(L"bthle", 0) == 0)
            ble = true;
        if (id.rfind(L"bthenum\\", 0) == 0 || id.rfind(L"bth\\", 0) == 0 ||
            id.rfind(L"bthhf", 0) == 0)
            bt = true;
        if (id.rfind(L"usb\\", 0) == 0)
            usb = true;
        DEVINST parent{};
        if (CM_Get_Parent(&parent, node, 0) != CR_SUCCESS)
            break;
        node = parent;
    }
    return ble ? L"Bluetooth LE" : bt ? L"Bluetooth" : usb ? L"USB" : L"Desconocido";
}

std::wstring property(HDEVINFO set, SP_DEVINFO_DATA& dev, DWORD prop) {
    wchar_t buf[512]{};
    DWORD type = 0;
    return SetupDiGetDeviceRegistryPropertyW(set, &dev, prop, &type, reinterpret_cast<PBYTE>(buf),
                                             sizeof(buf), nullptr) &&
                   type == REG_SZ
               ? std::wstring(buf)
               : L"";
}

void inspect(HANDLE h, Interface& d) {
    HIDD_ATTRIBUTES a{};
    a.Size = sizeof(a);
    if (HidD_GetAttributes(h, &a)) {
        d.attributes = true;
        d.vid = a.VendorID;
        d.pid = a.ProductID;
        d.version = a.VersionNumber;
    }
    wchar_t product[128]{};
    if (HidD_GetProductString(h, product, sizeof(product)) && product[0])
        d.name = product;
    Preparsed p;
    if (!HidD_GetPreparsedData(h, &p.p)) {
        d.error = GetLastError();
        return;
    }
    HIDP_CAPS c{};
    if (HidP_GetCaps(p.p, &c) != HIDP_STATUS_SUCCESS)
        return;
    d.caps = true;
    d.page = c.UsagePage;
    d.usage = c.Usage;
    d.feature = c.FeatureReportByteLength;
    d.input = c.InputReportByteLength;
    d.output = c.OutputReportByteLength;
}

}
