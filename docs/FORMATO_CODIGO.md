# Formato del código fuente

Desde AjazzControl v0.2.12, el formato de referencia para C/C++ queda definido por
`.clang-format` y `.editorconfig`.

- Indentación de cuatro espacios; no se permiten tabulaciones.
- Continuaciones con cuatro espacios adicionales.
- Límite de línea de 110 columnas como guía de formato.
- Llaves adjuntas al encabezado de control o declaración.
- Se conserva el orden manual de los `#include`.
- UTF-8, finales de línea LF y salto de línea al final del archivo.

Esta revisión establece la configuración común para ediciones posteriores. No reformatea
automáticamente los archivos existentes ni cambia el comportamiento del programa.
