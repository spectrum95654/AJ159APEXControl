#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR onTftInit(HWND w, LPARAM lp) {
    auto* s = reinterpret_cast<TftState*>(lp);
    SetWindowLongPtrW(w, DWLP_USER, lp);
    styleEditorPage(w);
    s->page = w;
    s->thumbScroll.create(w, ThumbScrollId, gdi_engine::Axis::Vertical,
                          gdi_engine::theme_for_window(w));
    SetWindowSubclass(GetDlgItem(w, IDC_TFT_THUMBS), thumbsProc, 1, reinterpret_cast<DWORD_PTR>(s));
    updateThumbScroll(w, *s);
    items(w, IDC_TFT_LAYER, 5);
    SetWindowSubclass(GetDlgItem(w, IDC_TFT_PREVIEW), canvasProc, 1,
                      reinterpret_cast<DWORD_PTR>(s));
    set(w, IDC_TFT_DELAY, L"50");
    set(w, IDC_RESULT, L"");
    tftEnabled(w, *s);
    return TRUE;
}

INT_PTR onTftDrawItem(TftState* s, WPARAM wp, LPARAM lp) {
    const auto* di = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
    gdi_engine::paint_region(di->hDC, di->rcItem, [&](HDC dc) {
        if (wp == IDC_TFT_THUMBS) {
            drawThumbnails(di->hwndItem, dc, di->rcItem, *s);
            return;
        }
        gdi_engine::fill(dc, di->rcItem, RGB(0, 0, 0));
        if (s->frames.empty())
            return;
        const int n =
            (std::min)(di->rcItem.right - di->rcItem.left, di->rcItem.bottom - di->rcItem.top);
        RECT b{di->rcItem.left, di->rcItem.top, di->rcItem.left + n, di->rcItem.top + n};
        drawTftFrame(*s, dc, b, s->frames[s->index]);
        if (s->regionValid) {
            RECT rr{b.left + int(s->region.left * n / 128), b.top + int(s->region.top * n / 128),
                    b.left + int(s->region.right * n / 128),
                    b.top + int(s->region.bottom * n / 128)};
            DrawFocusRect(dc, &rr);
        }
    });
    return TRUE;
}

INT_PTR onTftProgress(HWND w, WPARAM wp, LPARAM lp) {
    auto bar = GetDlgItem(w, 590);
    SendMessageW(bar, PBM_SETRANGE32, 0, lp);
    SendMessageW(bar, PBM_SETPOS, wp, 0);
    ShowWindow(bar, SW_SHOW);
    set(w, IDC_TFT_FRAME, L"Enviados " + std::to_wstring(wp) + L" / " + std::to_wstring(lp));
    return TRUE;
}

INT_PTR onTftFinished(HWND w, TftState* s) {
    if (s->worker.joinable())
        s->worker.join();
    s->busy = false;
    preview(w, *s);
    tftEnabled(w, *s);
    set(w, IDC_RESULT, s->result);
    PostMessageW(GetAncestor(w, GA_ROOT), PageChanged, 0, 0);
    return TRUE;
}

}
