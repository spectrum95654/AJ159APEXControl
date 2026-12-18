# Protocolo HID — AJ159 APEX

Documento técnico actualizado en v0.1.19. Los offsets son del bloque de 64 bytes, sin el Report ID de Windows. Las conclusiones se limitan al modelo investigado.

## Transporte

| Transporte | VID:PID | Usage Page:Usage | Reporte |
|---|---|---|---|
| Receptor / base | `3151:5007` | `FFFF:0002` | Feature 65, ID 00 |
| USB cableado | `3151:4026` | `FFFF:0002` | Feature 65, ID 00 |
| Bluetooth LE | `3151:402C` | `FF55:0202` | Input/Output 66, ID 06 y prefijo 55; consulta 77 especial |

En operaciones normales por receptor se conserva la ruta F7, F6 05, FE 40, consulta, F7 y FC. El reset utiliza una ruta distinta que omite FE y F6. No se altera la temporización existente. Detección automática por enumeración y consultas de lectura, prioridad USB, receptor, Bluetooth; una interfaz presente no garantiza disponibilidad real. Desconecta otros ratones compatibles si hay ambigüedad. Los cambios físicos de modo pueden requerir pulsar Actualizar.

## Comandos

| Código | Función |
|---|---|
| `F7` | Estado del receptor; batería candidata en byte 2 cuando la cabecera es válida |
| `77` | Estado Bluetooth; batería en byte 1; se descarta eco vacío; 88 indica suspensión |
| `D3 / 53` | Leer/escribir configuración general |
| `D4 / 54` | Leer/escribir tabla DPI |
| `D0 / 50` | Leer asignaciones/escribir botón individual |
| `85` | Perfil activo (consulta por receptor) |
| `8F` | Identificador interno candidato |
| `80` | Firmware USB candidato; BLE usa 77 para lectura candidata |
| `28 / D7` | Reloj de la base (sin checksum de cabecera) |
| `02` | Reset global del firmware |
| `AD` | Consulta directa de versiones TFT/flash, experimental |
| `A5 / 25` | Preparación y bloques de imagen TFT RGB565, solo construcción fuera de línea |

Checksum de cabecera: `255 - (sum(bytes[0..6]) & 255)`, almacenado en byte 7. No se calcula sobre el contenido completo. Los siete valores de polling rate son 125→08, 250→04, 500→02, 1000→01, 2000→84, 4000→82, 8000→81. En D3/53 la frecuencia está en 09. USB se limita a 1000; Bluetooth no permite ajustarla.

## D4/54 — tabla DPI

| Offset | Contenido |
|---|---|
| 00 | Opcode D4 o 54 |
| 01 | Perfil, índice 0–7 |
| 02 | Nivel activo, índice 0–7 |
| 03 | Campo bruto de tabla; se han observado 06 y 08 |
| 04–06 | Otros bytes de cabecera, conservar |
| 07 | Checksum |
| 08–17 | Ocho valores X, LE16 |
| 18–27 | Ocho valores Y, LE16 |
| 28–3F | Ocho tripletas RGB |

La referencia de fábrica tiene campo 03 = 06, seis niveles con DPI no nulo y dos deshabilitados. La captura del reset DPI de GearHub contiene 03 = 08 con seis niveles no nulos y dos deshabilitados; por tanto, 03 no debe tratarse como contador de niveles habilitados.

Desde la v0.1.9 se permite ampliar 06 a 08 cuando se habilita un nivel 7 u 8. No reduce el campo al deshabilitar, ni inventa una expansión desde valores desconocidos. Recalcula el checksum y conserva el resto de los datos. El activo debe tener ambos ejes no nulos. La interfaz y la consola comparten la construcción y la verificación del bloque D4. Desde la v0.1.16, el editor valida las ocho filas como conjunto y escribe un único bloque `54` si hay cambios, con un solo nivel activo habilitado. Permite deshabilitar el anterior y seleccionar otro en la misma operación; compara el D4 actual con la lectura inicial y verifica la tabla resultante. El comando de prueba `--set-dpi1` conserva su restricción a un nivel ya habilitado con ejes iguales. La regla de ampliación se prueba con paquetes construidos a partir de las referencias; la escritura física de esta revisión queda pendiente.

## D3 — configuración

El editor general agrupa los cambios en un único bloque `53`, reutilizando los constructores de cada campo. Compara el D3 recién leído con la instantánea del editor, conserva los campos no modificados, valida los valores cambiados y confirma la escritura mediante D3. Si no hay diferencias no escribe. La escritura conjunta está comprobada con respuestas simuladas; falta validación física.

08 perfil activo; 09 frecuencia; 0A debounce; 0C bit 2 Ripple; 0F Scroll Emulation; 28–29 suspensión BLE; 2C–2D suspensión 2.4 GHz; 34 LOD; 35 Straight Correction. 0E (intervalo de doble clic) y 10 (retardo de vibración) se muestran como brutos. El editor conserva los bytes desconocidos.

## D0 — asignaciones

