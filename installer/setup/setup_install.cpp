#include "setup_internal.hpp"

namespace setup_app {

void stop_apps(const std::wstring& user) {
    const char* busy =
        "AjazzControl está ocupado; espere a que termine, ciérrelo y vuelva a intentar";
    for (HWND w; (w = FindWindowW(app_window, nullptr)) != nullptr;) {
        // Deshabilitada = hay un diálogo modal: no destruir la ventana por debajo de él.
        win(IsWindowEnabled(w) != FALSE,
            "Cierre el diálogo abierto en AjazzControl y vuelva a intentar");
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        Handle process{OpenProcess(SYNCHRONIZE, FALSE, pid)};
        if (!process.h && !IsWindow(w))
            continue;
        win(process.h != nullptr, busy);
        // La aplicación rechaza WM_CLOSE mientras carga o transfiere a la pantalla TFT.
        PostMessageW(w, WM_CLOSE, 0, 0);
        win(WaitForSingleObject(process.h, 10000) == WAIT_OBJECT_0, busy);
    }
    if (user.empty())
        return;
    for (int i = 0; aj159apexcontrol::clockTaskRunningForUser(user); ++i) {
        win(i < 100,
            "La sincronización del reloj sigue en curso; espere un minuto y vuelva a intentar");
        Sleep(100);
    }
}

void payload() {
    auto r = FindResourceW(nullptr, MAKEINTRESOURCEW(payload_id), RT_RCDATA);
    win(r != nullptr, "Recurso ejecutable");
    auto h = LoadResource(nullptr, r);
    auto p = LockResource(h);
    auto n = SizeofResource(nullptr, r);
    win(p && n > 64, "Carga ejecutable");
    auto tmp = dest() / stagingname;
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f.write(static_cast<const char*>(p), n);
        f.close();
        win(bool(f), "Escribir ejecutable");
    }
    if (!MoveFileExW(tmp.c_str(), (dest() / appname).c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp.c_str());
        throw std::runtime_error("Sustituir ejecutable; cierre las instancias restantes");
    }
}

// El instalador está elevado; la aplicación debe abrirse con el token normal del escritorio.
bool launch_unelevated() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetShellWindow(), &pid);
    if (!pid)
        return false;
    Handle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)};
    Handle shell, primary;
    if (!process.h || !OpenProcessToken(process.h, TOKEN_DUPLICATE, &shell.h) ||
        !DuplicateTokenEx(shell.h,
                          TOKEN_QUERY | TOKEN_ASSIGN_PRIMARY | TOKEN_DUPLICATE |
                              TOKEN_ADJUST_DEFAULT | TOKEN_ADJUST_SESSIONID,
                          nullptr, SecurityImpersonation, TokenPrimary, &primary.h))
        return false;
    const auto exe = dest() / appname;
    std::wstring command = L"\"" + exe.wstring() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessWithTokenW(primary.h, 0, exe.c_str(), command.data(), 0, nullptr,
                                 dest().c_str(), &si, &pi))
        return false;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

void stage(unsigned percent, const wchar_t* text) {
    if (setup_window)
        PostMessageW(setup_window, stage_message, percent, reinterpret_cast<LPARAM>(text));
}

void install(bool desktop_link, bool launch) {
    stage(5, L"Verificando instalación…");
    auto user = owner();
    if (user.empty())
        user = aj159apexcontrol::interactiveUserSid();
    if (fs::exists(fs::path(known(FOLDERID_ProgramFiles)) / L"AJ159APEXControl" /
                   L"AJ159APEXControl.exe"))
        throw std::runtime_error(
            "Desinstala AJ159APEXControl v0.2.6 antes de instalar AjazzControl. "
            "Se conservarán tus archivos de configuración antiguos.");
    aj159apexcontrol::verifyNoLegacyClockTaskForUser(user);
    stage(15, L"Cerrando AjazzControl…");
    stop_apps(user);
    fs::create_directories(dest());
    stage(35, L"Copiando ejecutable…");
    payload();
    if (_wcsicmp(self().c_str(), (dest() / setupname).c_str()) != 0)
        fs::copy_file(self(), dest() / setupname, fs::copy_options::overwrite_existing);
    stage(60, L"Configurando accesos directos y registro…");
    shortcut(startmenu(), true);
    shortcut(desktop(), desktop_link);
    reg(user);
    stage(80, L"Activando la sincronización automática del reloj…");
    aj159apexcontrol::enableClockTaskForUser((dest() / appname).wstring(), user);
    if (launch) {
        stage(95, L"Abriendo AjazzControl…");
        if (!launch_unelevated())
            stage(95, L"No se pudo abrir AjazzControl; ábrelo desde el menú Inicio.");
    }
}

void uninstall() {
    stage(5, L"Cerrando AjazzControl…");
    const auto user = owner();
    stop_apps(user);
    stage(30, L"Eliminando la tarea de reloj y los accesos directos…");
    if (!user.empty())
        aj159apexcontrol::disableClockTaskForUser(user);
    shortcut(startmenu(), false);
    shortcut(desktop(), false);
    stage(65, L"Eliminando archivos instalados…");
    std::error_code e;
    for (auto n : {appname, setupname, stagingname}) {
        fs::remove(dest() / n, e);
        if (e)
            throw std::runtime_error("Eliminar archivo instalado");
    }
    fs::remove(dest(), e); // Nunca se borran archivos desconocidos ni preferencias.
    auto r = RegDeleteTreeW(HKEY_LOCAL_MACHINE, regpath);
    win(r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND, "Eliminar registro");
}
}
