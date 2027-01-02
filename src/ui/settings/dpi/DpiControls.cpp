#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void dpiRowEnabled(HWND w, unsigned i, bool loaded) {
    const auto on = loaded && checked(w, IDC_DPI_ENABLED_BASE + i);
    for (int base : {IDC_DPI_X_BASE, IDC_DPI_Y_BASE, IDC_DPI_ACTIVE_BASE})
        EnableWindow(GetDlgItem(w, base + i), on);
    for (int base : {IDC_DPI_ENABLED_BASE, IDC_DPI_RGB_BASE})
        EnableWindow(GetDlgItem(w, base + i), loaded);
}

void dpiEnabled(HWND w, State& s, bool enabled) {
    s.loaded = enabled;
    for (unsigned i = 0; i < 8; ++i)
        dpiRowEnabled(w, i, enabled);
    EnableWindow(GetDlgItem(w, IDC_APPLY), enabled);
    EnableWindow(GetDlgItem(w, IDC_RESET_DPI), enabled);
    EnableWindow(GetDlgItem(w, IDC_DPI_LIMIT), enabled);
}

void dpiRange(HWND w, State& s) {
    const auto max = dpiLimits[s.limitIndex];
    SendDlgItemMessageW(w, IDC_DPI_LIMIT, TBM_SETRANGE, TRUE, MAKELPARAM(0, 3));
    gdi_engine::set_slider(GetDlgItem(w, IDC_DPI_LIMIT), s.limitIndex);
    set(w, IDC_DPI_LIMIT_VALUE, std::to_wstring(max));
    for (unsigned i = 0; i < 8; ++i) {
        auto h = GetDlgItem(w, IDC_DPI_X_BASE + i);
        SendMessageW(h, TBM_SETRANGE, TRUE, MAKELPARAM(1, max / 50));
        const auto n = std::clamp((s.dpi[i].x + 25) / 50, 1u, max / 50);
        gdi_engine::set_slider(h, n);
        s.dpiSliderBaseline[i] = n;
        set(w, IDC_DPI_Y_BASE + i,
            s.dpi[i].x == s.dpi[i].y
                ? std::to_wstring(s.dpi[i].x)
                : std::to_wstring(s.dpi[i].x) + L"/" + std::to_wstring(s.dpi[i].y));
    }
}

void dpiPopulate(HWND w, State& s) {
    s.dpi = readDpiTable(s.block);
    unsigned largest = 0;
    for (const auto& row : s.dpi)
        largest = std::max({largest, row.x, row.y});
    while (s.limitIndex < 3 && dpiLimits[s.limitIndex] < largest)
        ++s.limitIndex;
    saveDpiLimit(s);
    for (unsigned i = 0; i < 8; ++i) {
        const auto& row = s.dpi[i];
        CheckDlgButton(w, IDC_DPI_ENABLED_BASE + i, (row.x && row.y) ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(w, IDC_DPI_ACTIVE_BASE + i,
                       s.block[2] == i && row.x && row.y ? BST_CHECKED : BST_UNCHECKED);
        showDpiColor(w, i, row.rgb);
    }
    dpiRange(w, s);
    dpiEnabled(w, s, true);
}

}
