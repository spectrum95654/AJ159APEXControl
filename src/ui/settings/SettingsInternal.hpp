#pragma once
// Declaraciones internas de los editores de botones, DPI y parámetros.
#include "ui/UiDialog.h"
#include "ui/ButtonEditorModel.h"
#include "GDIGrid.hpp"
#include "GDIAction.hpp"
#include "GDIControls.hpp"
#include "GDIDropdown.hpp"
#include "GDIInput.hpp"
#include "GDIDialog.hpp"
#include "GDIColorPicker.hpp"
#include "core/Text.h"
#include "ui/Settings.h"
#include "core/ProfileBackup.h"
#include "core/Macro.h"
#include "ui/Resource.h"
#include "../common/KeyMap.hpp"
#include "device/Hid.h"
#include "device/DeviceManager.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <vector>
#include <sstream>
#include <iomanip>
#include <string>
#include <utility>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <commdlg.h>
#include <commctrl.h>
#include "../common/UiHelpers.hpp"

namespace aj159apexcontrol::settings {
using uicommon::set;

struct State {
    Mode mode;
    Editor editor;
    Block block{};
    unsigned profile = 0;
    bool loaded = false;
    DpiTable dpi{};
    unsigned selected = 0, category = 0, countdown = 30;
    unsigned limitIndex = 1;
    std::array<unsigned, 8> dpiSliderBaseline{};
    gdi_engine::ColorPickerPanel picker;
    HWND dpiPage = nullptr;
    unsigned colorRow = 0;
    int undoRow = -1;
    ButtonAction undoAction{};
};

inline constexpr int ButtonRow = 700, ButtonUndo = 710;

struct Preset {
    const wchar_t* label;
    ButtonAction action;
};

inline constexpr Preset presets[] = {{L"Personalizado (4 bytes HEX)", {}},
                                     {L"Deshabilitar", {0, 0, 0, 0}},
                                     {L"Clic izquierdo", {1, 0, 0xF0, 0}},
                                     {L"Clic derecho", {1, 0, 0xF1, 0}},
                                     {L"Clic central", {1, 0, 0xF2, 0}},
                                     {L"Atrás", {1, 0, 0xF3, 0}},
                                     {L"Adelante", {1, 0, 0xF4, 0}},
                                     {L"Rueda arriba", {1, 0, 0xF5, 1}},
                                     {L"Rueda abajo", {1, 0, 0xF5, 255}},
                                     {L"Silenciar", {3, 0, 0xE2, 0}},
                                     {L"Subir volumen", {3, 0, 0xE9, 0}},
                                     {L"Bajar volumen", {3, 0, 0xEA, 0}},
                                     {L"Pista anterior", {3, 0, 0xB6, 0}},
                                     {L"Pista siguiente", {3, 0, 0xB5, 0}},
                                     {L"Reproducir / pausa", {3, 0, 0xCD, 0}},
                                     {L"Detener reproducción", {3, 0, 0xB7, 0}},
                                     {L"Calculadora", {3, 0, 0x92, 1}},
                                     {L"Correo", {3, 0, 0x8A, 1}},
                                     {L"Mi PC", {3, 0, 0x94, 1}},
                                     {L"Buscar", {3, 0, 0x21, 2}},
                                     {L"Inicio navegador", {3, 0, 0x23, 2}},
                                     {L"Atrás navegador", {3, 0, 0x24, 2}},
                                     {L"Actualizar navegador", {3, 0, 0x27, 2}},
                                     {L"Abrir reproductor multimedia", {3, 0, 0x83, 1}},
                                     {L"Aumentar brillo", {3, 0, 0x6F, 0}},
                                     {L"Reducir brillo", {3, 0, 0x70, 0}},
                                     {L"Reducir zoom", {0, 0, 0xE3, 0x2D}},
                                     {L"Aumentar zoom", {0, 0, 0xE3, 0x2E}},
                                     {L"Activar / desactivar micrófono", {6, 0x80, 0, 0}},
                                     {L"Perfil siguiente", {8, 0, 1, 0}},
                                     {L"Perfil anterior", {8, 0, 2, 0}},
                                     {L"Ciclo de perfiles", {8, 0, 3, 0}},
                                     {L"Cuenta regresiva", {0x0A, 24, 0, 0}},
                                     {L"DPI Cycle", {0x14, 0, 0, 0}},
                                     {L"DPI +", {0x14, 0, 1, 0}},
                                     {L"DPI -", {0x14, 0, 2, 0}},
                                     {L"Tecla A", {0, 4, 0, 0}},
                                     {L"Ctrl+C", {0, 0xE0, 6, 0}},
                                     {L"Ctrl+Shift+Esc", {0, 0xE0, 0xE1, 0x29}},
                                     {L"Rapid-fire A (100 ms, 10 rep.)", {0x0B, 4, 100, 10}}};
inline constexpr unsigned presetCount = sizeof(presets) / sizeof(presets[0]);
inline constexpr unsigned macroActionCount = 60;
ButtonAction presetAction(unsigned i);
void add(HWND w, int id, const wchar_t* s);
void select(HWND w, int id, unsigned i);
unsigned index(HWND w, int id, unsigned count);
std::wstring get(HWND w, int id);
std::wstring hex(unsigned v, unsigned width);
void showDpiColor(HWND w, unsigned row, unsigned rgb);
void chooseDpiColor(HWND w, State& s, unsigned row);
std::wstring actionText(const ButtonAction& a);
ButtonAction parseAction(HWND w);

struct WaitCursor {
    HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));

    ~WaitCursor() {
        SetCursor(old);
    }
};