16 registros de cuatro bytes. La escritura 50 admite slots 0–4 y 14–15. Antes de cualquier modificación efectiva se exige que la matriz resultante conserve al menos un botón pulsable (slots 0–4) con acción `01 00 F0 00`. No se admite macro mientras se pulsa en los slots 14–15. El layout oficial FP muestra los controles 1–5, 8 y 9; los dos últimos corresponden a los slots 14 y 15 (offsets 0x38 y 0x3C). Las acciones originales son `01 00 F5 01` y `01 00 F5 FF`. La matriz oficial sra coincide con la referencia D0 de fábrica. Las nuevas escrituras de rueda requieren validación física. El lector exige dos bloques consecutivos iguales, hasta cuatro consultas; rechaza estados F7, ecos de la solicitud y bloques vacíos. Se verifica el perfil. Registros no identificados se conservan.

Formatos admitidos: `00 K1 K2 K3` (teclas conocidas sin huecos/duplicados; todo cero deshabilita), `01 00 F0..F4 00` (mouse), `03 00 E2/E9/EA 00` (multimedia), `14 00 00/01/02 00` (DPI) y `0B K intervalo repeticiones` (Rapid-fire). No se habilitan códigos arbitrarios. No hay editor de macros internas 16/96.

## Reset global y reloj

Reset: `02 00 00 00 00 00 00 FD` y 56 ceros. Lectura previa, un envío, espera 350 ms, D3 y comprobación D4/D0 de ocho perfiles, D3 final. Las referencias D4 comprueban nivel activo y contenido de tabla; no todos los bytes de cabecera. No se envían F6 05 ni FE 40 en esa ruta. Si la referencia difiere, se informa el error sin corregir ni repetir automáticamente. En las pruebas previas el reset conservó la pantalla de la base.

Reloj: Report ID 00, comando 28, marcador D7 en byte 8 del reporte completo, año big-endian en 9–10, mes/día/hora/minuto/segundo en 11–15. Resto cero. Sin checksum. No se lee confirmación del reloj. La base se detecta independientemente del mouse.

## Referencias

- Capturas propias de GearHub y del software oficial.
- [OpenMouse](https://github.com/OpenMouse-Project/mouse-protocol).
- [AJAZZ Control Center](https://github.com/Aiacos/ajazz-control-center).
- [HidD_SetFeature](https://learn.microsoft.com/windows-hardware/drivers/ddi/hidsdi/nf-hidsdi-hidd_setfeature).
- [Task Scheduler](https://learn.microsoft.com/windows/win32/taskschd/task-scheduler-schema).

## Complemento v0.1.19

DPI: 50–42000, paso 50, según `Ki` y `Hi`. Suspensión: 0, 20 s observado, o múltiplos de 60 hasta 3600 s. La escritura conserva la comparación de instantánea y verificación D3/D4. Los valores existentes fuera del rango nuevo se conservan cuando no cambian.

Base TFT: `AD 00 00 00 00 00 00 52` y relleno de ceros; envío directo al HID de la base (no F6/FE), espera de 5 ms, lectura. La respuesta esperada comienza en AD; LE16 en 01–02 (TFT) y 03–04 (flash). No se interpreta como versión semántica. Pendiente de captura física.

Para los nuevos campos y las estructuras de imagen, véase [auditoría](AUDITORIA_AJAZZ_2.1.94.md).

## Complemento v0.1.20

Los campos de suspensión se editan en segundos. Para A5/25, 96/16, 55 y nuevas acciones, ver [AUDITORIA_V0.1.20.md](AUDITORIA_V0.1.20.md). Nuevas escrituras experimentales; los resultados simulados no certifican funcionamiento físico.


## Resets parciales v0.1.24

Referencia oficial AJAZZ 2.1.94, descriptor `_l` del AJ159 APEX y matriz `sra` coincidente con D0 de fábrica. `Reset all DPIs` llama a `setDpis(defaultCurrentDPI, count, [DPI X, DPI Y], dpiColors)`; se conservan colores. La implementación usa `54`, 400/800/1200/1600/2400/3200/0/0 en ambos ejes, activo índice 1 y cabecera D4 vigente (no fuerza el campo 03 a 06). `50` restaura un solo slot físico. `53` restaura parámetros conocidos desde la captura D3, conserva perfil, frecuencia y bits desconocidos. Son escrituras verificadas con snapshots, no códigos de reset parcial desconocidos. Ninguna envía `02`.

Clear Screen llama a `setFlashChipErase` en el modelo de base `qpa`: `AC 00 00 00 00 00 00 53`, respuesta tras 150 ms `AC AA AA 55 55`; la interfaz oficial estima 55 s. Se usa exclusivamente la interfaz HID de la base VID 3151/PID 5007/usage 2, previa lectura AD válida. Se confirma aceptación, no contenido borrado ni finalización física. Es borrado del chip de pantalla según el nombre de función oficial, no una operación comprobada de borrado selectivo por archivo. No se envían comandos de firmware ni se reintenta AC. No se dispone de respaldo por lectura de imágenes.

Auditoría opcional de macros: doble lectura de cada slot 96 antes y después del reset 02, comparación de bytes/eventos; un slot previamente vacío no demuestra que el reset elimina macros. No se habilita para BLE por faltar encapsulado de respuesta de macros.
