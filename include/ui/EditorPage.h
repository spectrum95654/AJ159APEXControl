#pragma once
#include <windows.h>
#include <memory>
#include <initializer_list>

namespace aj159apexcontrol {
// The caller owns the state until the child HWND is destroyed. Never destroy a busy TFT page.
struct EditorPage {
    HWND window = nullptr;
    std::shared_ptr<void> state;
};

inline constexpr UINT PageChanged = WM_APP + 73, PageLayoutChanged = WM_APP + 75,
                      PageStatus = WM_APP + 76, PageTftLayout = WM_APP + 77;

inline void pageStatus(HWND page, const wchar_t* message) {
    SendMessageW(GetAncestor(page, GA_ROOT), PageStatus, reinterpret_cast<WPARAM>(page),
                 reinterpret_cast<LPARAM>(message));
}

void editorActionMenu(HWND page, int anchor, std::initializer_list<int> ids);
void layoutEditorPage(HWND window, int availableHeight = 0);
void styleEditorPage(HWND window, bool embedded = true);
void destroyEditorPage(EditorPage& page);
}
