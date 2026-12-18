#pragma once
#include <windows.h>
#include <memory>
namespace aj159apexcontrol {
// The caller owns the state until the child HWND is destroyed. Never destroy a busy TFT page.
struct EditorPage { HWND window=nullptr; std::shared_ptr<void> state; };
inline constexpr UINT PageBusy=WM_APP+72, PageChanged=WM_APP+73, PageLayoutChanged=WM_APP+75;
void styleEditorPage(HWND window,bool embedded=true);
void destroyEditorPage(EditorPage& page);
}
