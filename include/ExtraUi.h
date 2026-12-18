#pragma once
#include <windows.h>
#include "Protocol.h"
#include "EditorPage.h"
namespace aj159apexcontrol {
bool isTftBusy(const EditorPage& page) noexcept;
EditorPage createTftPage(HWND owner);
EditorPage createMacroPage(HWND owner,Mode mode);
void openCountdownEditor(HWND owner,Mode mode);
}
