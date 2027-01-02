#include "setup_internal.hpp"

namespace setup_app {

void check(HRESULT h, const char* msg) {
    if (FAILED(h))
        throw std::runtime_error(msg);
}

void win(bool ok, const char* msg) {
    if (!ok)
        throw std::runtime_error(msg);
}

std::wstring known(REFKNOWNFOLDERID id) {
    PWSTR p{};
    check(SHGetKnownFolderPath(id, 0, nullptr, &p), "Carpeta de Windows");
    std::wstring r(p);
    CoTaskMemFree(p);
    return r;
}

fs::path self() {
    std::wstring s(32768, L'\0');
    auto n = GetModuleFileNameW(nullptr, s.data(), static_cast<DWORD>(s.size()));
    win(n && n < s.size(), "Ruta instalador");
    s.resize(n);
    return s;
}

fs::path dest() {
    return fs::path(known(FOLDERID_ProgramFiles)) / product;
}

bool temporary_uninstaller(const fs::path& p) {
    return p.parent_path().parent_path() == fs::path(known(FOLDERID_ProgramFiles)) &&
           p.parent_path().filename().wstring().rfind(temp_prefix, 0) == 0;
}

std::wstring owner() {
    wchar_t s[256]{};
    DWORD n = sizeof(s);
    auto r = RegGetValueW(HKEY_LOCAL_MACHINE, regpath, L"ClockUserSid",
                          RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, nullptr, s, &n);
    if (r == ERROR_FILE_NOT_FOUND || r == ERROR_PATH_NOT_FOUND)
        return {};
    win(r == ERROR_SUCCESS, "Leer cuenta de sincronización");
    return s;
}

void reg(const std::wstring& user) {
    HKEY k{};
    win(RegCreateKeyExW(HKEY_LOCAL_MACHINE, regpath, 0, nullptr, 0, KEY_SET_VALUE | KEY_WOW64_64KEY,
                        nullptr, &k, nullptr) == ERROR_SUCCESS,
        "Registro desinstalador");
    auto set = [&](const wchar_t* n, const std::wstring& v) {
        return RegSetValueExW(k, n, 0, REG_SZ, reinterpret_cast<const BYTE*>(v.c_str()),
                              static_cast<DWORD>((v.size() + 1) * sizeof(wchar_t))) ==
               ERROR_SUCCESS;
    };
    bool ok = set(L"DisplayName", product) && set(L"DisplayVersion", AJ_VERSION_WIDE) &&
              set(L"Publisher", L"Spectrum Engineer Technologies") &&
              set(L"InstallLocation", dest().wstring()) &&
              set(L"DisplayIcon", (dest() / appname).wstring()) &&
              set(L"UninstallString", L"\"" + (dest() / setupname).wstring() + L"\" --uninstall") &&
              set(L"ClockUserSid", user);
    DWORD one = 1;
    ok = ok &&
         RegSetValueExW(k, L"NoModify", 0, REG_DWORD, reinterpret_cast<BYTE*>(&one), sizeof(one)) ==
             ERROR_SUCCESS &&
         RegSetValueExW(k, L"NoRepair", 0, REG_DWORD, reinterpret_cast<BYTE*>(&one), sizeof(one)) ==
             ERROR_SUCCESS;
    RegCloseKey(k);
    win(ok, "Registrar desinstalacion");
}

void shortcut(const fs::path& p, bool create) {
    if (!create) {
        std::error_code e;
        fs::remove(p, e);
        if (e)
            throw std::runtime_error("Eliminar acceso directo");
        return;
    }
    ComPtr<IShellLinkW> l;
    check(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                           IID_PPV_ARGS(l.GetAddressOf())),
          "Acceso directo");
    check(l->SetPath((dest() / appname).c_str()), "Ruta acceso directo");
    check(l->SetWorkingDirectory(dest().c_str()), "Directorio acceso directo");
    ComPtr<IPersistFile> f;
    check(l.As(&f), "Persistencia acceso directo");
    check(f->Save(p.c_str(), TRUE), "Guardar acceso directo");
}

fs::path startmenu() {
    return fs::path(known(FOLDERID_CommonPrograms)) / L"AjazzControl.lnk";
}

fs::path desktop() {
    return fs::path(known(FOLDERID_PublicDesktop)) / L"AjazzControl.lnk";
}
}
