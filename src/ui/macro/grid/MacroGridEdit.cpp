#include "../MacroInternal.hpp"

namespace aj159apexcontrol::macro {

bool macroGridEdit(void* context, int row, int col, const wchar_t* value) noexcept {
    try {
        auto& s = *static_cast<MacroState*>(context);
        if (!s.loaded || row < 0 || static_cast<size_t>(row) >= s.rows.size() || !value)
            return false;
        if (col < 1 || col > 3)
            return false;
        --col;
        auto draft = MacroDraft{0, s.rows};
        auto& ev = draft.events[row];
        std::wstring v(value);
        if (col == 0) {
            if (v.size() != 2 ||
                v.find_first_not_of(L"0123456789abcdefABCDEF") != std::wstring::npos)
                return false;
            ev.code = static_cast<unsigned>(std::stoul(v, nullptr, 16));
            if (ev.code == 0xF9)
                ev.down = false;
            else
                ev.dx = ev.dy = 0;
        } else if (col == 1) {
            if (ev.code == 0xF9) {
                int x = 0, y = 0;
                wchar_t extra = 0;
                if (swscanf_s(v.c_str(), L"X %d / Y %d %lc", &x, &y, &extra, 1) != 2 || x < -128 ||
                    x > 127 || y < -128 || y > 127)
                    return false;
                ev.dx = x;
                ev.dy = y;
            } else if (v == L"Pulsar" || v == L"Liberar")
                ev.down = v == L"Pulsar";
            else
                return false;
        } else if (col == 2)
            ev.delay = number(v, 65535);
        else
            return false;
        encodeMacro(draft);
        s.rows[row] = ev;
        return true;
    } catch (...) {
        return false;
    }
}

gdi_engine::GridEditSpec macroGridSpec(void* context, int row, int col) noexcept {
    using namespace gdi_engine;
    GridEditSpec spec{};
    auto& s = *static_cast<MacroState*>(context);
    if (row < 0 || static_cast<size_t>(row) >= s.rows.size() || !s.loaded) {
        spec.kind = GridEditKind::ReadOnly;
        return spec;
    }
    if (col == 0) {
        spec.kind = GridEditKind::ReadOnly;
        return spec;
    }
    --col;
    if (col == 1 && s.rows[row].code != 0xF9) {
        static const wchar_t* labels[] = {L"Pulsar", L"Liberar"};
        spec.kind = GridEditKind::Choice;
        spec.choices = labels;
        spec.choice_count = 2;
        spec.selected = s.rows[row].down ? 0 : 1;
    }
    if (col == 2) {
        spec.kind = GridEditKind::Fixed;
        spec.minimum = 0;
        spec.maximum = 65535;
    }
    return spec;
}

}
