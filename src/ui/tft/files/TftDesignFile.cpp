#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void saveDesign(const std::wstring& path, const TftState& s) {
    std::ofstream f(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
    const char header[] = {
        'A', 'J', 'T', '1', static_cast<char>(s.frames.size()), static_cast<char>(s.delay)};
    f.write(header, sizeof(header));
    for (const auto& frame : s.frames)
        f.write(reinterpret_cast<const char*>(frame.data()), frame.size());
    if (!f)
        throw std::runtime_error("No se pudo guardar el diseño.");
}

void loadDesign(const std::wstring& path, TftState& s) {
    std::ifstream f(std::filesystem::path(path), std::ios::binary);
    unsigned char h[6]{};
    f.read(reinterpret_cast<char*>(h), 6);
    if (!f || h[0] != 'A' || h[1] != 'J' || h[2] != 'T' || h[3] != '1' || !h[4] ||
        h[4] > TftMaxFrames || !h[5])
        throw std::runtime_error("Diseño inválido.");
    std::vector<TftRgb> frames(h[4]);
    for (auto& frame : frames)
        f.read(reinterpret_cast<char*>(frame.data()), frame.size());
    if (!f || f.peek() != std::char_traits<char>::eof())
        throw std::runtime_error("Longitud de diseño inválida.");
    s.frames = std::move(frames);
    s.delay = h[5];
    s.index = 0;
}

}
