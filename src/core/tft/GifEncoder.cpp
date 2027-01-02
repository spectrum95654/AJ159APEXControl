#include "TftCodecInternal.hpp"

namespace aj159apexcontrol {
using namespace tft_codec;

// Local GIF89a export, deterministic 3:3:2 palette. Reset LZW before 9-bit dictionary grows.
std::vector<std::uint8_t> encodeTftGif(const std::vector<TftRgb>& frames, unsigned delay) {
    if (frames.empty() || frames.size() > TftMaxFrames || !delay || delay > 255)
        throw std::runtime_error("GIF: cuadros o intervalo inválidos.");
    std::vector<std::uint8_t> out{'G', 'I', 'F', '8', '9', 'a', 128, 0, 128, 0, 0xF7, 0, 0};
    for (unsigned i = 0; i < 256; ++i) {
        out.push_back(static_cast<std::uint8_t>(((i >> 5) & 7) * 255 / 7));
        out.push_back(static_cast<std::uint8_t>(((i >> 2) & 7) * 255 / 7));
        out.push_back(static_cast<std::uint8_t>((i & 3) * 255 / 3));
    }
    if (frames.size() > 1) {
        const std::uint8_t loop[] = {0x21, 0xFF, 11,  'N', 'E', 'T', 'S', 'C', 'A', 'P',
                                     'E',  '2',  '.', '0', 3,   1,   0,   0,   0};
        out.insert(out.end(), std::begin(loop), std::end(loop));
    }
    const unsigned ticks = (std::max)(1u, (delay + 5) / 10);
    for (const auto& f : frames) {
        const std::uint8_t desc[] = {
            0x21, 0xF9, 4, 4, static_cast<std::uint8_t>(ticks), 0, 0, 0, 0x2C, 0, 0, 0, 0, 128, 0,
            128,  0,    0, 8};
        out.insert(out.end(), std::begin(desc), std::end(desc));
        std::vector<std::uint8_t> lzw;
        unsigned bits = 0, buffer = 0;
        auto code = [&](unsigned c) {
            buffer |= c << bits;
            bits += 9;
            while (bits >= 8) {
                lzw.push_back(static_cast<std::uint8_t>(buffer));
                buffer >>= 8;
                bits -= 8;
            }
        };
        for (unsigned i = 0; i < TftWidth * TftHeight; ++i) {
            if (i % 200 == 0)
                code(256);
            const auto k = 3 * i;
            code((f[k] & 0xE0) | ((f[k + 1] & 0xE0) >> 3) | (f[k + 2] >> 6));
        }
        code(257);
        if (bits)
            lzw.push_back(static_cast<std::uint8_t>(buffer));
        for (size_t i = 0; i < lzw.size(); i += 255) {
            const auto n = (std::min)(size_t(255), lzw.size() - i);
            out.push_back(static_cast<std::uint8_t>(n));
            out.insert(out.end(), lzw.begin() + i, lzw.begin() + i + n);
        }
        out.push_back(0);
    }
    out.push_back(0x3B);
    return out;
}

}
