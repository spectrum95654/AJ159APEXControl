#include "KeyMap.hpp"
#include <windows.h>

namespace aj159apexcontrol {

unsigned vkHid(unsigned v) {
    if (v >= 'A' && v <= 'Z')
        return v - 'A' + 4;
    if (v >= '1' && v <= '9')
        return v - '1' + 30;
    if (v == '0')
        return 39;
    if (v >= VK_F1 && v <= VK_F12)
        return v - VK_F1 + 0x3A;
    if (v >= VK_F13 && v <= VK_F24)
        return v - VK_F13 + 0x68;
    constexpr unsigned more[][2] = {
        {VK_OEM_MINUS, 0x2D}, {VK_OEM_PLUS, 0x2E},   {VK_OEM_4, 0x2F},    {VK_OEM_6, 0x30},
        {VK_OEM_5, 0x31},     {VK_OEM_1, 0x33},      {VK_OEM_7, 0x34},    {VK_OEM_3, 0x35},
        {VK_OEM_COMMA, 0x36}, {VK_OEM_PERIOD, 0x37}, {VK_OEM_2, 0x38},    {VK_CAPITAL, 0x39},
        {VK_SCROLL, 0x47},    {VK_PAUSE, 0x48},      {VK_INSERT, 0x49},   {VK_PRIOR, 0x4B},
        {VK_NEXT, 0x4E},      {VK_DIVIDE, 0x54},     {VK_MULTIPLY, 0x55}, {VK_SUBTRACT, 0x56},
        {VK_ADD, 0x57},       {VK_NUMPAD0, 0x62},    {VK_DECIMAL, 0x63},  {VK_APPS, 0x65},
        {VK_OEM_102, 0x64}};
    for (const auto& m : more)
        if (m[0] == v)
            return m[1];
    if (v >= VK_NUMPAD1 && v <= VK_NUMPAD9)
        return v - VK_NUMPAD1 + 0x59;
    switch (v) {
        case VK_RETURN:
            return 0x28;
        case VK_ESCAPE:
            return 0x29;
        case VK_BACK:
            return 0x2A;
        case VK_TAB:
            return 0x2B;
        case VK_SPACE:
            return 0x2C;
        case VK_LEFT:
            return 0x50;
        case VK_RIGHT:
            return 0x4F;
        case VK_UP:
            return 0x52;
        case VK_DOWN:
            return 0x51;
        case VK_DELETE:
            return 0x4C;
        case VK_HOME:
            return 0x4A;
        case VK_END:
            return 0x4D;
    }
    return 0;
}

}
