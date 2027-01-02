#include "HidInternal.hpp"

namespace aj159apexcontrol {
using namespace hid_detail;

OperationLock::OperationLock() {
    h_ = CreateMutexW(nullptr, FALSE, L"Local\\AJ159APEXControl-3151-5007-v1");
    if (!h_)
        fail("Crear exclusión HID");
    const auto r = WaitForSingleObject(h_, 0);
    if (r != WAIT_OBJECT_0 && r != WAIT_ABANDONED) {
        CloseHandle(h_);
        h_ = nullptr;
        throw std::runtime_error("Otra operación AjazzControl está activa en esta sesión.");
    }
}

OperationLock::~OperationLock() {
    if (h_) {
        ReleaseMutex(h_);
        CloseHandle(h_);
    }
}

}
