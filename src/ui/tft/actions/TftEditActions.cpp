#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR editFrames(HWND w, TftState* s, int id) {
    if (id == IDC_TFT_PLAY) {
        s->playing = !s->playing;
        if (s->playing && s->frames.size() > 1)
            SetTimer(w, 1, s->delay, nullptr);
        else
            KillTimer(w, 1);
        tftEnabled(w, *s);
        return TRUE;
    }
    s->playing = false;
    KillTimer(w, 1);
    if (id == IDC_TFT_ROTATE || id == IDC_TFT_FLIP)
        rememberFrame(*s);
    else
        resetHistory(*s);
    auto& f = s->frames;
    auto& i = s->index;
    if (id == IDC_TFT_PREV && i > 0)
        --i;
    else if (id == IDC_TFT_NEXT && i + 1 < f.size())
        ++i;
    else if (id == IDC_TFT_DUP) {
        if (f.size() >= TftMaxFrames)
            throw std::runtime_error("Máximo 194 fotogramas.");
        auto copy = f[i];
        f.insert(f.begin() + i + 1, copy);
        ++i;
    } else if (id == IDC_TFT_REMOVE) {
        f.erase(f.begin() + i);
        if (i >= f.size())
            i = f.empty() ? 0 : static_cast<unsigned>(f.size() - 1);
    } else if (id == IDC_TFT_LEFT && i > 0) {
        std::swap(f[i], f[i - 1]);
        --i;
    } else if (id == IDC_TFT_RIGHT && i + 1 < f.size()) {
        std::swap(f[i], f[i + 1]);
        ++i;
    } else if (id == IDC_TFT_ROTATE || id == IDC_TFT_FLIP) {
        const auto old = f[i];
        for (unsigned y = 0; y < 128; ++y)
            for (unsigned x = 0; x < 128; ++x) {
                const unsigned sx = id == IDC_TFT_ROTATE ? y : 127 - x,
                               sy = id == IDC_TFT_ROTATE ? 127 - x : y;
                std::copy_n(old.begin() + 3 * (sy * 128 + sx), 3, f[i].begin() + 3 * (y * 128 + x));
            }
    }
    preview(w, *s);
    tftEnabled(w, *s);
    return TRUE;
}

INT_PTR editCanvasHistory(HWND w, TftState* s, int id) {
    if (s->frames.empty())
        return TRUE;
    s->playing = false;
    KillTimer(w, 1);
    auto& frame = s->frames[s->index];
    if (id == IDC_TFT_CLEAR_LOCAL) {
        rememberFrame(*s);
        frame.fill(0);
    } else if (id == IDC_TFT_UNDO && !s->undo.empty()) {
        s->redo.push_back(frame);
        frame = s->undo.back();
        s->undo.pop_back();
    } else if (id == IDC_TFT_REDO && !s->redo.empty()) {
        s->undo.push_back(frame);
        frame = s->redo.back();
        s->redo.pop_back();
    }
    preview(w, *s);
    tftEnabled(w, *s);
    return TRUE;
}

INT_PTR newDesign(HWND w, TftState* s) {
    if (!s->frames.empty() &&
        !confirm(w, L"Crear un diseño nuevo y descartar el borrador local actual?"))
        return TRUE;
    s->playing = false;
    KillTimer(w, 1);
    s->frames.assign(1, TftRgb{});
    s->index = 0;
    resetHistory(*s);
    preview(w, *s);
    tftEnabled(w, *s);
    set(w, IDC_RESULT, L"");
    return TRUE;
}

INT_PTR insertText(HWND w, TftState* s) {
    std::wstring value;
    if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_TFT_TEXT),
                        GetAncestor(w, GA_ROOTOWNER), tftTextDialog,
                        reinterpret_cast<LPARAM>(&value)) == IDOK &&
        !value.empty()) {
        s->playing = false;
        KillTimer(w, 1);
        auto frame = s->frames[s->index];
        drawTftText(frame, value, s->color);
        rememberFrame(*s);
        s->frames[s->index] = frame;
        preview(w, *s);
        tftEnabled(w, *s);
    }
    return TRUE;
}

INT_PTR toggleColorPicker(HWND w, TftState* s) {
    if (s->picker.hwnd()) {
        s->picker.close();
        return TRUE;
    }
    auto owner = GetAncestor(w, GA_ROOTOWNER);
    RECT wr{};
    GetWindowRect(owner, &wr);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &mi);
    auto dock = mi.rcWork.right - wr.right >= wr.left - mi.rcWork.left
                    ? gdi_engine::ColorPickerDock::Right
                    : gdi_engine::ColorPickerDock::Left;
    s->picker.open(
        owner, {GetRValue(s->color), GetGValue(s->color), GetBValue(s->color)},
        [](void* ctx, gdi_engine::color_model::LedColor c) {
            auto& st = *static_cast<TftState*>(ctx);
            st.color = RGB(c.r, c.g, c.b);
            if (IsWindow(st.page))
                tftIcon(st.page, IDC_TFT_COLOR, gdi_engine::Glyph::Palette, false, st.color);
        },
        s, dock, true);
    return TRUE;
}

}
