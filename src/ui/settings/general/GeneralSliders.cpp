#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

void sliderLabel(HWND w, int id, int label) {
    set(w, label, std::to_wstring(SendDlgItemMessageW(w, id, TBM_GETPOS, 0, 0)) + L" ms");
}

void sliderValue(HWND w, int id, int label, unsigned value, unsigned max) {
    SendDlgItemMessageW(w, id, TBM_SETRANGEMIN, FALSE, value == 0 ? 0 : 1);
    SendDlgItemMessageW(w, id, TBM_SETRANGEMAX, TRUE, (std::max)(max, value));
    SendDlgItemMessageW(w, id, TBM_SETPOS, TRUE, value);
    sliderLabel(w, id, label);
}

void checkValue(HWND w, int id, unsigned value) {
    // Keep the GDIEngine toggle button style; preserve unknown values if unchanged.
    CheckDlgButton(w, id, value > 1 ? BST_INDETERMINATE : value ? BST_CHECKED : BST_UNCHECKED);
}

unsigned checkedValue(HWND w, int id, unsigned old) {
    const auto state = IsDlgButtonChecked(w, id);
    return state == BST_INDETERMINATE ? old : state == BST_CHECKED ? 1u : old > 1 ? old : 0u;
}

}
