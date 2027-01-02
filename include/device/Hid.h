#pragma once
#include "core/Protocol.h"
#include <windows.h>
#include <string>
#include <vector>

namespace aj159apexcontrol {
struct Interface {
    std::wstring path, name, instance, bus;
    unsigned vid = 0, pid = 0, page = 0, usage = 0, feature = 0, input = 0, output = 0, version = 0;
    bool attributes = false, caps = false;
    DWORD error = 0;
};

std::vector<Interface> enumerate(bool all = false);
bool matchesMode(const Interface&, Mode);

class OperationLock {
    HANDLE h_ = nullptr;

public:
    OperationLock();
    ~OperationLock();
    OperationLock(const OperationLock&) = delete;
    OperationLock& operator=(const OperationLock&) = delete;
};

class Hid final : public Transport {
    HANDLE h_ = INVALID_HANDLE_VALUE;
    Mode mode_;
    HANDLE event_ = nullptr;
    std::uint8_t expected_ = 0;
    void transfer(BtReport& b, bool writing, DWORD timeout);

public:
    explicit Hid(Mode mode = Mode::Receiver);
    Hid(Mode mode, const std::vector<Interface>& list);
    ~Hid() override;

    Mode mode() const noexcept override {
        return mode_;
    }

    Hid(const Hid&) = delete;
    Hid& operator=(const Hid&) = delete;
    void send(const Report&) override;
    Report receive() override;
    void delay(unsigned ms) override;
};
}
