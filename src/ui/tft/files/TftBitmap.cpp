#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void fillBitmap(Gdiplus::Bitmap& bmp, const TftRgb& frame) {
    using namespace Gdiplus;
    gdCheck(bmp.GetLastStatus());
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; ++x) {
            const auto i = 3 * (y * 128 + x);
            gdCheck(bmp.SetPixel(x, y, Color(frame[i], frame[i + 1], frame[i + 2])));
        }
}

}
