#pragma once

// Traducción de teclas virtuales de Windows a códigos HID.

namespace aj159apexcontrol {

// Teclas sin contar los modificadores; devuelve 0 si la tecla no tiene código.
unsigned vkHid(unsigned v);

}
