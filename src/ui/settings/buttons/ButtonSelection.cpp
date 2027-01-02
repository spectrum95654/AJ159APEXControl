#include "../SettingsInternal.hpp"

namespace aj159apexcontrol::settings {

ButtonAction selectedAction(const State& s) {
    ButtonAction a{};
    std::copy_n(s.block.begin() + 4 * ApexButtonSlots[s.selected], 4, a.begin());
    return a;
}

void matrixPopulate(HWND w, State& s) {
    set(w, IDC_BUTTON_MATRIX, actionLabel(selectedAction(s)));
}

void selectKey(HWND w, int id, unsigned k) {
    const auto n = SendDlgItemMessageW(w, id, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < n; ++i)
        if (SendDlgItemMessageW(w, id, CB_GETITEMDATA, i, 0) == k) {
            select(w, id, static_cast<unsigned>(i));
            return;
        }
    select(w, id, 0);
}

void categoryPopulate(HWND w, State& s, unsigned category, const ButtonAction* current) {
    s.category = category;
    for (unsigned i = 0; i < 9; ++i)
        buttonPresentation(w, IDC_BUTTON_CATEGORY_BASE + i, i == category);
    const bool keyboard = category == 1, rapid = category == 6, advanced = category == 8,
               choices = !keyboard && !rapid && !advanced;
    for (int id : {IDC_ACTION, IDC_LABEL_ACTION})
        visible(w, id, choices);
    for (int id : {IDC_VALUE, IDC_LABEL_VALUE})
        visible(w, id, advanced);
    for (int id : {IDC_KEY_COMBO1, IDC_BUTTON_KEY_LABEL})
        visible(w, id, keyboard || rapid);
    for (int id : {IDC_KEY_COMBO2, IDC_KEY_COMBO3, IDC_KEY_CAPTURE, IDC_BUTTON_CAPTURE_LABEL})
        visible(w, id, keyboard);
    for (unsigned i = 0; i < 4; ++i) {
        visible(w, IDC_BUTTON_MOD_BASE + i, keyboard);
        CheckDlgButton(w, IDC_BUTTON_MOD_BASE + i, BST_UNCHECKED);
    }
    for (int id :
         {IDC_RAPID_INTERVAL, IDC_RAPID_COUNT, IDC_BUTTON_INTERVAL_LABEL, IDC_BUTTON_COUNT_LABEL})
        visible(w, id, rapid);
    if (keyboard || rapid) {
        for (int id : {IDC_KEY_COMBO1, IDC_KEY_COMBO2, IDC_KEY_COMBO3})
            selectKey(w, id, 0);
        set(w, IDC_KEY_CAPTURE, L"Pulsa una combinación aquí");
    }
    if (current && keyboard) {
        unsigned next = 0;
        for (unsigned i = 1; i < 4; ++i) {
            const unsigned k = (*current)[i];
            if (k >= 0xE0 && k <= 0xE3) {
                constexpr unsigned bit[] = {0, 2, 1, 3};
                CheckDlgButton(w, IDC_BUTTON_MOD_BASE + bit[k - 0xE0], BST_CHECKED);
            } else if (k)
                selectKey(w, IDC_KEY_COMBO1 + next++, k);
        }
    }
    if (rapid) {
        selectKey(w, IDC_KEY_COMBO1, current ? (*current)[1] : 4);
        set(w, IDC_RAPID_INTERVAL, std::to_wstring(current ? (*current)[2] : 100));
        set(w, IDC_RAPID_COUNT, std::to_wstring(current ? (*current)[3] : 10));
    }
    for (int id :
         {IDC_COUNTDOWN_LABEL, IDC_COUNTDOWN_SECONDS, IDC_COUNTDOWN_VALUE, IDC_COUNTDOWN_APPLY}) {
        visible(w, id, category == 7);
        EnableWindow(GetDlgItem(w, id), s.loaded && s.mode != Mode::Bluetooth);
    }
    if (category == 7) {
        gdi_engine::set_slider(GetDlgItem(w, IDC_COUNTDOWN_SECONDS), s.countdown);
        set(w, IDC_COUNTDOWN_VALUE, std::to_wstring(s.countdown) + L" s");
    }
    if (advanced)
        set(w, IDC_VALUE, actionText(current ? *current : selectedAction(s)));
    if (choices) {
        std::vector<std::wstring> names;
        std::vector<unsigned> indices;
        int chosen = -1;
        for (unsigned i = 1; i < presetCount + macroActionCount; ++i) {
            const auto a = presetAction(i);
            if (buttonActionCategory(a) != category)
                continue;
            if (!buttonActionAvailable(s.mode, s.selected, a))
                continue;
            if (current && a == *current)
                chosen = static_cast<int>(names.size());
            names.push_back(presetLabel(i));
            indices.push_back(i);
        }
        if (category == 7 && chosen < 0 && !names.empty())
            chosen = 0;
        std::vector<const wchar_t*> ptrs;
        for (auto& name : names)
            ptrs.push_back(name.c_str());
        if (gdi_engine::replace_dropdown_items(GetDlgItem(w, IDC_ACTION), ptrs.data(),
                                               static_cast<int>(ptrs.size()), chosen))
            for (unsigned j = 0; j < indices.size(); ++j)
                SendDlgItemMessageW(w, IDC_ACTION, CB_SETITEMDATA, j, indices[j]);
        EnableWindow(GetDlgItem(w, IDC_APPLY),
                     s.loaded && SendDlgItemMessageW(w, IDC_ACTION, CB_GETCOUNT, 0, 0) > 0);
    } else
        EnableWindow(GetDlgItem(w, IDC_APPLY), s.loaded);
    buttonLayout(w, s);
}

void buttonPopulate(HWND w, State& s) {
    if (!s.loaded)
        return;
    const auto a = selectedAction(s);
    set(w, IDC_BUTTON_SELECTED, L"Función actual · " + std::wstring(buttonNames[s.selected]));
    matrixPopulate(w, s);
    InvalidateRect(GetDlgItem(w, IDC_BUTTON_MOUSE), nullptr, FALSE);
    for (unsigned i = 0; i < 7; ++i)
        buttonPresentation(w, IDC_BUTTON_DOT_BASE + i, i == s.selected);
    categoryPopulate(w, s, buttonActionCategory(a), &a);
}

ButtonAction draftAction(HWND w, const State& s) {
    if (s.category == 8)
        return parseAction(w);
    if (s.category == 1) {
        unsigned mods = 0;
        for (unsigned i = 0; i < 4; ++i)
            if (checked(w, IDC_BUTTON_MOD_BASE + i))
                mods |= 1u << i;
        return keyboardDraft(mods, {chosenKey(w, IDC_KEY_COMBO1), chosenKey(w, IDC_KEY_COMBO2),
                                    chosenKey(w, IDC_KEY_COMBO3)});
    }
    if (s.category == 6) {
        auto num = [&](int field) {
            const auto v = get(w, field);
            if (v.empty() || v.size() > 3 ||
                v.find_first_not_of(L"0123456789") != std::wstring::npos)
                throw std::runtime_error("Intervalo y repeticiones: 1–255.");
            const auto x = std::stoul(v);
            if (!x || x > 255)
                throw std::runtime_error("Intervalo y repeticiones: 1–255.");
            return static_cast<std::uint8_t>(x);
        };
        ButtonAction a{0x0B, static_cast<std::uint8_t>(chosenKey(w, IDC_KEY_COMBO1)),
                       num(IDC_RAPID_INTERVAL), num(IDC_RAPID_COUNT)};
        if (!validButtonAction(a))
            throw std::runtime_error("Tecla de repetición no válida.");
        return a;
    }
    const auto row = SendDlgItemMessageW(w, IDC_ACTION, CB_GETCURSEL, 0, 0);
    if (row < 0)
        throw std::runtime_error("Selecciona una acción.");
    const auto j = SendDlgItemMessageW(w, IDC_ACTION, CB_GETITEMDATA, row, 0);
    if (j < 1 || j >= presetCount + macroActionCount)
        throw std::runtime_error("Acción inválida.");
    return presetAction(static_cast<unsigned>(j));
}

}
