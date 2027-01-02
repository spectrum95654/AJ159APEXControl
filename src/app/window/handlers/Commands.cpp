#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

void show(const std::wstring& s) {
    if (s.empty())
        return;
    auto owner = GetAncestor(combo, GA_ROOT);
    if (!owner)
        return;
    const bool error = s.rfind(L"ERROR:", 0) == 0;
    if (error || s.size() > 240) {
        notice.close();
        aj159apexcontrol::uiMessage(owner, s.c_str(), L"AjazzControl",
                                    MB_OK | (error ? MB_ICONERROR : MB_ICONINFORMATION));
        return;
    }
    FloatingNoticeConfig c{};
    c.title = L"AjazzControl";
    c.message = s.c_str();
    c.position = NoticePosition::TopRight;
    c.duration_ms = 3500;
    c.auto_height = true;
    notice.show(owner, c);
}

void write(const std::wstring& s) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!h || h == INVALID_HANDLE_VALUE) {
        if (!AttachConsole(ATTACH_PARENT_PROCESS))
            return;
        h = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    if (!h || h == INVALID_HANDLE_VALUE)
        return;
    std::wstring line = s + L"\r\n";
    DWORD mode = 0, n = 0;
    if (GetConsoleMode(h, &mode)) {
        WriteConsoleW(h, line.data(), static_cast<DWORD>(line.size()), &n, nullptr);
        return;
    }
    const auto b = aj159apexcontrol::utf8(line);
    if (!b.empty())
        WriteFile(h, b.data(), static_cast<DWORD>(b.size()), &n, nullptr);
}

void selectRate(int hz) {
    const auto count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    const auto text = std::to_wstring(hz);
    const auto index = hz > 0 ? SendMessageW(combo, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                             reinterpret_cast<LPARAM>(text.c_str()))
                              : CB_ERR;
    SendMessageW(combo, CB_SETCURSEL,
                 index >= 0 && index < count ? static_cast<WPARAM>(index) : static_cast<WPARAM>(-1),
                 0);
}

void perform(const wchar_t* cmd, int hz) {
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    const std::wstring_view command(cmd);
    const bool readsBattery = command == L"--device-info" || command == L"--status" ||
                              command == L"--diagnostic" || command == L"--diagnostic-all";
    try {
        int observedRate = 0;
        std::optional<unsigned> observedBattery;
        auto result = aj159apexcontrol::execute(cmd, hz, selectedMode(), &observedRate,
                                                readsBattery ? &observedBattery : nullptr);
        if (readsBattery)
            showBattery(observedBattery);
        if (observedRate)
            selectRate(observedRate);
        show(result);
    } catch (const std::exception& e) {
        if (readsBattery)
            showBattery(std::nullopt);
        if (std::wstring_view(cmd) == L"--get-rate" || std::wstring_view(cmd) == L"--set-rate")
            selectRate(0);
        show(L"ERROR: " + widen(e.what()));
    }
    SetCursor(old);
}

// One attempt per GUI launch, independent of the selected mouse transport.
// The scheduled --auto-clock path retains its existing bounded retry policy.
void syncGuiClock() {
    try {
        aj159apexcontrol::execute(L"--sync-clock");
    } catch (const std::exception&) {}
}

}
