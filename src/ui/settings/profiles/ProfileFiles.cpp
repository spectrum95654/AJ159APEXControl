#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

std::wstring parameterPath(HWND w, bool save) {
    wchar_t path[32768]{};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = GetAncestor(w, GA_ROOTOWNER);
    of.lpstrFilter = L"Parámetros APEX\0*.ajp\0\0";
    of.lpstrFile = path;
    of.nMaxFile = 32768;
    of.lpstrDefExt = L"ajp";
    of.Flags =
        OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) ? path : L"";
}

void stageParameters(HWND w, State& s, const GeneralValues& v) {
    buildGeneralWrite(s.block, v); // prevalidate without HID IO
    sliderValue(w, IDC_GEN_DEBOUNCE, IDC_GEN_DEBOUNCE_VALUE, v[0], 10);
    sliderValue(w, IDC_GEN_SCROLL, IDC_GEN_SCROLL_VALUE, v[2], 255);
    checkValue(w, IDC_GEN_RIPPLE, v[3]);
    selectOption(w, IDC_GEN_LOD, v[4]);
    checkValue(w, IDC_GEN_STRAIGHT, v[5]);
    selectOption(w, IDC_GEN_SLEEP_BT, v[6]);
    selectOption(w, IDC_GEN_SLEEP_RF, v[7]);
    set(w, IDC_GEN_DOUBLE, std::to_wstring(v[8]));
    set(w, IDC_GEN_BTNWHEEL, std::to_wstring(v[9]));
}

std::wstring backupPath(HWND w, bool save, bool single) {
    wchar_t path[32768]{};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = GetAncestor(w, GA_ROOTOWNER);
    of.lpstrFilter = single ? L"Perfil APEX\0*.ajf\0\0" : L"Respaldo integral APEX\0*.ajb\0\0";
    of.lpstrFile = path;
    of.nMaxFile = 32768;
    of.lpstrDefExt = single ? L"ajf" : L"ajb";
    of.Flags =
        OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) ? path : L"";
}

}
