#include "SettingsInternal.hpp"

namespace aj159apexcontrol {
using namespace settings;

EditorPage createEditorPage(HWND owner, Mode mode, Editor editor) {
    auto state = std::make_shared<State>();
    state->mode = mode;
    state->editor = editor;
    auto w = CreateDialogParamW(GetModuleHandleW(nullptr),
                                MAKEINTRESOURCEW(editor == Editor::General ? IDD_GENERAL_EDITOR
                                                 : editor == Editor::Dpi   ? IDD_DPI_EDITOR
                                                                           : IDD_EDITOR),
                                owner,
                                editor == Editor::General ? generalDialog
                                : editor == Editor::Dpi   ? dpiDialog
                                                          : buttonDialog,
                                reinterpret_cast<LPARAM>(state.get()));
    return {w, w ? state : nullptr};
}

}
