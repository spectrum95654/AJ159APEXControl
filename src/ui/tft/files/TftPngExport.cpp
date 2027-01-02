#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void exportPng(const std::wstring& path, const TftRgb& frame) {
    using namespace Gdiplus;
    GdiPlus gd;
    Bitmap bmp(128, 128, PixelFormat24bppRGB);
    fillBitmap(bmp, frame);
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    gdCheck(bmp.Save(path.c_str(), &png, nullptr));
}

}
