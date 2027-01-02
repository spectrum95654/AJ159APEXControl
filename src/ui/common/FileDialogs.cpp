#include "UiHelpers.hpp"

namespace aj159apexcontrol::uicommon {

std::wstring libraryFolder(const wchar_t* ext) {
    wchar_t root[32768]{};
    const auto n =
        GetEnvironmentVariableW(L"LOCALAPPDATA", root, static_cast<DWORD>(std::size(root)));
    if (!n || n >= std::size(root))
        return {};
    const wchar_t* category = lstrcmpiW(ext, L"ajm") == 0   ? L"Macros"
                              : lstrcmpiW(ext, L"ajt") == 0 ? L"TFT"
                                                            : nullptr;
    if (!category)
        return {};
    auto p = std::filesystem::path(root) / L"GDIEngineApps" / L"AjazzControl" / category;
    std::error_code ec;
    std::filesystem::create_directories(p, ec);
    return ec ? std::wstring{} : p.wstring();
}

std::wstring filePath(HWND w, bool save, const wchar_t* filter, const wchar_t* ext) {
    const auto folder = libraryFolder(ext);
    wchar_t path[32768]{};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = GetAncestor(w, GA_ROOTOWNER);
    of.lpstrFilter = filter;
    of.lpstrFile = path;
    of.nMaxFile = static_cast<DWORD>(std::size(path));
    of.lpstrDefExt = ext;
    of.lpstrInitialDir = folder.empty() ? nullptr : folder.c_str();
    of.Flags =
        OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return (save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of)) ? path : L"";
}

}
