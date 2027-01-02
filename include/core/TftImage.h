#pragma once
#include "core/Protocol.h"
#include <vector>

namespace aj159apexcontrol {
inline constexpr unsigned TftWidth = 128, TftHeight = 128;
using TftRgb = std::array<std::uint8_t, TftWidth * TftHeight * 3>;

struct TftRect {
    unsigned left = 0, top = 0, right = TftWidth, bottom = TftHeight;
};

struct TftImagePackets {
    Block prepare{};
    std::vector<Block> data;
};

// Input RGB888 in row-major order; official wire data is column-major RGB565 BE.
// layerIndex: zero-based 0..4, full screen, single frame. No device IO.
// APEX descriptor: 7 MiB, 4 KiB sectors, five reserved static layers.
inline constexpr unsigned TftSector = 4096,
                          TftFrameStorage = TftSector * (TftWidth * TftHeight * 2 / TftSector + 1);
inline constexpr unsigned TftMaxFrames = (7 * 1024 * 1024 - TftSector) / TftFrameStorage - 5;
static_assert(TftMaxFrames == 194, "APEX GIF frame limit");
std::vector<std::uint8_t> encodeTftGif(const std::vector<TftRgb>& frames, unsigned delay);
TftImagePackets buildTftFramePackets(const TftRgb& rgb, unsigned frame, unsigned count,
                                     unsigned delay, TftRect rect = {});
TftImagePackets buildTftImagePackets(const TftRgb& rgb, unsigned layerIndex);
// Experimental direct base transfer; no mouse routing or firmware operations.
void uploadTft(Transport& io, const std::vector<TftRgb>& frames, unsigned layer, unsigned delay,
               void (*progress)(void*, unsigned, unsigned) = nullptr, void* context = nullptr,
               TftRect rect = {});
}
