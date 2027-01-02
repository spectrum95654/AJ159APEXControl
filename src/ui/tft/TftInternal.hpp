#pragma once
// Declaraciones internas del editor TFT.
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
#include "../common/UiHelpers.hpp"

namespace aj159apexcontrol::tft {
using namespace uicommon;

struct GdiPlus {
    ULONG_PTR token = 0;

    GdiPlus() {
        Gdiplus::GdiplusStartupInput in;
        if (Gdiplus::GdiplusStartup(&token, &in, nullptr) != Gdiplus::Ok)
            throw std::runtime_error("No se inició GDI+.");
    }

    ~GdiPlus() {
        Gdiplus::GdiplusShutdown(token);
    }
};

struct TftState {
    std::vector<TftRgb> frames;
    unsigned delay = 50, index = 0;
    bool busy = false, playing = false;
    std::thread worker;
    gdi_engine::DibSurface previewDib;
    gdi_engine::ScrollBar thumbScroll;
    HWND page = nullptr;
    gdi_engine::ColorPickerPanel picker;
    std::wstring result;
    COLORREF color = RGB(255, 255, 255);
    std::vector<TftRgb> undo, redo;
    bool drawing = false, erase = false, eraserSelected = false;
    int lastX = 0, lastY = 0;
    unsigned tool = 0;
    TftRect region{};
    bool regionValid = false;
    int startX = 0, startY = 0;
};

void gdCheck(Gdiplus::Status s);
void fillBitmap(Gdiplus::Bitmap& bmp, const TftRgb& frame);
std::vector<TftRgb> loadImage(const wchar_t* path, unsigned& delay);
void saveDesign(const std::wstring& path, const TftState& s);
void loadDesign(const std::wstring& path, TftState& s);
inline constexpr int ThumbScrollId = 535, ThumbColumns = 4;
int thumbRows(HWND w);
void updateThumbScroll(HWND w, TftState& s, bool reveal = true);
void preview(HWND w, TftState& s);
void drawTftFrame(TftState& s, HDC dc, RECT b, const TftRgb& rgb);
RECT thumbBounds(unsigned dpi, int index);
void drawThumbnails(HWND control, HDC dc, RECT b, TftState& s);
void rememberFrame(TftState& s);
void resetHistory(TftState& s);
void paintLine(TftState& s, int x, int y);
LRESULT CALLBACK canvasProc(HWND control, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id,
                            DWORD_PTR ref);
LRESULT CALLBACK thumbsProc(HWND control, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id,
                            DWORD_PTR ref);
inline constexpr UINT TftProgress = WM_APP + 40, TftFinished = WM_APP + 41;
void tftProgress(void* context, unsigned done, unsigned total);
void tftIcon(HWND w, int id, gdi_engine::Glyph glyph, bool selected = false,
             COLORREF sample = CLR_INVALID);
void tftEnabled(HWND w, TftState& s);
INT_PTR CALLBACK tftTextDialog(HWND w, UINT m, WPARAM wp, LPARAM lp);
void drawTftText(TftRgb& frame, const std::wstring& value, COLORREF color);
void exportPng(const std::wstring& path, const TftRgb& frame);
INT_PTR CALLBACK tftDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);

// Acciones de TftDialog.cpp
INT_PTR uploadImages(HWND w, TftState* s);
INT_PTR uploadRegion(HWND w, TftState* s);
INT_PTR clearDeviceImages(HWND w, TftState* s);
INT_PTR openImages(HWND w, TftState* s, int id);
INT_PTR loadOrSaveDesign(HWND w, TftState* s, int id);
INT_PTR exportGif(HWND w, TftState* s);
INT_PTR editFrames(HWND w, TftState* s, int id);
INT_PTR editCanvasHistory(HWND w, TftState* s, int id);
INT_PTR newDesign(HWND w, TftState* s);
INT_PTR insertText(HWND w, TftState* s);
INT_PTR toggleColorPicker(HWND w, TftState* s);
INT_PTR onTftInit(HWND w, LPARAM lp);
INT_PTR onTftDrawItem(TftState* s, WPARAM wp, LPARAM lp);
INT_PTR onTftProgress(HWND w, WPARAM wp, LPARAM lp);
INT_PTR onTftFinished(HWND w, TftState* s);

}
