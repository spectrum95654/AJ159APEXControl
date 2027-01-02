#include "../SettingsInternal.hpp"
#include "GDIWindowLayout.hpp"

namespace aj159apexcontrol::settings {

void buttonPresentation(HWND w, int id, bool selected) {
    ActionPresentation a{};
    a.show_icon = false;
    a.selected = selected;
    a.layout.radius = id >= IDC_BUTTON_DOT_BASE && id < IDC_BUTTON_DOT_BASE + 7 ? 10 : 12;
    if (selected)
        a.role = ActionRole::Primary;
    a.layout.padding = 2;
    set_action_presentation(GetDlgItem(w, id), a);
}

void visible(HWND w, int id, bool on) {
    ShowWindow(GetDlgItem(w, id), on ? SW_SHOW : SW_HIDE);
}

void buttonLayout(HWND w, const State& s) {
    const auto dpi = window_dpi(w);
    auto px = [dpi](int n) {
        return scale(n, dpi);
    };
    auto pos = [&](int id, int x, int y, int width, int height) {
        if (auto h = GetDlgItem(w, id))
            place(h, px(x), px(y), px(width), px(height));
    };
    const bool keyboard = s.category == 1, rapid = s.category == 6, tft = s.category == 7;
    const int bottom = keyboard ? 382 : tft ? 352 : 322;
    RECT root{};
    GetClientRect(GetAncestor(w, GA_ROOT), &root);
    const int available = MulDiv(root.bottom, 96, dpi) - gdi_engine::header_height - 10;
    const int extra = (std::clamp)(available - bottom, 0, 120), mouseW = 165 + extra / 2,
              mouseH = 222 + extra;
    const int panelX = mouseW + 19, panelW = 620 - panelX;
    SetWindowPos(w, nullptr, 0, 0, px(620), px(bottom + extra),
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    pos(IDC_FACTORY_RESET, 0, 0, 26, 24);
    pos(IDC_BUTTON_MOUSE, 0, 30, mouseW, mouseH);
    // Las filas crecen con el alto disponible, igual que el dibujo.
    const int step = 26 + extra / 9, rowH = 24 + extra / 14, quarter = (panelW - 18) / 4;
    for (int i = 0; i < 7; ++i)
        pos(ButtonRow + i, panelX, 30 + i * step, panelW, rowH);
    const int actions[] = {IDC_BUTTON_DISABLE, IDC_RESET_BUTTON, ButtonUndo, IDC_APPLY};
    for (int i = 0; i < 4; ++i)
        pos(actions[i], panelX + i * (quarter + 6), 34 + 7 * step, quarter, 24);
    // Posiciones en las coordenadas de referencia del dibujo (404 x 761).
    constexpr int dots[][2] = {{95, 170},  {310, 170}, {202, 150}, {-45, 290},
                               {-45, 408}, {202, 55},  {202, 255}};
    const int ox = (mouseW - mouseH * 404 / 761) / 2;
    for (unsigned i = 0; i < 7; ++i)
        pos(IDC_BUTTON_DOT_BASE + i, (std::max)(0, ox + dots[i][0] * mouseH / 761 - 10),
            30 + dots[i][1] * mouseH / 761 - 10, 20, 20);
    // Recorte circular: sin él, las esquinas del botón tapan el dibujo con el color del fondo.
    for (unsigned i = 0; i < 7; ++i) {
        if (auto dot = GetDlgItem(w, IDC_BUTTON_DOT_BASE + i)) {
            const int d = px(20) + 1;
            SetWindowRgn(dot, CreateEllipticRgn(0, 0, d, d), TRUE);
        }
    }
    InvalidateRect(GetDlgItem(w, IDC_BUTTON_MOUSE), nullptr, TRUE);
    constexpr int chip[] = {62, 66, 86, 66, 52, 66, 80, 52, 58};
    for (unsigned i = 0, left = 0; i < 9; left += chip[i] + 4, ++i)
        pos(IDC_BUTTON_CATEGORY_BASE + i, static_cast<int>(left), 258 + extra, chip[i], 24);
    pos(IDC_LABEL_ACTION, 0, 288 + extra, 76, 24);
    pos(IDC_ACTION, 82, 288 + extra, 538, 24);
    pos(IDC_LABEL_VALUE, 0, 288 + extra, 76, 24);
    pos(IDC_VALUE, 82, 288 + extra, 538, 24);
    if (keyboard) {
        for (unsigned i = 0; i < 4; ++i)
            pos(IDC_BUTTON_MOD_BASE + i, static_cast<int>(i) * 75, 288 + extra, 69, 24);
        pos(IDC_BUTTON_KEY_LABEL, 0, 318 + extra, 76, 24);
        pos(IDC_KEY_COMBO1, 82, 318 + extra, 175, 24);
        pos(IDC_KEY_COMBO2, 263, 318 + extra, 175, 24);
        pos(IDC_KEY_COMBO3, 444, 318 + extra, 176, 24);
        pos(IDC_BUTTON_CAPTURE_LABEL, 0, 348 + extra, 76, 24);
        pos(IDC_KEY_CAPTURE, 82, 348 + extra, 538, 24);
    }
    if (rapid) {
        pos(IDC_BUTTON_KEY_LABEL, 0, 288 + extra, 64, 24);
        pos(IDC_KEY_COMBO1, 70, 288 + extra, 145, 24);
        pos(IDC_BUTTON_INTERVAL_LABEL, 221, 288 + extra, 90, 24);
        pos(IDC_RAPID_INTERVAL, 317, 288 + extra, 70, 24);
        pos(IDC_BUTTON_COUNT_LABEL, 393, 288 + extra, 104, 24);
        pos(IDC_RAPID_COUNT, 503, 288 + extra, 117, 24);
    }
    if (tft) {
        pos(IDC_COUNTDOWN_LABEL, 0, 318 + extra, 76, 24);
        pos(IDC_COUNTDOWN_SECONDS, 82, 318 + extra, 340, 24);
        pos(IDC_COUNTDOWN_VALUE, 428, 318 + extra, 60, 24);
        pos(IDC_COUNTDOWN_APPLY, 494, 318 + extra, 126, 24);
    }
    PostMessageW(GetAncestor(w, GA_ROOT), PageLayoutChanged, 0, 0);
}

void buttonsEnabled(HWND w, State& s, bool enabled) {
    s.loaded = enabled;
    for (int id :
         {IDC_ACTION, IDC_VALUE, IDC_APPLY, IDC_BUTTON_MATRIX, IDC_KEY_COMBO1, IDC_KEY_COMBO2,
          IDC_KEY_COMBO3, IDC_KEY_CAPTURE, IDC_RAPID_INTERVAL, IDC_RAPID_COUNT, IDC_RESET_BUTTON,
          IDC_BUTTON_DISABLE, IDC_COUNTDOWN_SECONDS, IDC_COUNTDOWN_APPLY})
        EnableWindow(GetDlgItem(w, id), enabled);
    for (unsigned i = 0; i < 7; ++i)
        EnableWindow(GetDlgItem(w, IDC_BUTTON_DOT_BASE + i), enabled);
    for (unsigned i = 0; i < 9; ++i)
        EnableWindow(GetDlgItem(w, IDC_BUTTON_CATEGORY_BASE + i), enabled);
    for (unsigned i = 0; i < 4; ++i)
        EnableWindow(GetDlgItem(w, IDC_BUTTON_MOD_BASE + i), enabled);
}

}
