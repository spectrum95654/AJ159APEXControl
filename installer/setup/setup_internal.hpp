#pragma once
// Declaraciones internas compartidas por los módulos de setup.
#include <windows.h>
#include <GDINativeHost.hpp>
#include <GDIRoundedCheckbox.hpp>
#include <GDIWindow.hpp>
#include <GDIGrid.hpp>
#include <GDIWidgets.hpp>
#include <GDIAction.hpp>
#include <GDIDialog.hpp>
#include <GDIToast.hpp>
#include <GDIList.hpp>
#include "ui/AppPalette.h"
#include "app/Automation.h"
#include "Version.h"
#pragma comment(                                                                                             \
    linker,                                                                                                  \
    "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#include <commctrl.h>
#include <shellapi.h>
#include <objbase.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <filesystem>
#include <string>
#include <stdexcept>
#include <fstream>
#include <thread>
#include <array>
#include <vector>
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
namespace rounded_checkbox = gdi_engine::rounded_checkbox;

namespace setup_app {
inline constexpr wchar_t product[] = L"AjazzControl";
inline constexpr wchar_t regpath[] = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\AjazzControl";
inline constexpr wchar_t appname[] = L"AjazzControl.exe";
inline constexpr wchar_t setupname[] = L"AjazzControl_Setup.exe";
inline constexpr wchar_t stagingname[] = L"AjazzControl.new";
inline constexpr wchar_t app_window[] = L"AjazzControlWindow";
inline constexpr wchar_t setup_class[] = L"AjazzControlSetup";
inline constexpr wchar_t temp_prefix[] = L"AjazzControl-Uninstall-";
inline constexpr wchar_t gate_name[] = L"Global\\AjazzControl.Setup";
inline constexpr int icon_id = 101, payload_id = 201; // Ver installer/embed.cmake.

struct Handle {
    HANDLE h{};

    ~Handle();
};

void check(HRESULT h, const char *msg);
void win(bool ok, const char *msg);
std::wstring known(REFKNOWNFOLDERID id);
fs::path self();
fs::path dest();
bool temporary_uninstaller(const fs::path &p);

// SID de la cuenta cuya tarea de reloj gestiona la instalación; vacío si no hay instalación.
std::wstring owner();
void reg(const std::wstring &user);
void shortcut(const fs::path &p, bool create);
fs::path startmenu();
fs::path desktop();

// Cierre ordenado: nunca termina por la fuerza un proceso que puede estar escribiendo por HID.
void stop_apps(const std::wstring &user);
void payload();
bool launch_unelevated();

inline constexpr UINT stage_message = WM_APP + 99;
inline HWND setup_window{};

void stage(unsigned percent, const wchar_t *text);
void install(bool desktop_link, bool launch);
void uninstall();

inline Handle gate;
inline std::wstring display_path;
inline HWND opts[2]{};
inline HFONT font{};
inline bool owns_font = false;
inline bool removing = false;
inline bool defaults[2]{true, true};
inline int result = 2;
inline std::thread operation;
inline std::string operation_error;
inline bool operation_ok = false;

std::wstring error_text(const char *s);
void error(HWND h, const char *s);
HWND ctl(HWND h, const wchar_t *c, const wchar_t *t, DWORD style, int x, int y, int w, int z, int id);

inline gdi_engine::WindowHeader header;
inline gdi_engine::FloatingNotice credits;
inline HWND log_view{}, progress{}, install_button{}, remove_button{}, close_button{};
inline HICON header_icon{};
inline std::vector<gdi_engine::LogRecord> records;
inline bool dark = false, operation_remove = false;
inline constexpr int remove_id = 200, theme_id = 201, credits_id = 202;

bool read_log(void *, int row, gdi_engine::LogRecord &rec) noexcept;
void log(gdi_engine::LogSeverity severity, const wchar_t *text);
HWND action(HWND h, int id, const wchar_t *label, gdi_engine::Action glyph, gdi_engine::ActionRole role,
            int x, int w);
void enabled(bool value);
void show_credits(HWND h);
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);
}
