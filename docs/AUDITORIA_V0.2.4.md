# AJ159APEXControl 0.2.4 — auditoría y límites

Base: ZIP v0.2.3 del usuario. Evidencia: `resources/app/dist/static/js/main_ace02afb.js` de AJAZZ Driver 2.1.94, SHA-256 `8b44162b7f8c2d6640b7ec38640b5441b5b48b63175d2996fdce3130e5c4bb01`. No se incluye código oficial ni `iot_driver.exe`. El flujo GitHub Actions conserva `spectrum95654/GDIEngine` `main`, estático MSVC x64 y `/MT`.

## Evidencia / decisión

| Función | Origen y decisión |
|---|---|
| Grabación local | `startHook`, `stopHook`, `recEvent`, `Yan`, `Uan`: teclado y botones dentro de documento, diferenciación de modificadores, tiempos capados a 65535, opción de tiempo fijo. Diálogo nativo con foco, sin hooks globales, sin captura de movimiento automática. Se suprimen autorepeticiones y se reservan liberaciones al acabar. |
| F9 | `setMacro` / `buffToMacroEvents`: identificador 249, flags, X/Y firmados y retardo. El lector oficial usa `flags >> 1` para movimiento compacto, el escritor usa retardo sin desplazar; se usa exclusivamente `F9 00 dx dy delayLE16`, incluso para retardos cortos. El lector propio rechaza los F9 compactos. El firmware real debe comprobarse. |
| Borrado macro | `_setMacro` del transporte `z9r`: al menos un bloque, longitud de datos no nulos, último bloque marcado. Vacío: 16, slot, índice 0, longitud 0, fin 1, payload cero. Solo con confirmación y relectura doble. No se garantiza que el hardware borre el slot. |
| Biblioteca | El oficial guarda listas con `getAPPMacroList`/`setAPPMacroList`. Aquí se usan archivos nombrados y carpetas locales mediante los diálogos de archivo, no se reproduce su formato interno ni una interfaz de carpetas propia. |
| TFT | `qpa`, `getTFTLCDDataRGBImg`, `setTFTLCDDataRGBImg`, `ian`, `kan`, `Zm`: rectángulo de límites exclusivos, tamaño RGB565, columnas primero, 56 bytes por bloque, 3 ms. Envío parcial solo estático, con el mismo handshake y confirmación. La base podría borrar/reemplazar una capa completa; no hay readback de píxeles. |
| Editor TFT | Herramientas locales añadidas sobre RGB888: borde, crop reescalado al lienzo, texto fijo Segoe UI 14 px, exportación PNG, GIF89a con paleta 3:3:2 y redondeo a centésimas. Son implementaciones propias, no copia de la interfaz oficial. |
| Perfiles | Se reutilizan comandos D3/D4/D0, 96/16; AJF1 y AJB1 son formatos propios, no compatibles con el fichero de AJAZZ. Los slots de macro son compartidos según la interfaz actual; esta suposición requiere validación física. Se seleccionan perfiles mediante `setProfile`; D3 no recibe índice en la consulta y puede contener campos compartidos. |
| Ahorro energético | `_ra.setMouseOption0` usa bit 4 de byte 12. Se modifica exclusivamente ese bit, con confirmación, sin reconstruir D3. El bit se incluye al restaurar ajustes conocidos desde AJF/AJB; no confirma el efecto físico. |

## Formatos y salvaguardas

* AJF1 = magia ASCII AJF1 y tres bloques de 64 bytes D3, D4, D0 del perfil. No incluye contenidos de slots de macro (solo sus referencias).
* AJB1 = magia ASCII AJB1, byte del perfil activo, ocho tripletas D3/D4/D0 y veinte buffers de macro de 256 bytes. No incluye TFT ni firmware. No es una imagen de memoria restaurable bit a bit.
* Se validan tamaños, cabeceras, perfil/nivel activo, asignaciones autorizadas, clic izquierdo y codificación de macros. Si se detecta un formato desconocido se cancela en vez de reinterpretarlo. No hay suma de integridad de archivo ni cifrado. Los parámetros editables se validan frente al destino antes de empezar a restaurar; campos no autorizados permanecen en el destino. D4 no reduce el campo de capacidad 06/08.
* Se conserva al menos un clic izquierdo físico: se instalan asignaciones de clic izquierdo primero. Cada escritura reutiliza las comprobaciones del núcleo existente. Restauración secuencial, no transaccional; no hay rollback de los datos escritos ni reintentos automáticos. Si falla se intenta restaurar el perfil activo anterior y debe hacerse diagnóstico manual. Las operaciones masivas son sincrónicas en la interfaz, con cursor de espera.
* Macros: leer dos veces, comparar snapshot antes de escribir, comprobar resultado con dos lecturas. Solo USB y 2.4 GHz. F9 y slots vacíos marcados experimentales.
* No se introducen comandos de firmware ni cambios al protocolo Bluetooth no validado. No se modifica debounce 1–10 observado previamente. La descripción de LOD en mm se conserva de la versión anterior, no está demostrada por el descriptor oficial.

## No activado y por qué

- `_l` deshabilita sueño profundo y sensibilidad adicional X/Y; no se habilitan esos campos. El setter de `_ra` no escribe los colores de batería/chargingSwitch en offsets 54–60; su presencia en otras clases compartidas no demuestra compatibilidad del APEX. No se añade escritura de RGB de ratón ni actualizaciones de firmware.
- BLE macro: sin evidencia física de ruta y formato. Lectura de imágenes TFT: no se encontró mecanismo de readback. El F9 de retardo compacto y otros eventos no autorizados permanecen protegidos. No se añade captura automática de movimiento relativo; se introducen X/Y manualmente.
- Las mejoras de diseño no reemplazan controles de GDIEngine existentes ni incorporan APIs nuevas que no se necesitan para estas funciones.

## Validación realizada

- Configuración CMake y compilación C++17 Release en Linux, CTest `protocol_tests` y `button_editor_tests`: 2/2.
- Regresión adicional: F9 extendido signed y rechazo compacto; slot vacío explícito, rectángulo exclusivo y orden RGB565 y envío simulado, límite de rectángulo/GIF, preservación de bits de D3, AJF/AJB roundtrip y rechazo de archivo inválido y ausencia de clic izquierdo.
- GIF del encoder C++ decodificado con Pillow: 128×128, dos fotogramas completos rojo y verde, 50 ms.
- NO se compiló la interfaz Win32/MSVC, no se ejecutó GitHub Actions, no se probó hardware, no se hizo commit ni push. Las pruebas de perfil cubren formatos y validación local, no una sesión completa real de copia/restauración.

## Pruebas Windows antes de publicar

1. Ejecutar flujo GitHub Actions MSVC x64 con GDIEngine main; comprobar ejecutable y setup, navegación/scroll de nuevas filas y DPI del monitor.
2. Grabar una macro corta en un slot de prueba, comparar tiempos, pulsaciones/liberaciones, relectura y ejecución. Verificar F9 extendido con desplazamiento pequeño, y luego limpiar ese slot experimentalmente.
3. Exportar AJF/AJB desde una configuración de prueba; verificar que se restablece el perfil activo al exportar; probar copia y restauración con modificaciones mínimas. Guardar copia previa. Comparar las lecturas D3/D4/D0 y las macros antes/después.
4. Enviar una imagen completa a capa de prueba; enviar rectángulo pequeño sobre ella. Verificar visualmente si preserva el resto de la capa. No usar imágenes irremplazables.
5. Cambiar ahorro de energía de forma controlada y restaurar su valor anterior. No interpretar la verificación del bit como medición energética.
