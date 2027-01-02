#include "setup_internal.hpp"

namespace setup_app {

std::wstring error_text(const char* s) {
    for (UINT page : {CP_UTF8, CP_ACP}) {
        const DWORD flags = page == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0;
        const int n = MultiByteToWideChar(page, flags, s, -1, nullptr, 0);
        if (n > 0) {
            std::wstring w(static_cast<size_t>(n), L'\0');
            if (MultiByteToWideChar(page, flags, s, -1, w.data(), n)) {
                w.resize(static_cast<size_t>(n - 1));
                return w;
            }
        }
    }
    return L"Error sin descripción";
}

void error(HWND h, const char* s) {
    auto message = L"No se completó la operación.\n" + error_text(s) +
                   L"\nPuede volver a ejecutar el instalador. Las preferencias se conservan.";
    gdi_engine::DialogConfig dialog;
    dialog.title = product;
    dialog.message = message.c_str();
    dialog.kind = gdi_engine::DialogKind::Error;
    dialog.accept = L"Aceptar";
    auto dialog_result =
        h && IsWindow(h) ? gdi_engine::show_dialog(h, dialog) : gdi_engine::DialogResult::Failed;
    if (dialog_result == gdi_engine::DialogResult::Failed)
        dialog_result = gdi_engine::show_standalone_dialog(dialog);
    if (dialog_result == gdi_engine::DialogResult::Failed) {
        OutputDebugStringW(message.c_str());
        OutputDebugStringW(L"\n");
    }
}

HWND ctl(HWND h, const wchar_t* c, const wchar_t* t, DWORD style, int x, int y, int w, int z,
         int id) {
    auto v = CreateWindowW(
        c, t, WS_CHILD | WS_VISIBLE | style, rounded_checkbox::scale(h, x),
        rounded_checkbox::scale(h, y), rounded_checkbox::scale(h, w), rounded_checkbox::scale(h, z),
        h, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    win(v != nullptr, "Crear control");
    SendMessageW(v, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    if (lstrcmpiW(c, L"BUTTON") == 0 && (style & BS_TYPEMASK) == BS_AUTOCHECKBOX)
        rounded_checkbox::attach(v);
    return v;
}

bool read_log(void*, int row, gdi_engine::LogRecord& rec) noexcept {
    if (row < 0 || static_cast<size_t>(row) >= records.size())
        return false;
    rec = records[row];
    return true;
}

void log(gdi_engine::LogSeverity severity, const wchar_t* text) {
    gdi_engine::LogRecord r;
    r.severity = severity;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    swprintf_s(r.time, L"%02u:%02u:%02u", now.wHour, now.wMinute, now.wSecond);
    wcsncpy_s(r.message, text, _TRUNCATE);
    records.push_back(r);
    if (log_view)
        gdi_engine::log_view_refresh(log_view, static_cast<int>(records.size()));
}

HWND action(HWND h, int id, const wchar_t* label, gdi_engine::Action glyph,
            gdi_engine::ActionRole role, int x, int w) {
    gdi_engine::ActionPresentation p;
    p.glyph = glyph;
    p.role = role;
    auto button = gdi_engine::create_action_button(h, id, label, p);
    win(button != nullptr, "Crear botón");
    gdi_engine::place(button, rounded_checkbox::scale(h, x), rounded_checkbox::scale(h, 419),
                      rounded_checkbox::scale(h, w), rounded_checkbox::scale(h, 32));
    SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    return button;
}

void enabled(bool value) {
    EnableWindow(install_button, value && !removing);
    EnableWindow(remove_button, value && (removing || !owner().empty()));
    EnableWindow(close_button, value);
    for (auto c : opts)
        if (c)
            EnableWindow(c, value && !removing);
    header.set_enabled(2, value);
    header.set_enabled(3, value);
}

void show_credits(HWND h) {
    if (credits.visible()) {
        credits.close();
        return;
    }
    gdi_engine::FloatingNoticeConfig c;
    c.title = L"AjazzControl v" AJ_VERSION_WIDE;
    c.message = L"Abel Elias Ledo Amachi · Autor y desarrollador\nC++ / Win32 · x64 · GDIEngine";
    c.duration_ms = 0;
    c.position = gdi_engine::NoticePosition::Anchored;
    c.anchor = header.button(1);
    c.auto_width = true;
    c.auto_height = true;
    credits.show(h, c);
}

}
