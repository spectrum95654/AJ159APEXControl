#include "DecodeInternal.hpp"

namespace aj159apexcontrol::decode_detail {

std::wstring hex(unsigned v, unsigned width) {
    std::wostringstream s;
    s << std::uppercase << std::hex << std::setfill(L'0') << std::setw(width) << v;
    return s.str();
}

std::wstring on(bool v) {
    return v ? L"Activado" : L"Desactivado";
}

std::wstring standby(unsigned v) {
    return v ? std::to_wstring(v) + L" s" : L"Desactivado";
}

std::wstring key(unsigned v) {
    if (v >= 4 && v <= 29)
        return std::wstring(1, static_cast<wchar_t>(L'A' + v - 4));
    if (v >= 30 && v <= 38)
        return std::to_wstring(v - 29);
    if (v == 39)
        return L"0";
    if (v >= 58 && v <= 69)
        return L"F" + std::to_wstring(v - 57);
    switch (v) {
        case 0x28:
            return L"Enter";
        case 0x29:
            return L"Esc";
        case 0x2A:
            return L"Backspace";
        case 0x2B:
            return L"Tab";
        case 0x2C:
            return L"Espacio";
        case 0xE0:
            return L"Ctrl izq.";
        case 0xE1:
            return L"Shift izq.";
        case 0xE2:
            return L"Alt izq.";
        case 0xE3:
            return L"Win izq.";
        case 0xE4:
            return L"Ctrl der.";
        case 0xE5:
            return L"Shift der.";
        case 0xE6:
            return L"Alt der.";
        case 0xE7:
            return L"Win der.";
        default:
            return L"HID 0x" + hex(v);
    }
}

std::wstring action(unsigned a, unsigned b, unsigned c, unsigned d) {
    if (a == 0) {
        if (!(b || c || d))
            return L"Sin asignación / deshabilitado (si es un control activo)";
        std::wstring s;
        for (auto k : {b, c, d})
            if (k) {
                if (!s.empty())
                    s += L" + ";
                s += key(k);
            }
        return s;
    }
    if (a == 1 && b == 0 && d == 0) {
        switch (c) {
            case 0xF0:
                return L"Clic izquierdo";
            case 0xF1:
                return L"Clic derecho";
            case 0xF2:
                return L"Clic central";
            case 0xF3:
                return L"Atrás";
            case 0xF4:
                return L"Adelante";
        }
    }
    if (a == 1 && b == 0 && c == 0xF5 && (d == 1 || d == 255))
        return d == 1 ? L"Rueda arriba" : L"Rueda abajo";
    if (a == 3 && b == 0 && d == 0) {
        switch (c) {
            case 0xE2:
                return L"Silenciar";
            case 0xE9:
                return L"Subir volumen";
            case 0xEA:
                return L"Bajar volumen";
            default:
                return L"Multimedia: código 0x" + hex(c) + L" (sin validar)";
        }
    }
    if (a == 0x0B)
        return L"Rapid-fire: " + key(b) + L", intervalo " + std::to_wstring(c) +
               L" ms, repeticiones " + std::to_wstring(d);
    if (a == 0x14 && b == 0 && d == 0) {
        switch (c) {
            case 0:
                return L"DPI Cycle";
            case 1:
                return L"DPI +";
            case 2:
                return L"DPI -";
        }
    }
    return L"Función desconocida; conservar bytes";
}

}
