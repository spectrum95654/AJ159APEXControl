#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void showDpiColor(HWND w, unsigned row, unsigned rgb) {
    set(w, IDC_DPI_RGB_BASE + row, L"#" + hex(rgb, 6));
    gdi_engine::ActionPresentation a{};
    a.show_icon = false;
    a.sample_color = RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
    a.color_style = gdi_engine::ColorButtonStyle::SideStripe;
    gdi_engine::set_action_presentation(GetDlgItem(w, IDC_DPI_RGB_BASE + row), a);
}

void chooseDpiColor(HWND w, State& s, unsigned row) {
    const auto rgb = s.dpi[row].rgb;
    s.colorRow = row;
    s.dpiPage = w;
    auto owner = GetAncestor(w, GA_ROOTOWNER);
    RECT wr{};
    GetWindowRect(owner, &wr);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &mi);
    gdi_engine::color_model::LedColor initial{static_cast<unsigned char>(rgb >> 16),
                                              static_cast<unsigned char>(rgb >> 8),
                                              static_cast<unsigned char>(rgb)};
    if (s.picker.hwnd()) {
        s.picker.update_color(initial);
        return;
    }
    auto dock = mi.rcWork.right - wr.right >= wr.left - mi.rcWork.left
                    ? gdi_engine::ColorPickerDock::Right
                    : gdi_engine::ColorPickerDock::Left;
    s.picker.open(
        owner, initial,
        [](void* p, gdi_engine::color_model::LedColor c) {
            auto& st = *static_cast<State*>(p);
            if (!st.loaded || !IsWindow(st.dpiPage))
                return;
            st.dpi[st.colorRow].rgb = (unsigned(c.r) << 16) | (unsigned(c.g) << 8) | unsigned(c.b);
            showDpiColor(st.dpiPage, st.colorRow, st.dpi[st.colorRow].rgb);
            PostMessageW(st.dpiPage, WM_COMMAND, MAKEWPARAM(IDC_APPLY, BN_CLICKED), 0);
        },
        &s, dock, true);
}

}
