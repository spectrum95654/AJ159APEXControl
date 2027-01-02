#include "TftInternal.hpp"

namespace aj159apexcontrol {
using namespace tft;

bool isTftBusy(const EditorPage& page) noexcept {
    return page.window && page.state && static_cast<const TftState*>(page.state.get())->busy;
}

EditorPage createTftPage(HWND owner) {
    auto s = std::make_shared<TftState>();
    auto w = CreateDialogParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_TFT_EDITOR), owner,
                                tftDialog, reinterpret_cast<LPARAM>(s.get()));
    return {w, w ? s : nullptr};
}

}
