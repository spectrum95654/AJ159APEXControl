#pragma once
// Declaraciones internas de las tareas programadas.
#include "app/Automation.h"
#include <windows.h>
#include <taskschd.h>
#include <sddl.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstdio>
#include <new>

namespace aj159apexcontrol::automation {
using Microsoft::WRL::ComPtr;
void check(HRESULT hr, const char* what);

struct Com {
    Com() {
        check(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), "Inicializar COM");
    }

    ~Com() {
        CoUninitialize();
    }
};

struct Bstr {
    BSTR v;

    explicit Bstr(const std::wstring& s) : v(SysAllocString(s.c_str())) {
        if (!v)
            throw std::bad_alloc();
    }

    ~Bstr() {
        SysFreeString(v);
    }

    Bstr(const Bstr&) = delete;
    Bstr& operator=(const Bstr&) = delete;
};

struct Handle {
    HANDLE v = nullptr;

    ~Handle() {
        if (v)
            CloseHandle(v);
    }
};

struct LocalString {
    LPWSTR v = nullptr;

    ~LocalString() {
        if (v)
            LocalFree(v);
    }
};

std::wstring processSid(HANDLE process);
std::wstring sid();
void validateSid(const std::wstring& value);
std::wstring exePath();
std::wstring xml(const std::wstring& s);

struct Scheduler {
    Com com;
    ComPtr<ITaskService> service;
    ComPtr<ITaskFolder> folder;
    std::wstring user, name;

    explicit Scheduler(const std::wstring& owner)
        : user(owner), name(L"AjazzControl-Reloj-" + owner) {
        validateSid(user);
        check(CoCreateInstance(CLSID_TaskScheduler, nullptr, CLSCTX_INPROC_SERVER,
                               IID_PPV_ARGS(service.GetAddressOf())),
              "Abrir Programador de tareas");
        VARIANT empty{};
        check(service->Connect(empty, empty, empty, empty), "Conectar Programador");
        Bstr root(L"\\");
        check(service->GetFolder(root.v, folder.GetAddressOf()), "Abrir carpeta de tareas");
    }
};

void checkLegacyTask(Scheduler& s);
void registerClockTask(const std::wstring& p, const std::wstring& userSid, bool installer);
}
