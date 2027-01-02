#include "HidInternal.hpp"

namespace aj159apexcontrol {
using namespace hid_detail;

Hid::Hid(Mode mode) : Hid(mode, enumerate()) {
}

Hid::Hid(Mode mode, const std::vector<Interface>& list) : mode_(mode) {
    Interface actual{};
    unsigned count = 0;
    for (const auto& d : list)
        if (compatible(d, mode)) {
            actual = d;
            ++count;
        }
    if (count != 1)
        throw std::runtime_error(
            "Conecta exactamente un AJAZZ compatible en el modo seleccionado y cierra el configurador oficial.");
    Handle h{mode == Mode::Bluetooth
                 ? CreateFileW(actual.path.c_str(), GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                               FILE_FLAG_OVERLAPPED, nullptr)
                 : open(actual.path)};
    if (h.h == INVALID_HANDLE_VALUE)
        fail("Abrir HID");
    actual.attributes = false;
    actual.caps = false;
    inspect(h.h, actual);
    if (!compatible(actual, mode))
        throw std::runtime_error("La interfaz cambió antes de abrirla.");
    if (mode == Mode::Bluetooth) {
        event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!event_)
            fail("Crear evento HID");
    }
    h_ = h.h;
    h.h = INVALID_HANDLE_VALUE;
}

Hid::~Hid() {
    if (h_ != INVALID_HANDLE_VALUE)
        CloseHandle(h_);
    if (event_)
        CloseHandle(event_);
}

void Hid::transfer(BtReport& b, bool writing, DWORD timeout) {
    if (!ResetEvent(event_))
        fail("Reiniciar evento HID");
    OVERLAPPED ov{};
    ov.hEvent = event_;
    DWORD n = 0;
    BOOL ok = writing ? WriteFile(h_, b.data(), static_cast<DWORD>(b.size()), &n, &ov)
                      : ReadFile(h_, b.data(), static_cast<DWORD>(b.size()), &n, &ov);
    if (!ok) {
        const DWORD err = GetLastError();
        if (err != ERROR_IO_PENDING)
            fail("I/O Bluetooth", err);
        if (WaitForSingleObject(event_, timeout) != WAIT_OBJECT_0) {
            CancelIoEx(h_, &ov);
            GetOverlappedResult(h_, &ov, &n, TRUE);
            throw std::runtime_error("Tiempo límite Bluetooth; operación cancelada.");
        }
        if (!GetOverlappedResult(h_, &ov, &n, FALSE))
            fail("Completar I/O Bluetooth");
    }
    if (n != b.size())
        throw std::runtime_error("Reporte Bluetooth incompleto.");
}

void Hid::send(const Report& p) {
    if (mode_ == Mode::Bluetooth) {
        expected_ = p[1];
        auto b = packBluetooth(p);
        transfer(b, true, 1000);
        return;
    }
    auto copy = p;
    if (!HidD_SetFeature(h_, copy.data(), static_cast<ULONG>(copy.size())))
        fail("HidD_SetFeature");
}

Report Hid::receive() {
    Report p{};
    if (mode_ == Mode::Bluetooth) {
        const auto start = GetTickCount64();
        for (unsigned i = 0; i < 16; ++i) {
            const auto elapsed = GetTickCount64() - start;
            if (elapsed >= 1800)
                break;
            BtReport b{};
            transfer(b, false, static_cast<DWORD>(1800 - elapsed));
            if (auto response = unpackBluetoothReply(b, expected_))
                return *response;
        }

        throw std::runtime_error("Sin respuesta Bluetooth compatible.");
    }
    if (!HidD_GetFeature(h_, p.data(), static_cast<ULONG>(p.size())))
        fail("HidD_GetFeature");
    return p;
}

void Hid::delay(unsigned ms) {
    Sleep(ms);
}

}
