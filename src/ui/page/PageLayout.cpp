#include "PageInternal.hpp"

namespace aj159apexcontrol {
using namespace page;

void layoutEditorPage(HWND page, int availableHeight) {
    using namespace gdi_engine;
    const auto dpi = window_dpi(page);
    auto px = [dpi](int n) {
        return scale(n, dpi);
    };
    auto p = [&](int id, int x, int y, int w, int h = 24) {
        if (auto c = GetDlgItem(page, id))
            place(c, px(x), px(y), px(w), px(h));
    };
    auto size = [&](int h) {
        RECT old{};
        GetWindowRect(page, &old);
        if (old.right - old.left != px(620) || old.bottom - old.top != px(h))
            SetWindowPos(page, nullptr, 0, 0, px(620), px(h),
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    };
    if (GetDlgItem(page, IDC_MACRO_LIST)) {
        const int height = (std::max)(360, availableHeight);
        size(height);
        p(IDC_MACRO_SLOT_LABEL, 12, 8, 36);
        p(IDC_MACRO_SLOT, 54, 8, 90);
        p(IDC_MACRO_REPEAT_LABEL, 156, 8, 85);
        p(IDC_MACRO_REPEAT, 247, 8, 72);
        p(IDC_MACRO_RECORD, 496, 8, 112);
        const int ids[] = {IDC_MACRO_ADD, IDC_MACRO_REMOVE,    IDC_MACRO_UPDATE,
                           IDC_MACRO_UP,  IDC_MACRO_MOVE_DOWN, IDC_MACRO_CLEAR};
        for (int i = 0; i < 6; ++i)
            p(ids[i], 12 + i * 32, 42, 26);
        p(IDC_MENU_MACRO_FILE, 490, 42, 40);
        p(IDC_MENU_MACRO_CLIP, 536, 42, 40);
        p(IDC_MACRO_ERASE, 582, 42, 26);
        p(IDC_MACRO_LIST, 0, 82, 620, height - 116);
        p(IDC_APPLY, 235, height - 26, 150);
    } else if (GetDlgItem(page, IDC_TFT_PREVIEW)) {
        const int height = (std::max)(360, availableHeight);
        RECT previousThumb{};
        GetClientRect(GetDlgItem(page, IDC_TFT_THUMBS), &previousThumb);
        size(height);
        const int ids[] = {IDC_MENU_TFT_FILE,  IDC_TFT_NEW,  IDC_TFT_PEN,    IDC_TFT_ERASER,
                           IDC_TFT_RECT,       IDC_TFT_TEXT, IDC_TFT_CROP,   IDC_TFT_COLOR,
                           IDC_TFT_UNDO,       IDC_TFT_REDO, IDC_TFT_ROTATE, IDC_TFT_FLIP,
                           IDC_TFT_CLEAR_LOCAL};
        for (int i = 0; i < 13; ++i)
            p(ids[i], 10 + i * 32 + (i > 7 ? 18 : 0), 9, i == 7 ? 44 : 26);
        p(IDC_TFT_LAYER_LABEL, 480, 9, 44);
        p(IDC_TFT_LAYER, 530, 9, 80);
        p(IDC_TFT_PREVIEW, 0, 48, 256, 256);
        p(IDC_GROUP_TFT_FRAMES, 278, 56, 150);
        p(IDC_TFT_FRAME, 434, 56, 174);
        const int frame[] = {IDC_TFT_APPEND, IDC_TFT_DUP, IDC_TFT_REMOVE, IDC_TFT_LEFT,
                             IDC_TFT_RIGHT};
        for (int i = 0; i < 5; ++i)
            p(frame[i], 278 + i * 32, 86, 26);
        const int playY = height - 64, footerY = height - 24;
        static HFONT title = CreateFontW(-px(13), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                         CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SendDlgItemMessageW(page, IDC_GROUP_TFT_FRAMES, WM_SETFONT, reinterpret_cast<WPARAM>(title),
                            FALSE);
        if (!GetDlgItem(page, 590))
            ShowWindow(create_progress(page, 590, 0, 100, 0), SW_HIDE);
        p(590, 124, footerY, 220);
        p(IDC_TFT_THUMBS, 278, 118, 330, height - 192);
        p(IDC_TFT_PREV, 343, playY, 26);
        p(IDC_TFT_PLAY, 375, playY, 26);
        p(IDC_TFT_NEXT, 407, playY, 26);
        p(IDC_TFT_DELAY, 439, playY, 70);
        p(IDC_TFT_MS_LABEL, 515, playY, 28);
        p(IDC_TFT_CLEAR_DEVICE, 0, footerY, 116);
        p(IDC_TFT_PARTIAL, 352, footerY, 126);
        p(IDC_APPLY, 484, footerY, 136);
        if (previousThumb.bottom != px(height - 192) || previousThumb.right != px(330))
            PostMessageW(page, PageTftLayout, 0, 0);
    } else if (GetDlgItem(page, IDC_DPI_LIMIT)) {
        const int step = 30 + (std::clamp)((availableHeight - 294) / 7, 0, 30);
        size(294 + 7 * (step - 30));
        p(IDC_RESET_DPI, 0, 0, 26);
        p(IDC_DPI_LIMIT_LABEL, 34, 0, 80);
        p(IDC_DPI_LIMIT, 120, 0, 280);
        p(IDC_DPI_LIMIT_VALUE, 406, 0, 70);
        const int xs[] = {0, 68, 160, 218, 454, 524}, ws[] = {62, 86, 52, 230, 64, 96};
        for (int i = 0; i < 6; ++i)
            p(610 + i, xs[i], 30, ws[i], 18);
        for (int i = 0; i < 8; ++i) {
            const int y = 54 + step * i;
            p(600 + i, 0, y, 62);
            p(IDC_DPI_ENABLED_BASE + i, 97, y, 28);
            p(IDC_DPI_ACTIVE_BASE + i, 174, y, 28);
            p(IDC_DPI_X_BASE + i, 218, y, 230);
            p(IDC_DPI_Y_BASE + i, 454, y, 64);
            p(IDC_DPI_RGB_BASE + i, 524, y, 96);
        }
    } else if (GetDlgItem(page, IDC_GEN_DEBOUNCE)) {
        // Tres tarjetas; las medidas deben coincidir con paintCards().
        const int g = (std::clamp)((availableHeight - 328) / 5, 0, 28);
        size(328 + 5 * g);
        p(IDC_RESET_PARAMETERS, 0, 0, 26);
        static HFONT title = CreateFontW(-px(13), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                         CLEARTYPE_QUALITY, 0, L"Segoe UI");
        for (int id : {IDC_GROUP_SENSOR, IDC_GROUP_POWER, IDC_GROUP_PROFILES})
            SendDlgItemMessageW(page, id, WM_SETFONT, reinterpret_cast<WPARAM>(title), FALSE);
        for (int id : {630, 631, 632})
            ShowWindow(GetDlgItem(page, id), SW_HIDE);
        p(IDC_GROUP_SENSOR, 12, 36, 200, 20);
        p(621, 322, 64, 132);
        p(IDC_GEN_LOD, 460, 64, 148);
        p(620, 12, 94 + g, 132);
        p(IDC_GEN_DEBOUNCE, 150, 94 + g, 90);
        p(IDC_GEN_DEBOUNCE_VALUE, 244, 94 + g, 44);
        p(624, 322, 94 + g, 132);
        p(IDC_GEN_DOUBLE, 460, 94 + g, 148);
        p(622, 12, 124 + 2 * g, 132);
        p(IDC_GEN_SCROLL, 150, 124 + 2 * g, 90);
        p(IDC_GEN_SCROLL_VALUE, 244, 124 + 2 * g, 44);
        p(623, 322, 124 + 2 * g, 132);
        p(IDC_GEN_BTNWHEEL, 460, 124 + 2 * g, 148);
        p(627, 12, 154 + 3 * g, 230);
        p(IDC_GEN_RIPPLE, 248, 154 + 3 * g, 40);
        p(628, 322, 154 + 3 * g, 230);
        p(IDC_GEN_STRAIGHT, 568, 154 + 3 * g, 40);
        p(IDC_GROUP_POWER, 12, 200 + 4 * g, 200, 20);
        p(625, 12, 226 + 4 * g, 132);
        p(IDC_GEN_SLEEP_BT, 150, 226 + 4 * g, 138);
        p(626, 322, 226 + 4 * g, 132);
        p(IDC_GEN_SLEEP_RF, 460, 226 + 4 * g, 148);
        p(IDC_GROUP_PROFILES, 12, 272 + 5 * g, 200, 20);
        p(IDC_PROFILE_COPY, 12, 296 + 5 * g, 190);
        p(IDC_MENU_PROFILE, 214, 296 + 5 * g, 190);
        p(IDC_MENU_BACKUP, 416, 296 + 5 * g, 192);
    }
}

}
