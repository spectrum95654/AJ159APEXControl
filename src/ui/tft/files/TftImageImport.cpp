#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void gdCheck(Gdiplus::Status s) {
    if (s != Gdiplus::Ok)
        throw std::runtime_error("No se pudo decodificar la imagen.");
}

std::vector<TftRgb> loadImage(const wchar_t* path, unsigned& delay) {
    using namespace Gdiplus;
    GdiPlus gd;
    Image source(path);
    gdCheck(source.GetLastStatus());
    const auto sw = source.GetWidth(), sh = source.GetHeight();
    if (!sw || !sh || sw > 8192 || sh > 8192 || static_cast<unsigned long long>(sw) * sh > 32000000)
        throw std::runtime_error("Dimensiones de imagen fuera del límite local.");
    GUID format{};
    gdCheck(source.GetRawFormat(&format));
    const bool gif = IsEqualGUID(format, ImageFormatGIF) != 0;
    if (!gif && !IsEqualGUID(format, ImageFormatPNG) && !IsEqualGUID(format, ImageFormatJPEG) &&
        !IsEqualGUID(format, ImageFormatBMP))
        throw std::runtime_error("Formato no admitido; usa PNG, JPG, BMP o GIF.");
    const UINT n = gif ? source.GetFrameCount(&FrameDimensionTime) : 1;
    if (!n || n > TftMaxFrames)
        throw std::runtime_error("GIF: máximo 194 fotogramas.");
    delay = 50;
    if (n > 1) {
        const auto size = source.GetPropertyItemSize(PropertyTagFrameDelay);
        if (size && size <= 65536) {
            std::vector<BYTE> mem(size);
            auto* prop = reinterpret_cast<PropertyItem*>(mem.data());
            if (source.GetPropertyItem(PropertyTagFrameDelay, size, prop) == Ok && prop->value &&
                prop->length >= n * 4) {
                const auto* v = static_cast<const BYTE*>(prop->value);
                unsigned long long sum = 0;
                for (UINT i = 0; i < n; ++i) {
                    unsigned ticks = 0;
                    for (unsigned j = 0; j < 4; ++j)
                        ticks |= unsigned(v[4 * i + j]) << (8 * j);
                    sum += 10ull * ticks;
                }
                delay = static_cast<unsigned>((std::min)(255ull, (std::max)(1ull, sum / n)));
            }
        }
    }
    std::vector<TftRgb> frames;
    frames.reserve(n);
    for (UINT i = 0; i < n; ++i) {
        if (gif)
            gdCheck(source.SelectActiveFrame(&FrameDimensionTime, i));
        Bitmap target(128, 128, PixelFormat24bppRGB);
        gdCheck(target.GetLastStatus());
        {
            Graphics g(&target);
            gdCheck(g.Clear(Color(255, 0, 0, 0)));
            gdCheck(g.SetInterpolationMode(InterpolationModeHighQualityBicubic));
            const auto scale = (std::min)(128.0 / sw, 128.0 / sh);
            const int w = (std::max)(1, int(sw * scale + 0.5)),
                      h = (std::max)(1, int(sh * scale + 0.5));
            gdCheck(g.DrawImage(&source, Rect((128 - w) / 2, (128 - h) / 2, w, h)));
        }
        TftRgb rgb{};
        Rect rect(0, 0, 128, 128);
        BitmapData data{};
        gdCheck(target.LockBits(&rect, ImageLockModeRead, PixelFormat24bppRGB, &data));
        for (int y = 0; y < 128; ++y) {
            const auto* row = static_cast<const BYTE*>(data.Scan0) + y * data.Stride;
            for (int x = 0; x < 128; ++x) {
                const auto k = 3 * (y * 128 + x);
                rgb[k] = row[3 * x + 2];
                rgb[k + 1] = row[3 * x + 1];
                rgb[k + 2] = row[3 * x];
            }
        }
        gdCheck(target.UnlockBits(&data));
        frames.push_back(std::move(rgb));
    }
    return frames;
}

}
