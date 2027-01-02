#include "window/MainWindowInternal.hpp"

// clang-format off
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
// clang-format on

using namespace aj159apexcontrol::mainwindow;

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int showCmd) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv)
        return 1;
    int result = 0;
    try {
        if (argc == 1) {
            result = gui(instance, showCmd);
            LocalFree(argv);
            return result;
        }
        int pos = 1;
        auto mode = Mode::Receiver;
        bool automatic = true;
        std::wstring cmd = argv[pos++];
        if (cmd == L"--usb" || cmd == L"--bluetooth" || cmd == L"--receiver") {
            automatic = false;
            mode = cmd == L"--usb"         ? Mode::Cable
                   : cmd == L"--bluetooth" ? Mode::Bluetooth
                                           : Mode::Receiver;
            if (pos >= argc)
                throw std::runtime_error("Falta comando.");
            cmd = argv[pos++];
        }
        if (cmd == L"--auto-clock" && pos == argc) {
            LocalFree(argv);
            return aj159apexcontrol::autoClock();
        }
        int hz = 0;
        const bool numeric = cmd == L"--set-rate" || cmd == L"--set-debounce" ||
                             cmd == L"--set-profile" || cmd == L"--set-dpi1";
        if (numeric) {
            if (pos + 1 != argc)
                throw std::runtime_error("Falta valor numérico.");
            wchar_t* end = nullptr;
            long n = wcstol(argv[pos], &end, 10);
            if (end == argv[pos] || *end || n < 1 || n > 65535)
                throw std::runtime_error("Valor inválido.");
            hz = static_cast<int>(n);
        } else if (pos != argc)
            throw std::runtime_error("Argumentos inválidos.");
        if (cmd == L"--version")
            write(L"AjazzControl " AJ_VERSION_WIDE L" (x64)");
        else if (cmd == L"--help")
            write(
                L"AjazzControl [--receiver | --usb | --bluetooth] comando: --sync-clock | --tft-info | --get-rate | --set-rate Hz | --list | --status | --get-d3 | --get-dpi | --get-buttons | --get-profile | --diagnostic-all | --set-debounce ms | --set-profile 1-8 | --set-dpi1 DPI | --mute-forward | --restore-forward | --firmware | --identity | --device-info | --version | --enable-clock-task | --disable-clock-task");
        else {
            if (automatic && cmd != L"--tft-info" && cmd != L"--sync-clock" && cmd != L"--list" &&
                cmd != L"--enable-clock-task" && cmd != L"--disable-clock-task") {
                const auto devices = aj159apexcontrol::detectDevices();
                if (!devices.active)
                    throw std::runtime_error(
                        "Sin transporte activo unico; especifica --receiver, --usb o --bluetooth.");
                mode = *devices.active;
            }
            write(aj159apexcontrol::execute(cmd, hz, mode));
        }
    } catch (const std::exception& e) {
        write(L"ERROR: " + widen(e.what()));
        result = 1;
    }
    LocalFree(argv);
    return result;
}
