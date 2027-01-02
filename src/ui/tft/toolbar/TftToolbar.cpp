#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void tftProgress(void* context, unsigned done, unsigned total) {
    PostMessageW(static_cast<HWND>(context), TftProgress, done, total);
}

void tftIcon(HWND w, int id, gdi_engine::Glyph glyph, bool selected, COLORREF sample) {
    gdi_engine::ActionPresentation a{};
    a.custom_glyph = glyph;
    a.show_text = false;
    a.show_icon = true;
    a.selected = selected;
    a.layout.radius = 6;
    a.layout.icon_size = 14;
    a.layout.padding = 2;
    if (sample != CLR_INVALID) {
        a.sample_color = sample;
        a.color_style = gdi_engine::ColorButtonStyle::Sample;
    }
    gdi_engine::set_action_presentation(GetDlgItem(w, id), a);
}

void tftEnabled(HWND w, TftState& s) {
    const bool loaded = !s.frames.empty();
    tftIcon(w, IDC_TFT_PEN, gdi_engine::Glyph::Brush, !s.tool && !s.eraserSelected);
    tftIcon(w, IDC_TFT_ERASER, gdi_engine::Glyph::Eraser, !s.tool && s.eraserSelected);
    tftIcon(w, IDC_TFT_RECT, gdi_engine::Glyph::Rectangle, s.tool == 1);
    tftIcon(w, IDC_TFT_CROP, gdi_engine::Glyph::Crop, s.tool == 2);
    tftIcon(w, IDC_TFT_PLAY, s.playing ? gdi_engine::Glyph::Pause : gdi_engine::Glyph::Play);
    tftIcon(w, IDC_TFT_COLOR, gdi_engine::Glyph::Palette, false, s.color);
    EnableWindow(GetDlgItem(w, IDC_TFT_OPEN), !s.busy);
    EnableWindow(GetDlgItem(w, IDC_MENU_TFT_FILE), !s.busy);
    EnableWindow(GetDlgItem(w, IDC_TFT_LAYER), loaded && !s.busy && s.frames.size() == 1);
    EnableWindow(GetDlgItem(w, IDC_TFT_DELAY), loaded && !s.busy && s.frames.size() > 1);
    EnableWindow(GetDlgItem(w, IDC_APPLY), loaded && !s.busy);
    EnableWindow(GetDlgItem(w, IDCANCEL), !s.busy);
    for (int id : {IDC_TFT_PREV, IDC_TFT_NEXT, IDC_TFT_PLAY, IDC_TFT_DUP, IDC_TFT_REMOVE,
                   IDC_TFT_LEFT, IDC_TFT_RIGHT, IDC_TFT_SAVE, IDC_TFT_ROTATE, IDC_TFT_FLIP,
                   IDC_TFT_EXPORT, IDC_TFT_EXPORT_GIF, IDC_TFT_RECT, IDC_TFT_TEXT, IDC_TFT_CROP,
                   IDC_TFT_PEN, IDC_TFT_ERASER})
        EnableWindow(GetDlgItem(w, id), loaded && !s.busy);
    for (int id : {IDC_TFT_APPEND, IDC_TFT_LOAD, IDC_TFT_NEW, IDC_TFT_COLOR, IDC_TFT_CLEAR_DEVICE})
        EnableWindow(GetDlgItem(w, id), !s.busy);
    EnableWindow(GetDlgItem(w, IDC_TFT_PARTIAL), loaded && !s.busy && s.frames.size() == 1);
    EnableWindow(GetDlgItem(w, IDC_TFT_CLEAR_LOCAL), loaded && !s.busy);
    for (int id : {IDC_TFT_PREV, IDC_TFT_LEFT})
        EnableWindow(GetDlgItem(w, id), loaded && !s.busy && s.index > 0);
    for (int id : {IDC_TFT_NEXT, IDC_TFT_RIGHT})
        EnableWindow(GetDlgItem(w, id), loaded && !s.busy && s.index + 1 < s.frames.size());
    EnableWindow(GetDlgItem(w, IDC_TFT_PLAY), loaded && !s.busy && s.frames.size() > 1);
    EnableWindow(GetDlgItem(w, IDC_TFT_REMOVE), loaded && !s.busy && s.frames.size() > 1);
    EnableWindow(GetDlgItem(w, IDC_TFT_UNDO), loaded && !s.busy && !s.undo.empty());
    EnableWindow(GetDlgItem(w, IDC_TFT_REDO), loaded && !s.busy && !s.redo.empty());
}

}
