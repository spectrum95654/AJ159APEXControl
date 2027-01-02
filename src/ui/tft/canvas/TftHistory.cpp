#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

void rememberFrame(TftState& s) {
    if (s.undo.size() >= 20)
        s.undo.erase(s.undo.begin());
    s.undo.push_back(s.frames[s.index]);
    s.redo.clear();
}

void resetHistory(TftState& s) {
    s.undo.clear();
    s.redo.clear();
    s.regionValid = false;
    s.tool = 0;
    s.eraserSelected = false;
}

}