std::wstring editorContext(Mode mode, const Block& d3);
bool checked(HWND w, int id);
void dpiRowEnabled(HWND w, unsigned i, bool loaded);
void dpiEnabled(HWND w, State& s, bool enabled);
inline constexpr unsigned dpiLimits[] = {3000, 6000, 10000, 42000};
std::wstring dpiSettingsPath();
void saveDpiLimit(const State& s);
void dpiRange(HWND w, State& s);
void dpiPopulate(HWND w, State& s);
unsigned dpiNumber(HWND w, int id);
DpiTable dpiDraft(HWND w, const State& s, unsigned& active);
INT_PTR CALLBACK dpiDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);
inline constexpr const wchar_t* buttonNames[] = {L"1 Izquierdo",  L"2 Derecho", L"3 Central",
                                                 L"4 Delantero",  L"5 Trasero", L"8 Rueda arriba",
                                                 L"9 Rueda abajo"};
std::wstring keyName(unsigned k);
void addKey(HWND w, int id, unsigned k);
unsigned chosenKey(HWND w, int id);
// Assignment workspace: the grid and the mouse targets share one selection.
using namespace gdi_engine;
inline constexpr const wchar_t* categoryNames[] = {L"Mouse",      L"Teclado", L"Multimedia",
                                                   L"Macros",     L"DPI",     L"Perfiles",
                                                   L"Repetición", L"TFT",     L"HEX avanzado"};
std::wstring presetLabel(unsigned j);
std::wstring actionLabel(const ButtonAction& a);
ButtonAction selectedAction(const State& s);
void matrixPopulate(HWND w, State& s);
void selectKey(HWND w, int id, unsigned k);
void buttonPresentation(HWND w, int id, bool selected);
void visible(HWND w, int id, bool on);
void buttonLayout(HWND w, const State& s);
void categoryPopulate(HWND w, State& s, unsigned category, const ButtonAction* current = nullptr);
void buttonPopulate(HWND w, State& s);
void buttonsEnabled(HWND w, State& s, bool enabled);
inline constexpr UINT CapturedKey = WM_APP + 74;
LRESULT CALLBACK captureProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR);
ButtonAction draftAction(HWND w, const State& s);
// AJ159 APEX visto desde arriba, dibujado a 3x y reducido para suavizar.
// Coordenadas de referencia: 404 x 761.
void drawMouse(const DRAWITEMSTRUCT& d, unsigned sel);
INT_PTR CALLBACK buttonDialogCore(HWND w, UINT msg, WPARAM wp, LPARAM lp);
// Lista de las siete asignaciones, con el cambio pendiente de la fila elegida.
void refreshRows(HWND w, State& s);
INT_PTR CALLBACK buttonDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);
// Native controls represent the same ten D3 fields as the protocol.
inline constexpr int generalIds[] = {IDC_GEN_DEBOUNCE, IDC_GEN_SCROLL,   IDC_GEN_RIPPLE,
                                     IDC_GEN_LOD,      IDC_GEN_STRAIGHT, IDC_GEN_SLEEP_BT,
                                     IDC_GEN_SLEEP_RF, IDC_GEN_DOUBLE,   IDC_GEN_BTNWHEEL};
void generalEnabled(HWND w, State& s, bool enabled);
void option(HWND w, int id, const std::wstring& label, unsigned value);
void selectOption(HWND w, int id, unsigned value);
unsigned optionValue(HWND w, int id);
void sliderLabel(HWND w, int id, int label);
void sliderValue(HWND w, int id, int label, unsigned value, unsigned max);
void checkValue(HWND w, int id, unsigned value);
unsigned checkedValue(HWND w, int id, unsigned old);
void generalPopulate(HWND w, State& s);
unsigned sleepNumber(HWND w, int id, unsigned old);
unsigned parameterNumber(HWND w, int id, unsigned old);
GeneralValues generalValues(HWND w, const State& s);
std::wstring parameterPath(HWND w, bool save);
void stageParameters(HWND w, State& s, const GeneralValues& v);
std::wstring backupPath(HWND w, bool save, bool single = false);

struct TargetState {
    unsigned from, to;
};

INT_PTR CALLBACK targetDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);
INT_PTR CALLBACK generalDialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);

// Acciones de GeneralDialog.cpp
INT_PTR onGeneralInit(HWND w, LPARAM lp);
INT_PTR onGeneralSlider(HWND w, State* s, WPARAM wp, LPARAM lp);
INT_PTR readOrApplyGeneral(HWND w, State* s, int id);
INT_PTR resetGeneralParameters(HWND w, State* s);
INT_PTR exportOrImportParameters(HWND w, State* s, int id);
INT_PTR exportOrImportProfile(HWND w, State* s, int id);
INT_PTR backupRestoreOrCopy(HWND w, State* s, int id);

// Acciones de DpiDialog.cpp
INT_PTR onDpiInit(HWND w, LPARAM lp);
INT_PTR readDpi(HWND w, State* s);
INT_PTR changeDpiLimit(HWND w, State* s, int id, bool commit);
INT_PTR toggleDpiLevel(HWND w, int id);
INT_PTR selectDpiLevel(HWND w, int id);
INT_PTR resetDpiLevels(HWND w, State* s);
INT_PTR applyDpiLevels(HWND w, State* s);

// Acciones de ButtonDialogCore.cpp
INT_PTR onButtonInit(HWND w, LPARAM lp);
INT_PTR onKeyCaptured(HWND w, WPARAM wp, LPARAM lp);
INT_PTR applyCountdown(HWND w, State* s);
INT_PTR runButtonCommand(HWND w, State* s, int id);

}
