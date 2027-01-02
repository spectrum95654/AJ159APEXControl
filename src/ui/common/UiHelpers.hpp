#pragma once
// Utilidades de diálogo compartidas por los editores.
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

namespace aj159apexcontrol::uicommon {
void set(HWND w, int id, const std::wstring& s);
std::wstring text(HWND w, int id);
unsigned number(const std::wstring& s, unsigned max);
unsigned selection(HWND w, int id, unsigned count);
void items(HWND w, int id, unsigned count);
void error(HWND w, const std::exception& e);
bool confirm(HWND w, const wchar_t* msg);
std::wstring libraryFolder(const wchar_t* ext);
std::wstring filePath(HWND w, bool save, const wchar_t* filter, const wchar_t* ext);
}
