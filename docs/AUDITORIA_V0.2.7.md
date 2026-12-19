# AjazzControl v0.2.7 — auditoría de integración

Base: `AJ159APEXControl_v0.2.6_source.zip`. Referencia local: `GDIEngine_v0.9.7_source.zip`. GitHub Actions conserva checkout de `main` y registra su commit; no se cambió el motor ni se fijó otra rama. La fuente de PredatorNative no estaba accesible en esta sesión: se conserva la separación previamente aprobada de 4 px, sin afirmar comparación directa de su código.

## Cambios aprobados (1–37)

| Puntos | Integración en fuente |
|---|---|
| 1–2 | `Settings.cpp`: contorno con color de texto secundario; marcadores laterales fuera de la silueta. |
| 3–5 | `AjazzControl.rc`, `Settings.cpp`: textos centrados, filas consecutivas de 24 px + 6 px; bloque de acciones centrado en el panel derecho. |
| 6–8 | Nueve categorías distribuidas sobre 620 px con huecos de 6 px (redondeo de 1 px); selector Acción alineado al mismo borde; se aumenta el área de ratón según altura disponible al crear/cambiar categoría. |
| 9 | `AjazzControl.cpp`: encabezado 28 px; navegación a 4 px, iconos de 20 px, altura de navegación 46 px para que quepan texto e icono; contenido a 6 px. |
| 10 | Crosshair del catálogo GDIEngine, renderizado directo y tematizado en el encabezado y créditos. Recurso ICO con entradas independientes de 16, 20, 24, 32, 48, 64, 128 y 256 px, contorno blanco de apoyo para contraste en el shell. |
| 11 | Renombrado de CMake, nombres de archivos, RC, instalador, tareas, títulos, documentación vigente, biblioteca de macros/diseños, ruta de preferencias y workflow. Namespace C++ y mutex de exclusión HID histórico conservados intencionalmente. |
| 12–13 | Restauración arriba a la izquierda y frecuencia dentro de la fila Sensor y respuesta; solo visible en transportes compatibles. |
| 14–17 | Dos columnas de 301 px con separación de 18 px, etiquetas de 138 px, campos de 157 px, filas de 24 px y huecos verticales de 6 px; switches existentes de 40×20 px a la derecha. |
| 18–20 | Encabezados de sección independientes con línea de 1 px, selector de los ocho perfiles arriba a la derecha, administración de perfiles en su propia fila. |
| 21 | GDIGrid v0.9.7 centra todas las columnas salvo la primera. Se añade una primera columna de numeración N.º, no editable; las tres columnas de datos quedan centradas y mantienen su validación. |
| 22–23 | Iconografía/contraste del motor en estado habilitado; se mantiene el contraste atenuado de estado deshabilitado. Botones de barra separados 6 px. |
| 24–26 | Slot, repeticiones y grabación en una fila alineada con la tabla; botones de menú con dos glifos del catálogo; guardado centrado de 24 px. La tabla se adapta a la altura útil. |
| 27–30 | Barra TFT con 6 px entre botones, muestra de color más ancha, Capa al borde derecho, lienzo y encabezado de fotogramas alineados, contador a la derecha. |
| 31–33 | Cuatro miniaturas por fila, centradas en celdas con 6 px entre ellas; número de filas adaptable, navegación de reproducción centrada respecto al panel derecho. |
| 34–37 | Tres acciones de transferencia en una fila, glifos Delete/Selection/Monitor, muestra de color GDIEngine tipo Sample, tabla de miniaturas y fila inferior adaptables a la altura de ventana. |

## Compatibilidad de actualización

El instalador no sobrescribe la instalación bajo el nombre anterior. Desinstalar la versión antigua antes de instalar; si se usaba la versión portátil, deshabilitar su tarea de reloj. Se comprueba si la tarea antigua está habilitada antes de registrar la nueva; no se elimina automáticamente ninguna tarea antigua. No se migran ni borran las carpetas de preferencias, macros y TFT. La exclusión HID histórica se comparte para impedir operaciones concurrentes entre versiones.

## Validación ejecutada en el entorno Linux

- CMake Release: configuración y compilación de la biblioteca de protocolo y las dos suites portátiles, correcta.
- CTest: `protocol_tests` y `button_editor_tests`, 2/2 correctas.
- Revisión de API contra cabeceras y código local de GDIEngine 0.9.7: Glyph, WindowHeader, ActionPresentation, GridStyle, edición de celdas, ScrollBar, toggle y paleta.
- ICO: ocho entradas verificadas independientemente.
- Se conservaron sin cambios `Protocol.cpp`, `FactoryReset.cpp`, `Decode.cpp`, `Macro.cpp`, `TftImage.cpp`, `ProfileBackup.cpp` y las pruebas de protocolo.

## Pendiente de validación

No se dispone aquí de MSVC x64, SDK de Windows ni ratón físico. La compilación portátil no compila la GUI Win32. Debe ejecutarse GitHub Actions, verificar los cinco apartados en Windows con temas claro/oscuro, 96/120/144 DPI, cambios de tamaño, los estados de switches, teclado y escritura HID, incluyendo Bluetooth experimental, el reloj y el desinstalador. Revisar también la nitidez real del nuevo icono y el uso de recursos. No se certifica la alineación visual a partir de una captura ejecutada: las dimensiones se comprobaron estáticamente.
