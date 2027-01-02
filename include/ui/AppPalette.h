#pragma once
// Paleta propia (grafito + turquesa) compartida por la aplicación y el instalador.
#include "GDITheme.hpp"

namespace aj159apexcontrol {
inline gdi_engine::Theme appTheme(bool isDark) {
    auto t = gdi_engine::window_theme(isDark);
    if (isDark) {
        t.background = RGB(19, 22, 26);
        t.surface = RGB(29, 34, 40);
        t.border = RGB(50, 58, 67);
        t.accent = RGB(52, 211, 186);
        t.selected = RGB(22, 62, 58);
    } else {
        t.background = RGB(255, 255, 255);
        t.surface = RGB(245, 247, 249);
        t.border = RGB(222, 228, 233);
        t.accent = RGB(0, 128, 112);
        t.selected = RGB(222, 243, 239);
    }
    return t;
}
}
