#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

// AJ159 APEX visto desde arriba, dibujado a 3x y reducido para suavizar.
// Coordenadas de referencia: 404 x 761.
void drawMouse(const DRAWITEMSTRUCT& d, unsigned sel) {
    const auto t = theme_for_window(d.hwndItem);
    const RECT r = d.rcItem;
    const int W = r.right - r.left, H = r.bottom - r.top, k = 3;
    HDC dc = CreateCompatibleDC(d.hDC);
    HBITMAP bmp = CreateCompatibleBitmap(d.hDC, W * k, H * k);
    auto oldBmp = SelectObject(dc, bmp);
    const int ox = (W - MulDiv(H, 404, 761)) / 2;
    auto X = [&](int u) {
        return k * ox + MulDiv(u, H * k, 761);
    };
    auto Y = [&](int v) {
        return MulDiv(v, H * k, 761);
    };
    fill(dc, RECT{0, 0, W * k, H * k}, t.background);
    const int pt[][2] = {{202, 3},   {270, 3},   {345, 8},   {372, 40},  {392, 80},
                         {394, 230}, {386, 330}, {378, 430}, {402, 480}, {402, 570},
                         {402, 690}, {320, 758}, {202, 758}, {84, 758},  {2, 690},
                         {2, 570},   {2, 480},   {26, 430},  {18, 330},  {10, 230},
                         {12, 80},   {32, 40},   {59, 8},    {134, 3},   {202, 3}};
    POINT body[25];
    for (int i = 0; i < 25; ++i)
        body[i] = {X(pt[i][0]), Y(pt[i][1])};
    auto path = [&] {
        BeginPath(dc);
        PolyBezier(dc, body, 25);
        CloseFigure(dc);
        EndPath(dc);
    };
    HBRUSH shell = CreateSolidBrush(RGB(255, 88, 14)), black = CreateSolidBrush(RGB(26, 26, 28)),
           acc = CreateSolidBrush(t.accent);
    HPEN seam = CreatePen(PS_SOLID, 2 * k, RGB(176, 48, 0)), none = CreatePen(PS_NULL, 0, 0);
    path();
    SelectObject(dc, shell);
    FillPath(dc);
    if (sel < 2) {
        const int save = SaveDC(dc);
        path();
        SelectClipPath(dc, RGN_AND);
        RECT half{X(sel ? 232 : 0), 0, X(sel ? 404 : 172), Y(334)};
        FillRect(dc, &half, acc);
        RestoreDC(dc, save);
    }
    SelectObject(dc, seam);
    path();
    StrokePath(dc);
    auto line = [&](int x1, int y1, int x2, int y2) {
        MoveToEx(dc, X(x1), Y(y1), nullptr);
        LineTo(dc, X(x2), Y(y2));
    };
    const POINT cut[] = {{X(18), Y(324)},  {X(60), Y(340)},  {X(110), Y(340)}, {X(202), Y(340)},
                         {X(294), Y(340)}, {X(344), Y(340)}, {X(386), Y(324)}};
    PolyBezier(dc, cut, 7);
    line(172, 4, 172, 75);
    line(232, 4, 232, 75);
    line(202, 205, 202, 340);
    SelectObject(dc, none);
    auto pill = [&](int x1, int y1, int x2, int y2, int radius, HBRUSH b) {
        SelectObject(dc, b);
        const int d2 = MulDiv(radius * 2, H * k, 761);
        RoundRect(dc, X(x1), Y(y1), X(x2), Y(y2), d2, d2);
    };
    pill(170, 74, 234, 209, 30, black);
    pill(179, 92, 225, 198, 22, sel == 2 ? acc : black);
    for (int y : {55, 255})
        if (sel == (y < 150 ? 5u : 6u))
            pill(182, y - 22, 222, y + 22, 20, acc);
    pill(178, 336, 226, 347, 4, black);
    pill(0, 250, 24, 333, 12, sel == 3 ? acc : black);
    pill(0, 362, 24, 455, 12, sel == 4 ? acc : black);
    SetStretchBltMode(d.hDC, HALFTONE);
    SetBrushOrgEx(d.hDC, 0, 0, nullptr);
    StretchBlt(d.hDC, r.left, r.top, W, H, dc, 0, 0, W * k, H * k, SRCCOPY);
    SelectObject(dc, GetStockObject(BLACK_PEN));
    SelectObject(dc, GetStockObject(WHITE_BRUSH));
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteObject(shell);
    DeleteObject(black);
    DeleteObject(acc);
    DeleteObject(seam);
    DeleteObject(none);
    DeleteDC(dc);
}

}
