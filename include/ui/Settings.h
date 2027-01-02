#pragma once
#include <windows.h>
#include "core/Protocol.h"
#include "ui/EditorPage.h"

namespace aj159apexcontrol {
enum class Editor {
    General,
    Dpi,
    Buttons
};
EditorPage createEditorPage(HWND owner, Mode mode, Editor editor);
}
