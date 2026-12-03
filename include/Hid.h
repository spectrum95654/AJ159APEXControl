#pragma once
#include "Protocol.h"
#include <windows.h>
#include <string>
#include <vector>
namespace aj159apexcontrol {
struct Interface { std::wstring path; unsigned page,usage,feature,input,output,version; };
std::vector<Interface> enumerate();
class OperationLock {
    HANDLE h_=nullptr;
public:
    OperationLock(); ~OperationLock();
    OperationLock(const OperationLock&)=delete; OperationLock& operator=(const OperationLock&)=delete;
};
class Hid final: public Transport {
    HANDLE h_=INVALID_HANDLE_VALUE;
public:
    Hid(); ~Hid() override;
    Hid(const Hid&)=delete; Hid& operator=(const Hid&)=delete;
    void send(const Report&) override;
    Report receive() override;
    void delay(unsigned ms) override;
};
}
