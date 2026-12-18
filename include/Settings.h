#pragma once
#include <windows.h>
#include "Protocol.h"
#include "EditorPage.h"
namespace aj159apexcontrol {
enum class Editor { General, Dpi, Buttons };
EditorPage createEditorPage(HWND owner, Mode mode, Editor editor);
}
