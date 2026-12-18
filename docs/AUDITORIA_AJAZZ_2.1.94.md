# Contraste de ingeniería inversa — AJ159 APEX / v0.1.19

## Base de trabajo

- Fuente propia: AJ159APEXControl-main.zip, versión CMake 0.1.18.
- Software AJAZZ Driver (R), JavaScript extraído `main_ace02afb.js` (SHA-256 `8b44162b7f8c2d6640b7ec38640b5441b5b48b63175d2996fdce3130e5c4bb01`).
- Se usan nombres de clases y estructuras como evidencia de análisis estático, no se redistribuye el bundle oficial.
- Las capturas físicas previas tienen prioridad frente a supuestos del software compartido. No se incorpora `iot_driver.exe` ni mecanismos de firmware.

## Descriptores específicos

`mouse_pan1080_g62b_screen_1k_8k_3950` / `AJ159 APEX`, `otherSetting:_l`, `layout:Ki` (inalámbrico) y `Hi` (USB). Ambos declaran 8 niveles, 50–42000, paso 50. `Hi` limita sondeo a 1000 Hz; `Ki` llega a 8000 Hz. No se modifica política BLE propia. `_l` declara debounce máximo 10 y mínimo visual 2; se conserva el rango propio 1–10, previamente observado. Los límites sleep son 0–60 minutos en ambos transportes; `_BufferToSleepTime` multiplica por 60. Los límites de sueño profundo son ambos cero. `banXY:true` oculta sensibilidad extra, no la tabla D4 X/Y ya validada. `isCountdown:true` habilita la función de cuenta regresiva.

## D3 (offsets sin Report ID)

| Campo | Evidencia | Decisión |
|---|---|---|
| 08–0A | perfil, tasa, debounce | Existente |
| 0C.2 | smooth | Ripple existente |
| 0C.4 | powerSaveMode | Diagnóstico, no editar |
| 0E/0F/10 | buttonChange/wheelToButton/buttonToWheel | Conservar edición 0F existente, otros solo diagnóstico |
| 28–29 y 2C–2D | sleep normal BT/RF, LE16 segundos | Ampliado |
| 2A–2B y 2E–2F | deep sleep | Descriptor deshabilita; diagnóstico |
| 32/33 | xSensitivity/ySensitivity | Descriptor oculta; diagnóstico |
| 34/35 | liftCutOff/angelSnap | Existentes |
| 36–3B | batteyColorArr, 2 tripletas RGB | Diagnóstico; no escritura |
| 3C | chargingSwitch | Diagnóstico; no escritura |

Fuente: `_ra.getMouseOption0` / `_ra.setMouseOption0`, clase base `z9r`. No adoptar reconstrucción completa con ceros del configurador oficial: el editor propio conserva campos desconocidos y usa verificación posterior.

## TFT

Descriptor `dangle_3950b`: 128×128, `isRgb:"16"`, fecha, cinco capas. Clase `qpa`: `getOLEDversion` usa AD y checksum BIT7, versión LE16 en bytes 1 y 3. Consulta nueva `--tft-info` (independiente del transporte del mouse).

`kan` y `Zm` convierten RGB888 a RGB565, con truncado 5/6/5 bits; recorren columnas primero (x exterior, y interior), y emiten primero el byte alto. `ian` calcula rectángulo con right/bottom exclusivos. Para una imagen estática la llamada usa frameNum=1, currentFrame=picLayer (índice 0–4), frameDelay=0. `getTFTLCDDataRGBImg` prepara A5 con longitud LE32 repartida en offsets 4–5 y 16–17, rectángulo en 8–15, sin checksum. `setTFTLCDDataRGBImg` envía 25 con índice de bloque LE16 en 4–5, longitud útil en 6, checksum BIT7 y hasta 56 bytes de datos. La espera oficial entre paquetes es 3 ms. El paso de preparación consulta una respuesta con byte 1 igual a 1 antes del envío; no hay lectura completa de vuelta en el método estudiado.

Se implementa `buildTftImagePackets` fuera de línea para una imagen estática de rectángulo completo. 32768 bytes RGB565, 586 paquetes, último con 8 bytes útiles. Todavía no hay carga de archivo, interfaz, envío ni escritura de imágenes. El rectángulo completo es un caso elegido para simplificar; validar con capturas reales antes de habilitar. GIF y recortes quedan pendientes. No implementar AC (borrado de flash) ni comandos de actualización.

## Cuenta regresiva y macros — pendientes de validación

- `DEn` declara cuenta regresiva 1–99 s, inicial 30. `z9r.setCountdown`: comando 55, segundos en byte 8, modo de checksum 0. No es un comando directo TFT; debe validarse la ruta al mouse para cada transporte antes de añadir escritura. No confundir con el prefijo BLE 55.
- `z9r.getMacro`: comando 96, slot en byte 1, cuatro consultas de páginas en byte 2 (0–3), modo de checksum 0. `setMacro` usa 256 bytes de trabajo y `_setMacro` comando 16, con fragmentos de 56 bytes. El formato de evento incluye contador LE16, código, bit de pulsación y retardo corto o extendido. La asignación de macros y el comportamiento de lectura de páginas aún requieren contrastar capturas reales y límites de slots del APEX. No habilitar escrituras de macros sin esa comprobación. Mantener protección del clic izquierdo.

## Pruebas recomendadas en Windows

1. Compilar con MSVC x64 vía GitHub Actions existente. Verificar apertura, interfaz, instalador y comando `--version`.
2. Con el configurador oficial cerrado, consultar Información TFT con mouse apagado y base conectada. Guardar AD bruto, repetir con mouse encendido; comparar con el oficial. No se escribe en pantalla.
3. En un perfil de prueba leer D4, aplicar 50 y 42000 en niveles no activos, comprobar relectura y después restaurar valores anteriores. Validar por transporte sin asumir soporte físico por el descriptor.
4. Probar suspensión de 5 y 60 minutos y conservar/restaurar ajustes originales. Verificar D3, sin cambiar los demás campos.
5. Capturar transferencia de una imagen estática oficial (A5/25) antes de habilitar la carga propia. Verificar posición, capa, checksum y tiempos.

Pruebas unitarias Linux: regresión del núcleo, extremos DPI y valores inválidos, nuevos tiempos de suspensión, consulta AD simulada con eco y transportes incorrectos, conversión RGB565, orden de píxeles, longitud, índice, checksum y límites de capa. No equivalen a validación física o compilación MSVC.
