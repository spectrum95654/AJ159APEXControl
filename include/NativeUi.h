#pragma once
#include <windows.h>

namespace aj159apexcontrol {
// Uses the system's native non-client message font. The owner must outlive
// the window and its controls; no font is allocated on command-line paths.
class WindowFonts final {
public:
    WindowFonts() noexcept;
    ~WindowFonts();
    WindowFonts(const WindowFonts&) = delete;
    WindowFonts& operator=(const WindowFonts&) = delete;
    void apply(HWND window, HWND heading = nullptr, HWND monospace = nullptr) const noexcept;
private:
    HFONT normal_ = nullptr;
    HFONT heading_ = nullptr;
};

// A best-effort preference, ignored by Windows versions without rounded corners.
void preferRoundedCorners(HWND window) noexcept;
}
