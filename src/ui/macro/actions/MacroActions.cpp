#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

INT_PTR onMacroInit(HWND w, LPARAM lp) {
    auto* s = reinterpret_cast<MacroState*>(lp);
    SetWindowLongPtrW(w, DWLP_USER, lp);
    styleEditorPage(w);
    if (!createMacroGrid(w, *s)) {
        macroEnabled(w, *s, false);
        EnableWindow(GetDlgItem(w, IDC_MACRO_SLOT), FALSE);
        set(w, IDC_RESULT, L"No se pudo crear la matriz GDIEngine.");
        return TRUE;
    }
    items(w, IDC_MACRO_SLOT, MacroSlots);
    macroEnabled(w, *s, false);
    PostMessageW(w, WM_COMMAND, MAKEWPARAM(IDC_READ, BN_CLICKED), 0);
    return TRUE;
}

INT_PTR readMacroSlot(HWND w, MacroState* s) {
    macroEnabled(w, *s, false);
    set(w, IDC_RESULT, L"Leyendo macro...");
    const auto slot = selection(w, IDC_MACRO_SLOT, MacroSlots);
    OperationLock lock;
    Hid h(s->mode);
    Protocol p(h);
    const auto raw = p.readMacro(slot);
    if (p.readMacro(slot) != raw)
        throw std::runtime_error("Dos lecturas macro no coinciden.");
    const auto d = decodeMacro(raw);
    s->slot = slot;
    s->snapshot = raw;
    set(w, IDC_MACRO_REPEAT, std::to_wstring(d.repeats));
    macroRows(w, d);
    macroEnabled(w, *s, true);
    set(w, IDC_RESULT, L"");
    return TRUE;
}

INT_PTR applyMacroSlot(HWND w, MacroState* s) {
    auto grid = GetDlgItem(w, IDC_MACRO_LIST);
    if (FindWindowExW(grid, nullptr, L"EDIT", nullptr) && !gdi_engine::grid_end_edit(grid, true))
        throw std::runtime_error("Corrige la celda antes de guardar.");
    if (s->mode == Mode::Bluetooth &&
        !confirm(
            w,
            L"Escritura de macro por Bluetooth experimental. Solo se enviará tras comparar dos lecturas del slot y se verificará después. ¿Continuar?"))
        return TRUE;
    const auto draft = draftMacro(w);
    if (std::any_of(draft.events.begin(), draft.events.end(),
                    [](const auto& e) {
                        return e.code == 0xF9;
                    }) &&
        !confirm(
            w,
            L"Movimientos F9: formato de retardo extendido inferido del código oficial, pendiente de prueba física. ¿Enviar?"))
        return TRUE;
    const auto raw = encodeMacro(draft);
    macroWritePackets(s->slot, raw);
    macroEnabled(w, *s, false);
    OperationLock lock;
    Hid h(s->mode);
    Protocol p(h);
    MacroBytes after{};
    const auto changed = p.applyMacro(s->slot, s->snapshot, raw, &after);
    s->snapshot = after;
    macroEnabled(w, *s, true);
    set(w, IDC_RESULT, changed ? L"Macro guardada." : L"Sin cambios.");
    return TRUE;
}

INT_PTR eraseMacroSlot(HWND w, MacroState* s) {
    if (!confirm(
            w,
            L"Borrar el slot físico de macro. Las asignaciones que apuntan a este slot dejarán de ejecutar sus eventos. Experimental. ¿Continuar?"))
        return TRUE;
    macroEnabled(w, *s, false);
    OperationLock lock;
    Hid h(s->mode);
    Protocol p(h);
    MacroBytes after{};
    p.applyMacro(s->slot, s->snapshot, MacroBytes{}, &after, true);
    s->snapshot = after;
    set(w, IDC_MACRO_REPEAT, L"0");
    macroRows(w, MacroDraft{});
    macroEnabled(w, *s, true);
    set(w, IDC_RESULT, L"Slot vacío verificado.");
    return TRUE;
}

INT_PTR recordMacro(HWND w) {
    RecordState rec;
    rec.draft.repeats = number(text(w, IDC_MACRO_REPEAT), 65535);
    if (DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDD_MACRO_RECORD),
                        GetAncestor(w, GA_ROOTOWNER), recordDialog,
                        reinterpret_cast<LPARAM>(&rec)) == IDOK &&
        !rec.draft.events.empty()) {
        encodeMacro(rec.draft);
        macroRows(w, rec.draft);
        set(w, IDC_RESULT, L"Grabación local lista; revisa y guarda en mouse.");
    }
    return TRUE;
}

INT_PTR editMacroEvents(HWND w, int id) {
    auto grid = GetDlgItem(w, IDC_MACRO_LIST);
    if (FindWindowExW(grid, nullptr, L"EDIT", nullptr) && !gdi_engine::grid_end_edit(grid, true))
        throw std::runtime_error("Corrige la celda antes de continuar.");
    auto d = draftMacro(w);
    auto row = static_cast<LRESULT>(gdi_engine::grid_selection(GetDlgItem(w, IDC_MACRO_LIST)));
    if (id == IDC_MACRO_SAVE || id == IDC_MACRO_LOAD) {
        auto path = filePath(w, id == IDC_MACRO_SAVE, L"Macro APEX\0*.ajm\0\0", L"ajm");
        if (path.empty())
            return TRUE;
        if (id == IDC_MACRO_SAVE) {
            auto raw = encodeMacro(d);
            std::ofstream f(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(raw.data()), raw.size());
            if (!f)
                throw std::runtime_error("No se guardó la macro.");
            return TRUE;
        } else {
            MacroBytes raw{};
            std::ifstream f(std::filesystem::path(path), std::ios::binary);
            f.read(reinterpret_cast<char*>(raw.data()), raw.size());
            if (!f || f.peek() != std::char_traits<char>::eof())
                throw std::runtime_error("Archivo macro inválido.");
            d = decodeMacro(raw);
        }
    } else if (id == IDC_MACRO_UPDATE) {
        if (row >= 0) {
            const auto cell = gdi_engine::grid_cell_selection(grid);
            gdi_engine::grid_begin_edit(grid, static_cast<int>(row),
                                        cell.valid() ? (std::max)(1, cell.left) : 1);
        }
        return TRUE;
    } else if (id == IDC_MACRO_ADD) {
        d.events.push_back({4, true, 100});
        row = static_cast<LRESULT>(d.events.size() - 1);
    } else if (row >= 0 && static_cast<size_t>(row) < d.events.size()) {
        auto i = static_cast<size_t>(row);
        if (id == IDC_MACRO_REMOVE)
            d.events.erase(d.events.begin() + i);
        else if (id == IDC_MACRO_UP && i > 0) {
            std::swap(d.events[i], d.events[i - 1]);
            --row;
        } else if (id == IDC_MACRO_MOVE_DOWN && i + 1 < d.events.size()) {
            std::swap(d.events[i], d.events[i + 1]);
            ++row;
        }
    }
    encodeMacro(d);
    set(w, IDC_MACRO_REPEAT, std::to_wstring(d.repeats));
    macroRows(w, d);
    if (row >= 0 && !d.events.empty()) {
        const auto selected =
            static_cast<int>((std::min)(static_cast<size_t>(row), d.events.size() - 1));
        gdi_engine::grid_select(GetDlgItem(w, IDC_MACRO_LIST), selected);
        if (id == IDC_MACRO_ADD)
            gdi_engine::grid_begin_edit(grid, selected, 1);
    }
    return TRUE;
}

}
