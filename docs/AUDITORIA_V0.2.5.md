# Auditoría v0.2.5

Base: AJ159APEXControl v0.2.4. Referencia visual: GDIEngine v0.9.0 linkfix suministrado; CI conserva `main` y enlace estático. Fuente oficial local: AJAZZ Driver 2.1.94, `main_ace02afb.js`, SHA-256 `8b44162b7f8c2d6640b7ec38640b5441b5b48b63175d2996fdce3130e5c4bb01`.

| Punto | Resultado |
|---|---|
| 1 | Botones: matriz, esquema, categorías y acciones compactadas. |
| 2 | DPI: ocho niveles, casillas y encabezados alineados, valores centrados, muestra RGB con GDIEngine. |
| 3 | Parámetros: sensor/respuesta, energía y perfiles; menús de perfil individual y respaldo integral. |
| 4 | Macros: selección de slot, grabación, editor, archivo, portapapeles y memoria agrupados. |
| 5 | TFT: archivo, herramientas, fotogramas y transferencia; sin reloj manual, información ni interruptor automático. |
| 6 | Sistema eliminado de la GUI; restauración global en Botones, esquina superior izquierda (decisión de distribución), botón 26×24, icono 14, radio 6, confirmación. CLI y rutinas de diagnóstico conservadas. |
| 7 | Cuenta regresiva de 1–90 s en Botones → TFT. El slider actualiza el borrador sin transmitir. Aplicar tiempo envía 55; Aplicar cambio asigna la acción D0. El valor inicial 30 s es local, no lectura del firmware. BLE de cuenta regresiva sigue bloqueado. |
| 10 | Configuración durante la carga: transporte cable prioritario si disponible; ninguna restricción nueva por carga. No se inventa un ajuste `chargingSwitch`. |
| 11 | Macros por Bluetooth: asignación permitida y ruta experimental de lectura/escritura. Ver límites abajo. |
| 14 | Título exacto Ajazz AJ159APEX, cinco pestañas, barra inferior eliminada; resultados transitorios y errores mediante GDIEngine, sin barra permanente. |

## Evidencia de protocolo y límites

- `_ra.setMouseOption0` del JS específico del APEX construye los campos de configuración hasta el desplazamiento 53. El getter interpreta `chargingSwitch` en 60, pero no se halló escritura equivalente en la ruta de este modelo. El descriptor `_l` no activa `clearBlueInfro`. Se conserva la capacidad existente de configurar el mouse mientras carga, sin exponer un campo ajeno.
- `z9r.getMacro` lee cuatro bloques de 64 bytes (96, slot y página); `_setMacro` usa 16, bloques útiles de 56 bytes. Los bloques leídos no tienen eco de comando. Se admite respuesta cruda 96 dentro de la envoltura BLE 06 55, inferida del transporte existente. No se considera validada físicamente ni identificada como la envoltura exacta de AJAZZ. Antes de escribir se exige confirmación en la GUI, dos lecturas concordantes con la referencia y decodificación válida; después, dos lecturas para verificar. No se reintenta automáticamente una escritura fallida. Los respaldos integrales siguen restringidos a USB/2.4 GHz. La ejecución de macros en BT ha sido confirmada por el usuario, no equivale por sí sola a programación BLE validada.
- Descartados 8, 9, 12, 13: suspensión profunda, colores indicadores de batería, lectura de imágenes de memoria TFT y grabación automática de movimiento X/Y. Se conserva edición manual F9 experimental ya incluida en v0.2.4 (no se añade captura de desplazamientos). Firmware fuera de alcance.
- Reloj: intento al abrir GUI; instalador y registro automático de tarea por usuario, con los disparadores existentes de inicio de sesión, desbloqueo y reanudación. Tras arranque en frío se ejecuta después de iniciar sesión. La base debe estar conectada; no hay confirmación de lectura del reloj. Sin servicio, polling ni proceso residente añadido. La tarea ejecuta temporalmente el mismo EXE. El portable registra la tarea al abrir la GUI si no existe una válida y habilitada.

## Pruebas

Compilación Release del núcleo C++17 con CMake en Linux; `protocol_tests` y `button_editor_tests`: 2/2 aprobadas. Se prueban límites 0/1/90/91 de cuenta regresiva, simulación BLE 96/16, separación de reportes de estado y datos crudos, rechazo de snapshot modificado antes de escribir y regresiones existentes. Esto no verifica la interfaz Win32 ni el hardware.

Pendiente: compilación de la aplicación y del instalador con MSVC (incluida integración real con GDIEngine main), renderizado a 100 % y otros DPI, ensayo de los disparadores de tarea en Windows y lectura/escritura de macros BLE en el AJ159 APEX. No se han enviado reportes al ratón ni modificado el repositorio remoto. Se preserva el workflow de compilación.
