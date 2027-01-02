#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void paintLine(TftState& s, int x, int y) {
    auto& rgb = s.frames[s.index];
    int px = s.lastX, py = s.lastY;
    const int dx = std::abs(x - px), dy = -std::abs(y - py), sx = px < x ? 1 : -1,
              sy = py < y ? 1 : -1;
    int err = dx + dy;
    const auto c = s.erase ? RGB(0, 0, 0) : s.color;
    for (;;) {
        const auto i = 3 * (py * 128 + px);
        rgb[i] = GetRValue(c);
        rgb[i + 1] = GetGValue(c);
        rgb[i + 2] = GetBValue(c);
        if (px == x && py == y)
            break;
        const int e = 2 * err;
        if (e >= dy) {
            err += dy;
            px += sx;
        }
        if (e <= dx) {
            err += dx;
            py += sy;
        }
    }
    s.lastX = x;
    s.lastY = y;
}

}
