#pragma once
#include "Protocol.h"
#include <vector>
namespace aj159apexcontrol {
inline constexpr unsigned TftWidth=128,TftHeight=128;
using TftRgb=std::array<std::uint8_t,TftWidth*TftHeight*3>;
struct TftImagePackets { Block prepare{}; std::vector<Block> data; };
// Input RGB888 in row-major order; official wire data is column-major RGB565 BE.
// layerIndex: zero-based 0..4, full screen, single frame. No device IO.
inline constexpr unsigned TftMaxFrames=20; // conservative local cap
TftImagePackets buildTftFramePackets(const TftRgb& rgb,unsigned frame,unsigned count,unsigned delay);
TftImagePackets buildTftImagePackets(const TftRgb& rgb,unsigned layerIndex);
// Experimental direct base transfer; no mouse routing or firmware operations.
void uploadTft(Transport& io,const std::vector<TftRgb>& frames,unsigned layer,unsigned delay,void(*progress)(void*,unsigned,unsigned)=nullptr,void* context=nullptr);
}
