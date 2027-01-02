#pragma once
#include <windows.h>
#include "core/Protocol.h"
#include "ui/EditorPage.h"

namespace aj159apexcontrol {
bool isTftBusy(const EditorPage& page) noexcept;
EditorPage createTftPage(HWND owner);
EditorPage createMacroPage(HWND owner, Mode mode);
}
