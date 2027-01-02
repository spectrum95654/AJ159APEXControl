#pragma once
// Declaraciones internas de las páginas del editor.
#include "GDIWindow.hpp"
#include "GDIWidgets.hpp"
#include "ui/EditorPage.h"
#include "ui/Resource.h"
#include "GDIAction.hpp"
#include "GDIPopup.hpp"
#include "ui/UiDialog.h"
#include "GDIControls.hpp"
#include "GDIWidgets.hpp"
#include "GDIDropdown.hpp"
#include "GDIInput.hpp"
#include "GDIRoundedCheckbox.hpp"
#include <vector>
#include <string>
#include <algorithm>

namespace aj159apexcontrol::page {
using namespace gdi_engine;
void paintCards(HWND h, HDC dc);
LRESULT CALLBACK pageTheme(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR);

template <Glyph G> void menuIcon(HDC dc, RECT r, COLORREF ink, COLORREF paper) noexcept {
    const int h = r.bottom - r.top, cy = (r.top + r.bottom) / 2;
    const int n = (std::max)(1, h * 2 / 3);
    draw_ui_glyph(dc, r.left + n / 2, cy, n, G, ink, paper);
    draw_ui_glyph(dc, r.right - h / 6, cy, (std::max)(1, h / 3), Glyph::ArrowDown, ink, paper);
}

ActionPresentation presentation(int id);
void replaceControl(HWND page, HWND old, const wchar_t* cls);

// Sustituye la barra de título de Windows por el encabezado de GDIEngine.
struct PopupHeader {
    gdi_engine::WindowHeader header;
    wchar_t title[96]{};
};

LRESULT CALLBACK popupHeaderProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data);
void attachHeader(HWND w);
}
