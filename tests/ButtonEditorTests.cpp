#include "ui/ButtonEditorModel.h"
#include <iostream>
#include <stdexcept>
using namespace aj159apexcontrol;

void require(bool x, const char* text) {
    if (!x)
        throw std::runtime_error(text);
}

template <class F> void rejects(F f) {
    bool rejected = false;
    try {
        f();
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "expected rejection");
}

int main() {
    try {
        for (unsigned i = 0; i < ApexButtonSlots.size(); ++i) {
            const auto a = defaultButtonAction(ApexButtonSlots[i]);
            require(buttonActionCategory(a) == 0, "mouse category");
            require(buttonActionAvailable(Mode::Receiver, i, a), "default action");
        }
        require(buttonActionCategory({0, 4, 0, 0}) == 1, "keyboard");
        require(buttonActionCategory({0, 0, 0xE3, 0x2D}) == 2, "zoom");
        require(buttonActionCategory({3, 0, 0xE9, 0}) == 2, "media");
        require(buttonActionCategory({6, 0x80, 0, 0}) == 2, "mic");
        require(buttonActionCategory({9, 0, 0, 0}) == 3, "macro");
        require(buttonActionCategory({0x14, 0, 1, 0}) == 4, "dpi");
        require(buttonActionCategory({8, 0, 1, 0}) == 5, "profile");
        require(buttonActionCategory({0x0B, 4, 100, 10}) == 6, "rapid");
        require(buttonActionCategory({0x0A, 24, 0, 0}) == 7, "countdown");
        require(buttonActionCategory({0xFE, 0, 0, 0}) == 8, "raw");
        require(!buttonActionAvailable(Mode::Receiver, 5, {9, 2, 0, 0}), "wheel hold blocked");
        require(buttonActionAvailable(Mode::Cable, 6, {9, 1, 0, 0}), "wheel toggle");
        require(buttonActionAvailable(Mode::Bluetooth, 0, {9, 0, 0, 0}), "BLE macro assignment");
        require(!buttonActionAvailable(Mode::Bluetooth, 0, {0x0A, 24, 0, 0}),
                "BLE countdown blocked");
        require(!buttonActionAvailable(Mode::Receiver, 7, {1, 0, 0xF0, 0}), "invalid row");
        require(keyboardDraft(4 | 8, {8, 0, 0}) == ButtonAction{0, 0xE1, 0xE3, 8}, "shift win E");
        require(keyboardDraft(1, {0xE0, 6, 0}) == ButtonAction{0, 0xE0, 6, 0},
                "duplicate modifier");
        require(keyboardDraft(0, {4, 5, 6}) == ButtonAction{0, 4, 5, 6}, "three keys");
        rejects([] {
            keyboardDraft(1 | 2 | 4, {4, 0, 0});
        });
        rejects([] {
            keyboardDraft(0, {0, 0, 0});
        });
        rejects([] {
            keyboardDraft(0, {256, 0, 0});
        });
        rejects([] {
            keyboardDraft(0, {0xFF, 0, 0});
        });
        std::cout << "Button editor model: all tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
