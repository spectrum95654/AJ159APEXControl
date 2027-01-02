#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

unsigned dpiNumber(HWND w, int id) {
    const auto text = get(w, id);
    if (text.empty() || text.size() > 5 ||
        text.find_first_not_of(L"0123456789") != std::wstring::npos)
        throw std::runtime_error("Introduce valores DPI numéricos.");
    return static_cast<unsigned>(std::stoul(text));
}

DpiTable dpiDraft(HWND w, const State& s, unsigned& active) {
    auto values = s.dpi;
    active = 8;
    for (unsigned i = 0; i < 8; ++i) {
        if (checked(w, IDC_DPI_ENABLED_BASE + i)) {
            const unsigned n = gdi_engine::slider_value(GetDlgItem(w, IDC_DPI_X_BASE + i));
            if (n != s.dpiSliderBaseline[i] || !values[i].x || !values[i].y)
                values[i].x = values[i].y = n * 50;
            if (!values[i].x || !values[i].y)
                throw std::runtime_error("Nivel " + std::to_string(i + 1) +
                                         ": introduce DPI X e Y mayores que cero.");
        } else
            values[i].x = values[i].y = 0;
        if (checked(w, IDC_DPI_ACTIVE_BASE + i)) {
            if (active != 8)
                throw std::runtime_error("Selecciona un único nivel activo.");
            active = i;
        }
    }
    if (active == 8 || !values[active].x || !values[active].y)
        throw std::runtime_error("Selecciona un nivel habilitado como activo.");
    return values;
}

}
