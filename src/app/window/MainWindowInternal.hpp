#pragma once
// Estado y declaraciones internas de la ventana principal.
#include "Version.h"
#include "core/Text.h"
#include "app/App.h"
#include "app/Automation.h"
#include "core/Protocol.h"
#include "ui/Settings.h"
#include "ui/ExtraUi.h"
#include "ui/Resource.h"
#include "device/DeviceManager.h"
#include "ui/UiDialog.h"
#include "ui/EditorPage.h"
#include "GDIWindow.hpp"
#include "GDITheme.hpp"
#include "ui/AppPalette.h"
#include "GDIAction.hpp"
#include "GDIControls.hpp"
#include "GDIDropdown.hpp"
#include "GDIScrollBar.hpp"
#include "GDIList.hpp"
#include "GDIGrid.hpp"
#include "GDIDialog.hpp"
#include "GDIToast.hpp"
#include "GDILoading.hpp"
#include "GDIPopup.hpp"
#include "GDIPredator.hpp"
#include "GDIResources.hpp"
#include <thread>
#include <filesystem>
#include <windows.h>
#include <dbt.h>
#include <hidsdi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <vector>
#include <array>
#include <sstream>
#include <string>
#include <string_view>
#include <algorithm>
#include <cwchar>
#include <exception>
#include <utility>

namespace aj159apexcontrol::mainwindow {
using aj159apexcontrol::widen;
inline constexpr int Apply = 102, Rate = 108, ModeBox = 118, FactoryReset = IDC_FACTORY_RESET,
                     RefreshButton = 130, RateLabel = 131, Credits = 132, TransportLabel = 135;
using aj159apexcontrol::Mode;
inline HWND combo = nullptr, connection = nullptr, batteryLabel = nullptr, dpiLabel = nullptr,
            lodLabel = nullptr;
inline constexpr int CompactWidth = 800, SidebarWidth = 132, ClientHeight = 480;
inline constexpr int NavBase = 150, ThemeButton = 156, ProfileBox = 157, PageHint = 158,
                     ScrollId = 160;
// Orden visual del menú -> índice de página.
inline constexpr int navOrder[] = {0, 3, 4, 1, 2};
using namespace gdi_engine;
using aj159apexcontrol::EditorPage;
inline WindowHeader header;
inline FloatingNotice notice;
inline ScrollBar pageScroll;
inline std::array<EditorPage, 5> pages{};
inline HWND viewport = nullptr, profileBox = nullptr, pageHint = nullptr;
inline HFONT uiFont = nullptr;
inline bool dark = false, baseAvailable = false, refreshing = false, created = false,
            loading = true;
inline std::thread startupWorker;
inline aj159apexcontrol::Devices startupDevices, headerDevices;
inline std::wstring startupError;
inline HWND metricsWindow = nullptr, brandWindow = nullptr;
inline bool refreshAfterStartup = false;
inline constexpr UINT StartupFinished = WM_APP + 3, StartupPhase = WM_APP + 4;
inline const wchar_t* startupLabel = L"Sincronizando reloj TFT…";
RECT loadingRing(HWND w);
inline int currentPage = 0;
inline std::optional<unsigned> observedProfile;
inline std::wstring settingsPath;
using aj159apexcontrol::appTheme;
bool tftBusy();
std::wstring themePath() noexcept;
void themeIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void*);
void infoIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper, void*);
inline constexpr const wchar_t* navNames[] = {L"Botones", L"DPI", L"Parámetros", L"Macros", L"TFT"};
inline constexpr Glyph navGlyphs[] = {Glyph::Mouse, Glyph::Gauge, Glyph::Wrench, Glyph::Report,
                                      Glyph::Monitor};
bool createNavigation(HWND w);
void selectNavigation(HWND w);
inline HDEVNOTIFY notifications = nullptr;
inline std::optional<Mode> active;
inline constexpr UINT Refresh = WM_APP + 1, Startup = WM_APP + 2;
Mode selectedMode();
void showBattery(std::optional<unsigned> value);
void showDpiLod(const aj159apexcontrol::Devices& d);
LRESULT CALLBACK metricsProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR);
bool refreshDevices(HWND w, bool manualStatus = false,
                    const aj159apexcontrol::Devices* prepared = nullptr);
void show(const std::wstring& s);
void write(const std::wstring& s);
HWND control(HWND parent, LPCWSTR type, LPCWSTR text, DWORD style, int x, int y, int w, int h,
             int id = 0, DWORD ex = 0);
void selectRate(int hz);
void perform(const wchar_t* cmd, int hz = 0);
// One attempt per GUI launch, independent of the selected mouse transport.
// The scheduled --auto-clock path retains its existing bounded retry policy.
void syncGuiClock();
void invalidateMousePages();
void showControl(HWND w, int id, bool visible);
void updatePage(HWND w);
void positionPage();
LRESULT CALLBACK brandProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR);
void layout(HWND w);
LRESULT CALLBACK viewportProc(HWND w, UINT m, WPARAM wp, LPARAM lp);
LRESULT CALLBACK wnd(HWND w, UINT m, WPARAM wp, LPARAM lp);
bool editorGridChild(HWND h);
int gui(HINSTANCE instance, int showCmd);

// Acciones de WindowProc.cpp
LRESULT onCreate(HWND w);
LRESULT onStartup(HWND w);
LRESULT onStartupFinished(HWND w);
LRESULT onCommand(HWND w, UINT m, WPARAM wp, LPARAM lp);
LRESULT onNavigate(HWND w, int id);
LRESULT onProfileChanged(HWND w);
LRESULT onRateChanged(HWND w);
LRESULT onApplyRate();
LRESULT onFactoryReset(HWND w);
LRESULT onPageStatus(WPARAM wp, LPARAM lp);
LRESULT onPaint(HWND w);
LRESULT showCredits();

}
