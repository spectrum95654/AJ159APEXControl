#include "../ProtocolInternal.hpp"

namespace aj159apexcontrol {
using namespace protocol_detail;

MacroBytes Protocol::readMacro(unsigned slot) {
    MacroBytes raw{};
    for (unsigned page = 0; page < 4; ++page) {
        const auto req = macroReadPacket(slot, page);
        const auto reply = query(req);
        if (reply == req || looksLikeStatus(reply))
            throw std::runtime_error("Respuesta macro inesperada o eco.");
        std::copy(reply.begin(), reply.end(), raw.begin() + 64 * page);
    }
    return raw;
}

bool Protocol::applyMacro(unsigned slot, const MacroBytes& snapshot, const MacroBytes& draft,
                          MacroBytes* verified, bool allowEmpty) {
    const auto packets = macroWritePackets(slot, draft, allowEmpty);
    const auto expected = decodeMacro(draft);
    decodeMacro(snapshot);
    const auto before = readMacro(slot);
    if (before != snapshot || readMacro(slot) != before)
        throw std::runtime_error("Macro cambió o lectura inconsistente; vuelve a leer.");
    if (decodeMacro(before) == expected) {
        if (verified)
            *verified = before;
        return false;
    }
    for (const auto& packet : packets)
        writeBlock(packet);
    io.delay(500);
    const auto after = readMacro(slot);
    if (decodeMacro(after) != expected || readMacro(slot) != after)
        throw std::runtime_error("Macro escrita pero no verificada; no se repite automáticamente.");
    if (verified)
        *verified = after;
    return true;
}

}
