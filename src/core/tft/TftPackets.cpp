#include "TftCodecInternal.hpp"

namespace aj159apexcontrol {
using namespace tft_codec;

TftImagePackets buildTftFramePackets(const TftRgb& rgb, unsigned frame, unsigned count,
                                     unsigned delay, TftRect rect) {
    if (!count || count > TftMaxFrames || delay > 255 ||
        (count == 1 ? (frame >= 5 || delay != 0) : (frame >= count || delay == 0)))
        throw std::runtime_error("Capa, fotograma o intervalo TFT inválido.");
    if (rect.left >= rect.right || rect.top >= rect.bottom || rect.right > TftWidth ||
        rect.bottom > TftHeight)
        throw std::runtime_error("Rectángulo TFT inválido.");
    if (count > 1 && (rect.left || rect.top || rect.right != TftWidth || rect.bottom != TftHeight))
        throw std::runtime_error("Recorte parcial únicamente estático.");
    std::vector<std::uint8_t> wire;
    wire.reserve((rect.right - rect.left) * (rect.bottom - rect.top) * 2);
    for (unsigned x = rect.left; x < rect.right; ++x)
        for (unsigned y = rect.top; y < rect.bottom; ++y) {
            const auto i = 3 * (y * TftWidth + x);
            const unsigned value = ((unsigned(rgb[i]) >> 3) << 11) |
                                   ((unsigned(rgb[i + 1]) >> 2) << 5) | (unsigned(rgb[i + 2]) >> 3);
            wire.push_back(static_cast<std::uint8_t>(value >> 8));
            wire.push_back(static_cast<std::uint8_t>(value));
        }
    TftImagePackets result;
    auto& a = result.prepare;
    a[0] = 0xA5;
    a[1] = static_cast<std::uint8_t>(frame);
    a[2] = static_cast<std::uint8_t>(count);
    a[3] = static_cast<std::uint8_t>(delay);
    const auto size = wire.size();
    a[4] = static_cast<std::uint8_t>(size);
    a[5] = static_cast<std::uint8_t>(size >> 8);
    // Right/bottom are exclusive. Official numeric checksum argument 0 = BIT7.
    a[8] = static_cast<std::uint8_t>(rect.left);
    a[9] = static_cast<std::uint8_t>(rect.top);
    a[10] = static_cast<std::uint8_t>(rect.right);
    a[11] = static_cast<std::uint8_t>(rect.bottom);
    a[16] = static_cast<std::uint8_t>(size >> 16);
    a[17] = static_cast<std::uint8_t>(size >> 24);
    unsigned prepSum = 0;
    for (unsigned i = 0; i < 7; ++i)
        prepSum += a[i];
    a[7] = static_cast<std::uint8_t>(255 - (prepSum & 255));
    for (std::size_t off = 0, index = 0; off < size; off += 56, ++index) {
        Block b{};
        b[0] = 0x25;
        b[1] = a[1];
        b[2] = a[2];
        b[3] = a[3];
        b[4] = static_cast<std::uint8_t>(index);
        b[5] = static_cast<std::uint8_t>(index >> 8);
        const auto len = (std::min)(std::size_t(56), size - off);
        b[6] = static_cast<std::uint8_t>(len);
        unsigned sum = 0;
        for (unsigned i = 0; i < 7; ++i)
            sum += b[i];
        b[7] = static_cast<std::uint8_t>(255 - (sum & 255));
        std::copy_n(wire.begin() + off, len, b.begin() + 8);
        result.data.push_back(b);
    }
    return result;
}

TftImagePackets buildTftImagePackets(const TftRgb& rgb, unsigned layerIndex) {
    return buildTftFramePackets(rgb, layerIndex, 1, 0);
}

}
