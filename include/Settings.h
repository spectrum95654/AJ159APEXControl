#pragma once
#include <windows.h>
#include "Protocol.h"
namespace aj159apexcontrol {
enum class Editor { General, Dpi, Buttons };
void openEditor(HWND owner, Mode mode, Editor editor);
}
