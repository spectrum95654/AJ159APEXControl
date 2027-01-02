#include "MacroInternal.hpp"

namespace aj159apexcontrol {
using namespace macro;

EditorPage createMacroPage(HWND owner, Mode mode) {
    auto s = std::make_shared<MacroState>();
    s->mode = mode;
    auto w = CreateDialogParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_MACRO_EDITOR),
                                owner, macroDialog, reinterpret_cast<LPARAM>(s.get()));
    return {w, w ? s : nullptr};
}

}
