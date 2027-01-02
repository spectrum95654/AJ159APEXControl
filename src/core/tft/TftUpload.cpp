#include "TftCodecInternal.hpp"

namespace aj159apexcontrol {
using namespace tft_codec;

void uploadTft(Transport& io, const std::vector<TftRgb>& frames, unsigned layer, unsigned delay,
               void (*progress)(void*, unsigned, unsigned), void* context, TftRect rect) {
    if (io.mode() != Mode::Receiver || frames.empty() || frames.size() > TftMaxFrames ||
        layer >= 5 || (frames.size() > 1 && (layer != 0 || delay < 1 || delay > 255)))
        throw std::runtime_error(
            "Transferencia TFT inválida: base directa, 1–194 cuadros; GIF usa capa 1.");
    const auto count = static_cast<unsigned>(frames.size());
    // One A5 handshake for the entire GIF, as in drawFrameToKeyboardGIF.
    const auto first = buildTftFramePackets(frames[0], count == 1 ? layer : 0, count,
                                            count == 1 ? 0 : delay, rect);
    bool ready = false;
    for (unsigned attempt = 0; attempt < 11; ++attempt) {
        io.send(pack(first.prepare));
        io.delay(100);
        const auto ack = io.receive();
        Block b{};
        std::copy(ack.begin() + 1, ack.end(), b.begin());
        if (ack[0] != 0 || b == first.prepare || b[0] != 0xA5)
            throw std::runtime_error("A5: respuesta sin identidad válida; no se envían píxeles.");
        if (b[1] == 1) {
            ready = true;
            break;
        }
        if (b[1] != 0)
            throw std::runtime_error("A5 rechazado por la base.");
        io.delay(100);
    }
    if (!ready)
        throw std::runtime_error("A5 no confirmó preparación; no se enviaron píxeles.");
    io.delay(100);
    for (unsigned i = 0; i < count; ++i) {
        auto packets = i == 0 ? first : buildTftFramePackets(frames[i], i, count, delay);
        for (const auto& b : packets.data) {
            io.delay(3);
            io.send(pack(b));
        }
        if (progress)
            progress(context, i + 1, count);
    }
    io.delay(500); // no documented image readback; caller must not claim verification
}

}
