#pragma once
// Declaraciones internas del editor de macros.
#include "ui/ExtraUi.h"
#include "device/Hid.h"
#include "ui/UiDialog.h"
#include "GDIColorPicker.hpp"
#include "GDIGrid.hpp"
#include "GDIPopup.hpp"
#include "GDIResources.hpp"
#include "GDIScrollBar.hpp"
#include "GDIAction.hpp"
#include "GDIWindow.hpp"
#include "ui/Resource.h"
#include "../common/KeyMap.hpp"
#include "core/Text.h"
#include "core/TftImage.h"
#include "core/Macro.h"
#include <commdlg.h>
#include <commctrl.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <iterator>
#include <cstdlib>
#include <cwchar>
#include <algorithm>
#include <array>
#include <memory>
#include <sstream>
#include <iomanip>
#include <thread>
#include <string>
#include <fstream>
#include <filesystem>
#include <set>
#include "../common/UiHelpers.hpp"

namespace aj159apexcontrol::macro {
using namespace uicommon;

struct MacroState {
    Mode mode;
    MacroBytes snapshot{};
    unsigned slot = 0;
    bool loaded = false;
    std::vector<MacroEvent> rows;
};

void macroEnabled(HWND w, MacroState& s, bool loaded);
std::wstring macroText(const MacroDraft& d);
int signedNumber(const std::wstring& value);
MacroDraft parseMacroText(HWND w, const std::wstring& input);
MacroDraft draftMacro(HWND w);

struct ClipboardClose {
    ~ClipboardClose() {
        CloseClipboard();
    }
};

std::wstring macroClipboardRead(HWND w);
void macroClipboardWrite(HWND w, const std::wstring& value);
void macroGridText(void* context, int row, int col, wchar_t* b, int cap) noexcept;
void macroRows(HWND w, const MacroDraft& d);
bool macroGridEdit(void* context, int row, int col, const wchar_t* value) noexcept;
gdi_engine::GridEditSpec macroGridSpec(void* context, int row, int col) noexcept;
bool createMacroGrid(HWND w, MacroState& s);

struct RecordState {
    MacroDraft draft;
    std::set<unsigned> held;
    ULONGLONG last = 0;
    bool full = false;
};

unsigned recordHid(WPARAM key, LPARAM flags);
void recordEvent(HWND control, RecordState& s, unsigned code, bool down);
LRESULT CALLBACK recordProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
INT_PTR CALLBACK recordDialog(HWND w, UINT m, WPARAM wp, LPARAM lp);
INT_PTR CALLBACK macroDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);

// Acciones de MacroDialog.cpp
INT_PTR onMacroInit(HWND w, LPARAM lp);
INT_PTR readMacroSlot(HWND w, MacroState* s);
INT_PTR applyMacroSlot(HWND w, MacroState* s);
INT_PTR eraseMacroSlot(HWND w, MacroState* s);
INT_PTR recordMacro(HWND w);
INT_PTR editMacroEvents(HWND w, int id);

}
