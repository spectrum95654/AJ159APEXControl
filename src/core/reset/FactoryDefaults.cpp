#include "ResetInternal.hpp"

namespace aj159apexcontrol {
using namespace reset_detail;

ButtonAction defaultButtonAction(unsigned slot) {
    if (!writableButtonSlot(slot))
        throw std::runtime_error("Botón reservado.");
    ButtonAction a{};
    std::copy_n(factoryD0.begin() + 4 * slot, 4, a.begin());
    return a;
}

Block buildDpiReset(const Block& current) {
    // Official _l descriptor and Reset all DPIs handler: retain current colors.
    auto levels = readDpiTable(current);
    const auto defaults = readDpiTable(factoryDpi);
    for (unsigned i = 0; i < 8; ++i) {
        levels[i].x = defaults[i].x;
        levels[i].y = defaults[i].y;
    }
    return buildDpiTableWrite(current, current[1], levels, factoryDpi[2]);
}

GeneralValues defaultParameters(const Block& current) {
    GeneralValues values{};
    for (unsigned i = 0; i < GeneralFields.size(); ++i)
        values[i] = settingValue(GeneralFields[i] == Setting::Profile ? current : factoryD3,
                                 GeneralFields[i]);
    return values;
}

}
