#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

ButtonAction presetAction(unsigned i) {
    if (i < presetCount)
        return presets[i].action;
    const auto n = i - presetCount;
    return {9, static_cast<std::uint8_t>(n % 3), static_cast<std::uint8_t>(n / 3), 0};
}

std::wstring actionText(const ButtonAction& a) {
    std::wstring s;
    for (auto v : a) {
        if (!s.empty())
            s += L" ";
        s += hex(v, 2);
    }
    return s;
}

ButtonAction parseAction(HWND w) {
    std::wistringstream in(get(w, IDC_VALUE));
    std::wstring token;
    ButtonAction a{};
    for (auto& v : a) {
        if (!(in >> token) || token.size() != 2 ||
            token.find_first_not_of(L"0123456789abcdefABCDEF") != std::wstring::npos)
            throw std::runtime_error("Introduce exactamente 4 bytes HEX, separados por espacios.");
        v = static_cast<std::uint8_t>(std::stoul(token, nullptr, 16));
    }
    if (in >> token)
        throw std::runtime_error("Demasiados bytes.");
    if (!validButtonAction(a))
        throw std::runtime_error("Asignación no validada. Usa una acción conocida.");
    return a;
}

std::wstring presetLabel(unsigned j) {
    if (j < presetCount)
        return presets[j].label;
    const auto n = j - presetCount;
    constexpr const wchar_t* modes[] = {L"Repeticiones", L"Alternar", L"Mientras se pulsa"};
    return L"Macro " + std::to_wstring(n / 3 + 1) + L" — " + modes[n % 3];
}

std::wstring actionLabel(const ButtonAction& a) {
    for (unsigned j = 1; j < presetCount + macroActionCount; ++j)
        if (a == presetAction(j))
            return presetLabel(j);
    if (buttonActionCategory(a) == 1) {
        std::wstring result;
        for (unsigned j = 1; j < 4; ++j)
            if (a[j]) {
                if (!result.empty())
                    result += L" + ";
                result += keyName(a[j]);
            }
        if (!result.empty())
            return result;
    }
    if (a[0] == 0x0B)
        return L"Repetición: " + keyName(a[1]) + L" / " + std::to_wstring(a[2]) + L" ms / " +
               std::to_wstring(a[3]);
    return L"Personalizado: " + actionText(a);
}

}
