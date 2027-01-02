#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void drawTftText(TftRgb& frame, const std::wstring& value, COLORREF color) {
    using namespace Gdiplus;
    GdiPlus gd;
    Bitmap bmp(128, 128, PixelFormat24bppRGB);
    gdCheck(bmp.GetLastStatus());
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; ++x) {
            const auto i = 3 * (y * 128 + x);
            gdCheck(bmp.SetPixel(x, y, Color(frame[i], frame[i + 1], frame[i + 2])));
        }
    {
        Graphics g(&bmp);
        FontFamily family(L"Segoe UI");
        Font font(&family, 14, FontStyleRegular, UnitPixel);
        SolidBrush brush(Color(GetRValue(color), GetGValue(color), GetBValue(color)));
        gdCheck(g.DrawString(value.c_str(), -1, &font, RectF(4, 4, 120, 120), nullptr, &brush));
    }
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; ++x) {
            Color c;
            gdCheck(bmp.GetPixel(x, y, &c));
            const auto i = 3 * (y * 128 + x);
            frame[i] = c.GetR();
            frame[i + 1] = c.GetG();
            frame[i + 2] = c.GetB();
        }
}

}
