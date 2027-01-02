#pragma once
#include "GDIDialog.hpp"
#include <string>
#include "core/Protocol.h"

namespace aj159apexcontrol {
// Todos los diálogos usan GDIEngine: botones con verbo claro y una frase por línea.
inline int uiMessage(HWND owner, const wchar_t* text, const wchar_t* title, UINT flags) noexcept {
    const bool ask = (flags & MB_TYPEMASK) == MB_YESNO;
    try {
        std::wstring body = text;
        for (auto p = body.find(L". "); p != std::wstring::npos; p = body.find(L". ", p + 2))
            body[p + 1] = L'\n';
        gdi_engine::DialogConfig c{};
        c.title = title;
        c.message = body.c_str();
        c.kind =
            ask ? gdi_engine::DialogKind::Confirmation
                : ((flags & MB_ICONMASK) == MB_ICONERROR ? gdi_engine::DialogKind::Error
                                                         : gdi_engine::DialogKind::Information);
        if (ask) {
            c.accept = L"Continuar";
            c.cancel = L"Cancelar";
            for (const wchar_t* verb :
                 {L"Restaurar", L"Importar", L"Borrar", L"Eliminar", L"Copiar"})
                if (std::wstring(title).rfind(verb, 0) == 0)
                    c.accept = verb;
        }
        const auto r = owner ? gdi_engine::show_dialog(GetAncestor(owner, GA_ROOT), c)
                             : gdi_engine::show_standalone_dialog(c);
        if (r != gdi_engine::DialogResult::Failed)
            return !ask ? IDOK : r == gdi_engine::DialogResult::Accepted ? IDYES : IDNO;
    } catch (...) {}
    // Sin ventana propietaria queda el cuadro de Windows; una confirmación fallida no continúa.
    return owner ? (ask ? IDNO : 0) : MessageBoxW(nullptr, text, title, flags);
}

// Confirmación común de restauraciones: conexión en uso, qué cambia y qué se conserva.
inline bool confirmRestore(HWND owner, const wchar_t* title, Mode mode, const wchar_t* restores,
                           const wchar_t* keeps) noexcept {
    try {
        const wchar_t* link = mode == Mode::Cable       ? L"Conectado por cable USB"
                              : mode == Mode::Bluetooth ? L"Conectado por Bluetooth"
                                                        : L"Conectado por 2,4 GHz (base)";
        const wchar_t* care = mode == Mode::Cable ? L"No desconectes el cable hasta que termine."
                              : mode == Mode::Bluetooth
                                  ? L"Mantén el mouse encendido y cerca del PC."
                                  : L"Mantén la base conectada y el mouse encendido.";
        const std::wstring body = std::wstring(L"Se restaura:\n") + restores +
                                  L"\n\nSe conserva:\n" + keeps + L"\n\n" + care;
        gdi_engine::DialogConfig c{};
        c.title = title;
        c.subtitle = link;
        c.message = body.c_str();
        c.kind = gdi_engine::DialogKind::Confirmation;
        c.accept = L"Restaurar";
        c.cancel = L"Cancelar";
        c.accept_action = gdi_engine::Action::Restore;
        return gdi_engine::show_dialog(GetAncestor(owner, GA_ROOT), c) ==
               gdi_engine::DialogResult::Accepted;
    } catch (...) {
        return false;
    }
}

inline bool confirmUi(HWND w, const wchar_t* title, const wchar_t* msg) noexcept {
    return uiMessage(w, msg, title, MB_YESNO | MB_DEFBUTTON2) == IDYES;
}
}
