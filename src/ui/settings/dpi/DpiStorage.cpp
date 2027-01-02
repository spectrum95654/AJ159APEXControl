#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

std::wstring dpiSettingsPath() {
    wchar_t root[32768]{};
    auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", root, static_cast<DWORD>(std::size(root)));
    if (!n || n >= std::size(root))
        return {};
    return (std::filesystem::path(root) / L"GDIEngineApps" / L"AjazzControl" / L"settings.ini")
        .wstring();
}

void saveDpiLimit(const State& s) {
    auto path = dpiSettingsPath();
    if (!path.empty())
        WritePrivateProfileStringW(L"UI", L"DpiLimit", std::to_wstring(s.limitIndex).c_str(),
                                   path.c_str());
}

}
