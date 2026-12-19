# AJ159APEXControl v0.2.6 — revisión de integración

Base: v0.2.5. Referencia local de API: GDIEngine v0.9.7. El workflow obtiene main; no se verificó en esta sesión el commit remoto actual.

| Puntos | Integración en código fuente |
|---|---|
| 15–17 | Actualización de desplegables y reducción de reconstrucciones. |
| 18–20 | DIB reutilizable, repintado regional del TFT y miniaturas; reducción de invalidaciones. Falta medir el efecto. |
| 21–22 | Revisión estática de propiedad y destrucción de recursos, retirada de controles obsoletos y reutilización de API. Auditoría exhaustiva y contadores GDI/USER pendientes. |
| 23 | Conservada ruta GDIEngineApps/AJ159APEXControl/settings.ini; límite DPI persistente. |
| 24–29 | Carga con worker, detección automática, indicadores de encabezado y notificaciones temporales; sin selector de transporte ni barra inferior visible. La lectura de editores todavía puede ser síncrona. |
| 30 | Panel de función individual y grupo de acciones. |
| 31–33 | Slider DPI conjunto, radio, límite discreto con confirmación si reduce valores, paleta lateral. |
| 34–38 | Parámetros compactados, controles de aplicación automática, switches y restauración. |
| 39 | Propagación de tema y repintado de descendientes. Validación visual pendiente. |
| 40 | Edición directa GDIGrid, iconos y acciones de archivo/portapapeles. Conserva tres columnas de datos, sin columna de numeración adicional. |
| 41 | TFT con lienzo 256 px, miniaturas, barra de herramientas, paleta y transferencias existentes. |
| 42–44 | Fondo blanco, recurso ICO derivado del Glyph::Mouse, créditos mediante popup del motor. |

## Métricas de diseño

Unidades lógicas a 96 DPI: encabezado 28 px; separación encabezado–navegación 4 px; navegación 42 px; separación navegación–contenido y filas principales 6 px; altura principal de controles 24 px; iconos de acciones 14 px. Se utiliza escalado DPI. La implementación usa una ventana de 660 × 480 px de área cliente para el ajuste del contenido; no es una medición visual en Windows. Los controles internos de GDIEngine conservan sus métricas propias.

## Validación y límites

- CMake/CTest en Linux: protocol_tests y button_editor_tests aprobados (2/2). No se compila el código Win32 en esa plataforma.
- Comprobación estática de referencias Glyph en cabeceras de GDIEngine v0.9.7.
- Sin MSVC ni dispositivo físico disponible. No se certifica compilación de GUI, apariencia exacta, verificación HID física, ausencia de fugas o rendimiento. Los puntos anteriores describen cambios de fuente, no aceptación definitiva.
- Verificar inicio, reconexión, temas y foco, alineación y espaciado a 96 DPI y escalados superiores, edición de celdas, selección DPI, confirmaciones, miniaturas, animación, transferencias y cierre de popups. Mantener las escrituras experimentales con confirmación.
- El recurso ICO se rasteriza a partir de la forma existente Mouse para el ejecutable y setup; no añade un renderizador en ejecución.
