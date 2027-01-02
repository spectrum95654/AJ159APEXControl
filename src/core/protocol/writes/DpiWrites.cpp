#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

Block buildDpiWrite(const Block& current, unsigned profile, unsigned level, unsigned dpi) {
    // Legacy CLI only edits an already enabled, symmetric level. Use the same
    // builder as the GUI to preserve RGB, validate the range and protect D4.
    if (level >= 8 || dpi == 0)
        throw std::runtime_error("D4 o DPI inválido.");
    const auto x = readLe16(current, 8 + 2 * level);
    if (!x || x != readLe16(current, 24 + 2 * level))
        throw std::runtime_error("Nivel deshabilitado o tablas DPI distintas; usa el editor X/Y.");
    const unsigned rgb = (unsigned(current[40 + 3 * level]) << 16) |
                         (unsigned(current[41 + 3 * level]) << 8) | current[42 + 3 * level];
    return buildLevelWriteXY(current, profile, level, dpi, dpi, rgb, false);
}

Block buildLevelWrite(const Block& current, unsigned profile, unsigned level, unsigned dpi,
                      unsigned rgb, bool select) {
    if (level < 8 && readLe16(current, 8 + 2 * level) != readLe16(current, 24 + 2 * level))
        throw std::runtime_error("Usa el editor X/Y para tablas distintas.");
    return buildLevelWriteXY(current, profile, level, dpi, dpi, rgb, select);
}

Block buildLevelWriteXY(const Block& current, unsigned profile, unsigned level, unsigned dpi,
                        unsigned y, unsigned rgb, bool select) {
    if (level >= 8)
        throw std::runtime_error("Nivel DPI inválido.");
    auto levels = readDpiTable(current);
    levels[level] = {dpi, y, rgb};
    return buildDpiTableWrite(current, profile, levels, select ? level : current[2]);
}

}
