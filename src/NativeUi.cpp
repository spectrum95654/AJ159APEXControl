#include "NativeUi.h"
#include <dwmapi.h>

// The MSVC linker merges this dependency into the executable's existing
// manifest (including its asInvoker UAC setting). No sidecar is required.
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace aj159apexcontrol {
namespace {
struct FontContext {
    HFONT normal;
    HFONT heading;
    HWND headingControl;
    HWND monospaceControl;
};
BOOL CALLBACK applyFont(HWND child, LPARAM param) noexcept {
    const auto& context = *reinterpret_cast<const FontContext*>(param);
    if (child != context.monospaceControl) {
        const auto font = child == context.headingControl ? context.heading : context.normal;
        SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    return TRUE;
}
}
WindowFonts::WindowFonts() noexcept {
    NONCLIENTMETRICSW metrics{};
    metrics.cbSize = sizeof(metrics);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0)) {
        normal_ = CreateFontIndirectW(&metrics.lfMessageFont);
        auto heading = metrics.lfMessageFont;
        heading.lfWeight = FW_SEMIBOLD;
        heading_ = CreateFontIndirectW(&heading);
    }
}
WindowFonts::~WindowFonts() {
    if (heading_) DeleteObject(heading_);
    if (normal_) DeleteObject(normal_);
}
void WindowFonts::apply(HWND window, HWND heading, HWND monospace) const noexcept {
    const auto normal = normal_ ? normal_ : reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    FontContext context{normal, heading_ ? heading_ : normal, heading, monospace};
    EnumChildWindows(window, applyFont, reinterpret_cast<LPARAM>(&context));
}
void preferRoundedCorners(HWND window) noexcept {
    // Attribute 33 / preference 2: DWMWA_WINDOW_CORNER_PREFERENCE / DWMWCP_ROUND.
    // These documented values also compile with older Windows 10 SDK headers.
    constexpr DWORD cornerPreference = 33;
    constexpr DWORD round = 2;
    // Windows 10 rejects this attribute; leave the native frame unchanged.
    (void)DwmSetWindowAttribute(window, cornerPreference, &round, sizeof(round));
}
}
