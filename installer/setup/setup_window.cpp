#include "setup_internal.hpp"


namespace setup_app {

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    LRESULT fr{};
    if (gdi_engine::window_frame_message(h, m, w, l, fr))
        return fr;
    if (m == gdi_engine::gdi_engine_theme_changed()) {
        dark = w != 0;
        header.set_dark(dark);
        header.invalidate_button(0);
        gdi_engine::apply_window_frame(h, dark);
        static bool applying = false;
        if (!applying) {
            applying = true;
            gdi_engine::set_window_palette(h, aj159apexcontrol::appTheme(dark));
            applying = false;
        }
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
        return 0;
    }
    try {
        switch (m) {
        case WM_CREATE: {
            setup_window = h;
            gdi_engine::set_window_theme(h, false);
            font = gdi_engine::create_font(GetDpiForSystem(), 12);
            owns_font = font != nullptr;
            win(font != nullptr, "Crear fuente");
            header_icon = static_cast<HICON>(
                LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(icon_id), IMAGE_ICON, 22, 22, 0));
            const gdi_engine::HeaderButton buttons[] = {
                {theme_id, L"Tema", gdi_engine::HeaderCommand::Action,
                 [](HDC dc, RECT r, COLORREF a, COLORREF b, void *) {
                     gdi_engine::draw_list_glyph(
                         dc, dark ? gdi_engine::ListGlyph::Sun : gdi_engine::ListGlyph::Moon, r, a, b);
                 }},
                {credits_id, L"Créditos", gdi_engine::HeaderCommand::Action,
                 [](HDC dc, RECT r, COLORREF a, COLORREF b, void *) {
                     gdi_engine::draw_list_glyph(dc, gdi_engine::ListGlyph::Info, r, a, b);
                 }},
                {0, L"Minimizar", gdi_engine::HeaderCommand::Minimize},
                {0, L"Cerrar", gdi_engine::HeaderCommand::Close}};
            gdi_engine::HeaderConfig c;
            c.title = L"AjazzControl";
            c.icon = header_icon;
            c.buttons = buttons;
            c.count = 4;
            win(header.create(h, c), "Crear cabecera");
            RECT client{};
            GetClientRect(h, &client);
            header.place(client.right, GetDpiForSystem());
            ctl(h, L"STATIC", L"Instalación y mantenimiento", 0, 16, 42, 686, 24,
                0); // Regular, like the rest of the ecosystem.
            ctl(h, L"STATIC", L"AjazzControl v" AJ_VERSION_WIDE L" · AJ159 APEX · x64", 0, 16, 69,
                686, 20, 0);
            ctl(h, L"STATIC", display_path.c_str(), SS_ENDELLIPSIS, 16, 93, 686, 20, 0);
            progress = gdi_engine::create_progress(h, 203, 0, 100, 0);
            gdi_engine::place(progress, rounded_checkbox::scale(h, 16), rounded_checkbox::scale(h, 119),
                              rounded_checkbox::scale(h, 686), rounded_checkbox::scale(h, 8));
            ctl(h, L"STATIC", L"Registro de operaciones · selecciona filas y pulsa Ctrl+C para copiar", 0, 16,
                134, 686, 19, 0);
            log_view = gdi_engine::create_log_view(h, 204, 0, read_log, nullptr);
            win(log_view != nullptr, "Crear registro");
            gdi_engine::place(log_view, rounded_checkbox::scale(h, 16), rounded_checkbox::scale(h, 155),
                              rounded_checkbox::scale(h, 686), rounded_checkbox::scale(h, 193));
            SendMessageW(log_view, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
            gdi_engine::log_view_follow_tail(log_view, true);
            if (!removing) {
                const wchar_t *labels[] = {L"Crear acceso directo en el escritorio",
                                           L"Abrir después de instalar"};
                for (int i = 0; i < 2; ++i) {
                    opts[i] = ctl(h, L"BUTTON", labels[i], BS_AUTOCHECKBOX | WS_TABSTOP, 16, 355 + i * 25,
                                  686, 24, 100 + i);
                    SendMessageW(opts[i], BM_SETCHECK, defaults[i] ? BST_CHECKED : BST_UNCHECKED, 0);
                }
            } else
                ctl(h, L"STATIC",
                    L"Se eliminarán la tarea de reloj y los archivos instalados. Las preferencias se conservan.", 0,
                    16, 365, 686, 24, 0);
            install_button = action(h, IDOK, L"Instalar / Actualizar", gdi_engine::Action::Accept,
                                    gdi_engine::ActionRole::Primary, 16, 160);
            remove_button = action(h, remove_id, L"Desinstalar", gdi_engine::Action::Delete,
                                   gdi_engine::ActionRole::Danger, 184, 132);
            close_button = action(h, IDCANCEL, L"Cerrar", gdi_engine::Action::Close,
                                  gdi_engine::ActionRole::Secondary, 606, 96);
            gdi_engine::set_window_palette(h, aj159apexcontrol::appTheme(dark));
            enabled(true);
            log(gdi_engine::LogSeverity::Info, L"Listo. Selecciona la operación que deseas realizar.");
            return 0;
        }
        case WM_SIZE:
            if (header.hwnd()) {
                RECT r{};
                GetClientRect(h, &r);
                header.place(r.right, GetDpiForSystem());
            }
            break;
        case WM_ERASEBKGND: {
            RECT r{};
            GetClientRect(h, &r);
            gdi_engine::fill(reinterpret_cast<HDC>(w), r, gdi_engine::theme_for_window(h).background);
            return 1;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            return gdi_engine::native_control_colors(m, reinterpret_cast<HDC>(w), reinterpret_cast<HWND>(l));
        case stage_message:
            SendMessageW(progress, PBM_SETPOS, w, 0);
            log(gdi_engine::LogSeverity::Info, reinterpret_cast<const wchar_t *>(l));
            return 0;
        case WM_QUERYENDSESSION:
            return operation.joinable() ? FALSE : TRUE;
        case WM_CLOSE:
            if (!operation.joinable())
                DestroyWindow(h);
            return 0;
        case WM_COMMAND: {
            if (HIWORD(w) != BN_CLICKED)
                break;
            const int id = LOWORD(w);
            if (id == IDCANCEL) {
                if (!operation.joinable())
                    DestroyWindow(h);
                return 0;
            }
            if (id == theme_id) {
                gdi_engine::set_window_theme(h, !dark); // El repintado llega por el aviso de tema.
                return 0;
            }
            if (id == credits_id) {
                show_credits(h);
                return 0;
            }
            if ((id != IDOK && id != remove_id) || operation.joinable() || (id == IDOK && removing))
                break;
            operation_remove = id == remove_id;
            const bool installed_copy = _wcsicmp(self().c_str(), (dest() / setupname).c_str()) == 0;
            // La copia instalada abre el desinstalador protegido, que ya exige pulsar Desinstalar.
            if (operation_remove && !removing && !installed_copy) {
                gdi_engine::DialogConfig ask;
                ask.title = product;
                ask.message = L"¿Eliminar la aplicación y su tarea de reloj?";
                ask.kind = gdi_engine::DialogKind::Confirmation;
                ask.accept_action = gdi_engine::Action::Yes;
                ask.cancel_action = gdi_engine::Action::No;
                if (gdi_engine::show_dialog(h, ask) != gdi_engine::DialogResult::Accepted)
                    return 0;
            }
            if (operation_remove && installed_copy) {
                // Liberar la exclusión antes de que el auxiliar intente adquirirla.
                CloseHandle(gate.h);
                gate.h = nullptr;
                auto run = ShellExecuteW(h, L"open", self().c_str(), L"--uninstall", nullptr, SW_SHOWNORMAL);
                if (reinterpret_cast<INT_PTR>(run) > 32)
                    DestroyWindow(h);
                else {
                    gate.h = CreateMutexW(nullptr, FALSE, gate_name);
                    log(gdi_engine::LogSeverity::Error, L"No se pudo abrir el desinstalador protegido.");
                }
                return 0;
            }
            std::array<bool, 2> choices{};
            if (!operation_remove)
                for (unsigned i = 0; i < choices.size(); ++i)
                    choices[i] = SendMessageW(opts[i], BM_GETCHECK, 0, 0) == BST_CHECKED;
            operation_error.clear();
            operation_ok = false;
            SendMessageW(progress, PBM_SETPOS, 0, 0);
            log(gdi_engine::LogSeverity::Info, operation_remove
                                                   ? L"Desinstalando AjazzControl…"
                                                   : L"Instalando / actualizando AjazzControl…");
            enabled(false);
            try {
                operation = std::thread([choices] {
                    try {
                        check(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), "COM");
                        struct C {
                            ~C() {
                                CoUninitialize();
                            }
                        } com;
                        if (operation_remove)
                            uninstall();
                        else
                            install(choices[0], choices[1]);
                        operation_ok = true;
                    } catch (const std::exception &e) {
                        operation_error = e.what();
                    } catch (...) {
                        operation_error = "Error desconocido";
                    }
                });
            } catch (const std::exception &e) {
                enabled(true);
                log(gdi_engine::LogSeverity::Error, error_text(e.what()).c_str());
            }
            return 0;
        }
        case WM_DESTROY:
            setup_window = nullptr;
            credits.close();
            PostQuitMessage(0);
            return 0;
        }
    } catch (const std::exception &e) {
        if (m == WM_CREATE)
            return -1;
        log(gdi_engine::LogSeverity::Error, error_text(e.what()).c_str());
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

}
