# Complemento del análisis oficial AJAZZ 2.1.94 — v0.1.20

Base: v0.1.19 propia y JavaScript `main_ace02afb.js` de los archivos adjuntos. Se conserva el protocolo físico existente. No se redistribuye software oficial.

## Correcciones de interpretación

La enumeración protobuf `CheckSumType` del bundle declara BIT7=0, BIT8=1 y NONE=2. Los métodos `qpa.getTFTLCDDataRGBImg`, `z9r.getMacro`, `z9r._setMacro` y `z9r.setCountdown` usan el argumento numérico 0, no NONE. A5/96/16/55 se construyen con la convención BIT7 observada en los comandos propios: suma de bytes 0–7 = FF módulo 256. La implementación del driver no se ha desensamblado; comprobar la hipótesis en capturas físicas. Esto corrige la interpretación de la auditoría histórica 0.1.19, que permanece como registro.

## Pantalla

`qpa` seleccionado para `dangle_3950b`: RGB565, 128 × 128, cinco capas. `drawFrameToKeyboardGIF` prepara una vez (A5) y envía todos los cuadros 25. Se usan rectángulos completos, tiempo uniforme de 1–255 ms, máximo local conservador de 20 cuadros (655360 bytes), sin inferir capacidad total ni límite físico. El GIF usa índice inicial 0; imágenes estáticas usan índice de capa 0–4. Se conserva la fragmentación de 56 bytes, columna mayor, RGB565 BE. Se añade condición conservadora de ACK A5 con byte 1=1, no eco; el código oficial solo comprueba byte 1. Si la base responde con otra cabecera se detiene sin transferir píxeles. Se reintenta únicamente preparación con ACK A5 ocupado, hasta 11 intentos; no se repiten automáticamente transferencias de datos. AD antes de la transferencia. Sin readback documentado de imágenes. La vista previa usa GDI; GDI+ de Windows decodifica los formatos y cuadros, con fondo negro y ajuste proporcional. Validar GIF con transparencia y disposiciones de cuadros complejas. No hay edición de recortes ni exportación ni AC.

## Macros

`z9r.MACROMAX=20`, límite declarado de clase compartida, no capacidad físicamente comprobada. Solicitudes 96 [slot, página 0..3], respuestas concatenadas en 256 bytes según el JavaScript. No tienen cabecera identificadora documentada: se requiere doble lectura idéntica, rechazo de eco/status y decodificación estricta; aun así no es garantía de identidad física. Escritura 16 [slot, bloque, longitud útil total, último], carga útil 56 bytes; longitud recortada según último byte no cero como en el oficial. Repeticiones LE16 y eventos de código, bandera de pulsación bit 7, retardo corto 1–127 o LE16 adicional. Editor implementa teclado y botones (F0–F4); eventos de movimiento F9 y formatos desconocidos se rechazan para preservar macros existentes. Máximo local 252 bytes ocupados más terminador, no escribe macro vacía. Relectura doble y comparación semántica tras escribir, sin reintento de escritura. No se verifica si un slot está referenciado por otro perfil, se advierte antes de modificar. BLE excluido: el filtro HID existente espera eco de comando y los datos de macro no incluyen ese encabezado. Los slots se presentan al usuario como 1–20 (wire 0–19). Asignación 09 modo 0/1/2, slot y cero; se mantiene el método de escritura de botones propio y se protege clic izquierdo.

## Cuenta regresiva

`_l.isCountdown=true`, `setCountdown` 55 con segundos en offset 8. Acción oficial `[10,24,0,0]`. Intervalo 1–99. No se conoce método de relectura; solo se informa envío y se solicita confirmación. USB/2.4 GHz experimental; BLE no habilitado.

## D3 y campos que no se habilitan

Descriptor `_l` no declara `clearBlueInfro`, condición que la UI oficial usa para mostrar colores de carga y chargingSwitch. No habilita suspensión profunda ni sensibilidad X/Y adicional (banXY), aunque D3 tiene esos campos. El ahorro energético, LED y otros campos compartidos no están confirmados en este dispositivo. Se mantienen en diagnóstico, no se escriben. Las funciones de otros modelos, borrado de flash y actualización de firmware quedan fuera. No se reemplazan las funciones previamente validadas ni se migra a GDIEngine sin su fuente y una revisión separada.

## Validación física pendiente

1. Compilar MSVC x64 por workflow existente; probar campos de suspensión y valores 0/20/60/300/3600, además de rechazos 21/3601.
2. Cerrar AJAZZ, probar TFT AD. Usar imagen estática en una capa prescindible, capturar A5 y confirmar bytes/ACK, luego comparar pantalla. No usar GIF hasta validar estática. Probar GIF de dos fotogramas y luego otros tamaños.
3. Leer una macro de un slot de prueba; confirmar las cuatro respuestas 96 frente a capturas oficiales. Verificar la secuencia 16, relectura y asignación a botón no crítico. No sobrescribir slots usados sin respaldo de configuración. Probar USB y RF individualmente.
4. Probar cuenta regresiva con asignación temporal en un botón lateral. Restaurar asignación anterior al terminar.
5. Verificar visualmente ventanas, fuente, tiempo de GIF y ausencia de procesos residentes adicionales. No se ejecutó compilación Windows ni prueba de hardware en este entorno.
