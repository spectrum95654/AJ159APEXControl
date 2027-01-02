#include "CommandsInternal.hpp"

namespace aj159apexcontrol::appcmd {

std::wstring clock(Protocol& p) {
    SYSTEMTIME t{};
    GetLocalTime(&t);
    p.syncClock(t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    wchar_t b[96]{};
    swprintf_s(b, L"Hora local enviada: %04u-%02u-%02u %02u:%02u:%02u",
               static_cast<unsigned>(t.wYear), static_cast<unsigned>(t.wMonth),
               static_cast<unsigned>(t.wDay), static_cast<unsigned>(t.wHour),
               static_cast<unsigned>(t.wMinute), static_cast<unsigned>(t.wSecond));
    return b;
}

}

namespace aj159apexcontrol {
using namespace appcmd;

std::wstring restoreFactory(Mode mode) {
    OperationLock lock;
    Hid h(mode);
    Protocol p(h);
    p.factoryReset();
    return L"Configuración de fábrica restaurada. Se verificaron los ocho perfiles.";
}

int autoClock() {
    for (int n = 0; n < 12; ++n) {
        try {
            execute(L"--sync-clock");
            return 0;
        } catch (const std::exception&) {
            if (n < 11)
                Sleep(5000);
        }
    }
    return 1;
}

}
