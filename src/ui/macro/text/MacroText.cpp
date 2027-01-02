#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

std::wstring macroText(const MacroDraft& d) {
    std::wostringstream out;
    for (auto e : d.events) {
        if (e.code == 0xF9) {
            out << L"move " << std::dec << e.dx << L' ' << e.dy << L' ' << e.delay << L"\r\n";
            continue;
        }
        out << std::uppercase << std::hex << std::setw(2) << std::setfill(L'0') << e.code << L' '
            << (e.down ? L"down" : L"up") << L' ' << std::dec << e.delay << L"\r\n";
    }
    return out.str();
}

int signedNumber(const std::wstring& value) {
    size_t end = 0;
    const auto n = std::stoi(value, &end);
    if (end != value.size() || n < -128 || n > 127)
        throw std::runtime_error("X/Y: -128 a 127.");
    return n;
}

MacroDraft parseMacroText(HWND w, const std::wstring& input) {
    MacroDraft d;
    d.repeats = number(text(w, IDC_MACRO_REPEAT), 65535);
    std::wistringstream lines(input);
    std::wstring line;
    while (std::getline(lines, line)) {
        std::wistringstream row(line);
        std::wstring key, action, delay, extra;
        if (!(row >> key))
            continue;
        if (key == L"move") {
            std::wstring x, y, ms;
            if (!(row >> x >> y >> ms) || row >> extra)
                throw std::runtime_error("Formato: move X Y ms.");
            d.events.push_back({0xF9, false, number(ms, 65535), signedNumber(x), signedNumber(y)});
            continue;
        }
        if (!(row >> action >> delay) || row >> extra || key.size() != 2 ||
            key.find_first_not_of(L"0123456789abcdefABCDEF") != std::wstring::npos ||
            (action != L"down" && action != L"up"))
            throw std::runtime_error("Formato de evento: 04 down 100.");
        d.events.push_back({static_cast<unsigned>(std::stoul(key, nullptr, 16)), action == L"down",
                            number(delay, 65535)});
    }
    return d;
}

MacroDraft draftMacro(HWND w) {
    auto* s = reinterpret_cast<MacroState*>(GetWindowLongPtrW(w, DWLP_USER));
    return {number(text(w, IDC_MACRO_REPEAT), 65535), s->rows};
}

}
