#include "DecodeInternal.hpp"

namespace aj159apexcontrol {
using namespace decode_detail;

std::wstring describeD3(const Block& b) {
    if (b[0] != 0xD3 || b[8] > 7)
        throw std::runtime_error("D3 no válido o perfil fuera de rango.");
    std::wstring rate;
    try {
        rate = std::to_wstring(decode(b)) + L" Hz";
    } catch (const std::exception&) {
        rate = L"Código desconocido";
    }
    std::wostringstream s;
    s << L"Perfil activo: " << unsigned(b[8]) + 1 << L" (índice bruto " << unsigned(b[8])
      << L")\r\nFrecuencia almacenada: " << rate << L"\r\nDebounce: " << unsigned(b[10])
      << L" ms\r\nScroll Emulation: " << unsigned(b[15]) << L" ms\r\nRipple Correction: "
      << on((b[12] & 4) != 0) << L"\r\nIntervalo de doble clic: " << unsigned(b[14])
      << L" (valor bruto)\r\nRetardo de vibración de los botones izq./der.: " << unsigned(b[16])
      << L" (valor bruto)\r\nSuspensión Bluetooth: " << standby(readLe16(b, 0x28))
      << L"\r\nSuspensión 2.4 GHz: " << standby(readLe16(b, 0x2C)) << L"\r\nLOD: ";
    switch (b[0x34]) {
        case 0:
            s << L"0.7 mm";
            break;
        case 1:
            s << L"1 mm";
            break;
        case 2:
            s << L"2 mm";
            break;
        default:
            s << L"Desconocido (" << unsigned(b[0x34]) << L")";
    }
    s << L"\r\nStraight Correction: " << (b[0x35] <= 1 ? on(b[0x35] != 0) : L"Desconocido")
      << L"\r\n";
    s << L"Campos del protocolo oficial (solo diagnóstico; efecto físico no confirmado):\r\n"
      << L"Ahorro energético [0C.4]: " << on((b[12] & 16) != 0) << L"\r\n"
      << L"Suspensión profunda BT/RF [2A/2E]: " << readLe16(b, 0x2A) << L" / " << readLe16(b, 0x2E)
      << L" s (no habilitada en descriptor APEX)\r\n"
      << L"Sensibilidad adicional X/Y [32/33]: " << unsigned(b[0x32]) << L" / " << unsigned(b[0x33])
      << L" (distinta de DPI X/Y)\r\n"
      << L"Colores de batería [36–3B]: #" << hex(b[54]) << hex(b[55]) << hex(b[56]) << L" / #"
      << hex(b[57]) << hex(b[58]) << hex(b[59]) << L"\r\n"
      << L"Charging Switch [3C]: " << unsigned(b[60]) << L" (bruto)\r\n";
    return s.str();
}

std::wstring describeDpi(const Block& b, unsigned profile) {
    if (profile > 7 || b[0] != 0xD4 || b[1] != profile || b[2] > 7)
        throw std::runtime_error("D4 no válido o perfil/índice no coincide.");
    std::wostringstream s;
    unsigned enabled = 0;
    s << L"Perfil: " << profile + 1 << L"; nivel seleccionado: " << unsigned(b[2]) + 1 << L"\r\n";
    for (unsigned i = 0; i < 8; ++i) {
        const auto a = readLe16(b, 8 + 2 * i), v = readLe16(b, 24 + 2 * i);
        if (a || v)
            ++enabled;
        s << L"Nivel " << i + 1 << L": ";
        if (!a && !v)
            s << L"Deshabilitado";
        else if (a == v)
            s << a << L" DPI";
        else
            s << L"DPI independientes (X=" << a << L", Y=" << v << L")";
        s << L" | #" << hex(b[40 + 3 * i]) << hex(b[41 + 3 * i]) << hex(b[42 + 3 * i]);
        if (i == b[2])
            s << L" [Activo]";
        s << L"\r\n";
    }
    s << L"Niveles no nulos: " << enabled << L"; campo 0x03 (bruto): " << unsigned(b[3]) << L"\r\n";
    return s.str();
}

std::wstring describeButtons(const Block& b) {
    if (looksLikeStatus(b))
        throw std::runtime_error("D0 contiene cabecera F7.");
    const wchar_t* labels[] = {
        L"Clic izquierdo",  L"Clic derecho",
        L"Clic central",    L"Lateral delantero (confirmado)",
        L"Lateral trasero", L"Registro DPI (ubicación física no confirmada)"};
    std::wostringstream s;
    for (unsigned i = 0; i < 16; ++i) {
        const auto j = i * 4;
        s << L"0x" << hex(j) << L" ";
        if (i < 6)
            s << labels[i];
        else if (i == 14)
            s << L"Rueda arriba";
        else if (i == 15)
            s << L"Rueda abajo";
        else
            s << L"Registro sin identificar";
        s << L": " << hex(b[j]) << L" " << hex(b[j + 1]) << L" " << hex(b[j + 2]) << L" "
          << hex(b[j + 3]) << L" -> ";
        if (i >= 6 && i < 14 && !(b[j] || b[j + 1] || b[j + 2] || b[j + 3]))
            s << L"Vacío / reservado";
        else
            s << action(b[j], b[j + 1], b[j + 2], b[j + 3]);
        s << L"\r\n";
    }
    return s.str();
}

std::wstring describeProfile(const Block& b) {
    if (b[0] != 0x85 || b[1] > 7)
        throw std::runtime_error("85 no válido o perfil fuera de rango.");
    return L"Perfil activo: " + std::to_wstring(unsigned(b[1]) + 1) + L" de 8 (índice bruto " +
           std::to_wstring(b[1]) + L")\r\n";
}

}
