#include "TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR CALLBACK tftDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    auto* s = reinterpret_cast<TftState*>(GetWindowLongPtrW(w, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        return onTftInit(w, lp);
    }
    if (!s)
        return FALSE;
    if (msg == WM_CLOSE)
        return TRUE;
    if (msg == WM_SHOWWINDOW && !wp) {
        KillTimer(w, 1);
        s->playing = false;
        s->picker.close();
    }
    if (msg == WM_DESTROY) {
        s->picker.close();
        s->thumbScroll.destroy();
        KillTimer(w, 1);
        if (s->worker.joinable())
            s->worker.join();
        return TRUE;
    }
    if (msg == WM_DPICHANGED_AFTERPARENT || msg == PageTftLayout) {
        updateThumbScroll(w, *s);
        return TRUE;
    }
    if (msg == WM_NOTIFY) {
        const auto* n = reinterpret_cast<const NMHDR*>(lp);
        if (n && n->idFrom == ThumbScrollId && n->code == gdi_engine::GDI_ENGINE_SCROLL_CHANGED) {
            InvalidateRect(GetDlgItem(w, IDC_TFT_THUMBS), nullptr, FALSE);
            return TRUE;
        }
    }
    if (msg == WM_TIMER && wp == 1) {
        if (!s->busy && s->playing && s->frames.size() > 1) {
            s->index = (s->index + 1) % static_cast<unsigned>(s->frames.size());
            resetHistory(*s);
            preview(w, *s);
        }
        return TRUE;
    }
    if (msg == WM_DRAWITEM && (wp == IDC_TFT_PREVIEW || wp == IDC_TFT_THUMBS)) {
        return onTftDrawItem(s, wp, lp);
    }
    if (msg == TftProgress) {
        return onTftProgress(w, wp, lp);
    }
    if (msg == TftFinished)
        ShowWindow(GetDlgItem(w, 590), SW_HIDE);
    if (msg == TftFinished) {
        return onTftFinished(w, s);
    }
    if (msg != WM_COMMAND)
        return FALSE;
    const auto id = LOWORD(wp);
    if (s->busy)
        return TRUE;
    if (id == IDCANCEL)
        return TRUE;
    if (id == IDC_TFT_DELAY && HIWORD(wp) == EN_CHANGE) {
        try {
            auto d = number(text(w, id), 255);
            if (d) {
                s->delay = d;
                if (s->playing && s->frames.size() > 1)
                    SetTimer(w, 1, d, nullptr);
            }
        } catch (const std::exception&) {}
        return TRUE;
    }
    try {
        if (id == IDC_MENU_TFT_FILE) {
            editorActionMenu(
                w, id,
                {IDC_TFT_OPEN, IDC_TFT_LOAD, IDC_TFT_SAVE, IDC_TFT_EXPORT, IDC_TFT_EXPORT_GIF});
            return TRUE;
        }
        if (id == IDC_TFT_CLEAR_DEVICE) {
            return clearDeviceImages(w, s);
        }
        if (id == IDC_TFT_EXPORT_GIF && !s->frames.empty()) {
            return exportGif(w, s);
        }
        if (id == IDC_TFT_EXPORT && !s->frames.empty()) {
            auto path = filePath(w, true, L"PNG\0*.png\0\0", L"png");
            if (!path.empty())
                exportPng(path, s->frames[s->index]);
            return TRUE;
        }
        if (id == IDC_TFT_PEN || id == IDC_TFT_ERASER) {
            s->tool = 0;
            s->eraserSelected = id == IDC_TFT_ERASER;
            s->regionValid = false;
            preview(w, *s);
            tftEnabled(w, *s);
            set(w, IDC_RESULT,
                s->eraserSelected ? L"Borrador seleccionado." : L"Pincel seleccionado.");
            return TRUE;
        }
        if ((id == IDC_TFT_RECT || id == IDC_TFT_CROP) && !s->frames.empty()) {
            s->playing = false;
            KillTimer(w, 1);
            s->eraserSelected = false;
            s->tool = id == IDC_TFT_RECT ? 1 : 2;
            s->regionValid = false;
            tftEnabled(w, *s);
            set(w, IDC_RESULT, L"Arrastra sobre el lienzo para seleccionar el rectángulo.");
            return TRUE;
        }
        if (id == IDC_TFT_TEXT && !s->frames.empty()) {
            return insertText(w, s);
        }
        if (id == IDC_TFT_PARTIAL && !s->frames.empty() && s->frames.size() == 1) {
            return uploadRegion(w, s);
        }
        if (id == IDC_TFT_COLOR) {
            return toggleColorPicker(w, s);
        }
        if (id == IDC_TFT_NEW) {
            return newDesign(w, s);
        }
        if (id == IDC_TFT_CLEAR_LOCAL || id == IDC_TFT_UNDO || id == IDC_TFT_REDO) {
            return editCanvasHistory(w, s, id);
        }
        if (id == IDC_TFT_OPEN || id == IDC_TFT_APPEND) {
            return openImages(w, s, id);
        }
        if (id == IDC_TFT_LOAD || id == IDC_TFT_SAVE) {
            return loadOrSaveDesign(w, s, id);
        }
        if ((id == IDC_TFT_PLAY || id == IDC_TFT_PREV || id == IDC_TFT_NEXT || id == IDC_TFT_DUP ||
             id == IDC_TFT_REMOVE || id == IDC_TFT_LEFT || id == IDC_TFT_RIGHT ||
             id == IDC_TFT_ROTATE || id == IDC_TFT_FLIP) &&
            !s->frames.empty()) {
            return editFrames(w, s, id);
        }
        if (id == IDC_APPLY && !s->frames.empty()) {
            return uploadImages(w, s);
        }
    } catch (const std::exception& e) {
        error(w, e);
        return TRUE;
    }
    return FALSE;
}

}
