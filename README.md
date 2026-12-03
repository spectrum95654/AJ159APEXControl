# AJ159APEXControl v0.1.8 — editor nativo experimental

**By Abel Ledo** — Abel Elias Ledo Amachi · Spectrum Engineer Technologies.

Los créditos están disponibles desde la ventana principal, incluso sin un mouse conectado. Los metadatos del ejecutable y el registro del instalador incluyen la autoría o el editor.

Actualización sobre v0.1.3, cuyas lecturas D3/D4/D0 y escrituras de Debounce, perfil, DPI1 y lateral delantero se verificaron en hardware por 2.4 GHz, USB y Bluetooth LE. Los controles ampliados de esta versión requieren su propia validación física. C++17/Win32, Windows x64 exclusivamente (AMD64), runtime C++ estático. Sin procesos residentes, drivers propios, .NET, Electron, WebView, telemetría ni escritura de firmware, imágenes o GIF. La tarea de reloj opcional sigue siendo puntual y usa la base, independientemente del transporte seleccionado.

## Compilar

En el repositorio reemplaza los archivos incluidos en el ZIP de cambios (mantén la estructura de carpetas), o usa el ZIP completo. GitHub Actions → Build AJ159APEXControl x64 → Run workflow. El artifact `AJ159APEXControl-v0.1.8-x64` contiene `AJ159APEXControl_v0.1.8_Portable_x64.zip`, `AJ159APEXControl_v0.1.8_Setup_x64.exe` y SHA256SUMS.txt. No se entrega un EXE precompilado con los fuentes. El núcleo se probó localmente con GCC/CMake/CTest; el instalador y la GUI requieren verificación MSVC y Windows físico.

## Uso

1. Cierra el configurador oficial y selecciona explícitamente el transporte. Usa Diagnóstico completo para comprobar que las lecturas son correctas.
2. Abre General / perfiles, DPI y colores o Editar botones. Pulsa Leer dispositivo. El encabezado indica perfil activo y frecuencia **almacenada**, no una medición de la tasa efectiva.
3. Elige el campo o nivel y modifica el valor. Pulsa Aplicar cambio y confirma. Solo se aplica el elemento seleccionado; si cambias de elemento sin aplicar, la edición se descarta.
4. Se toma una lectura nueva, se compara con la captura del editor, se envía una escritura únicamente si hay cambios y se verifica por relectura. Si hay una discrepancia, no se reintenta ni revierte automáticamente. El editor obliga a leer de nuevo antes de otra escritura, incluso tras un error. Si hubo un error después de escribir, el cambio puede haber sido aplicado.

### Restaurar configuración de fábrica (experimental)

Botón exclusivo de la ventana principal, con confirmación nativa y opción No predeterminada. Cierra el configurador oficial, selecciona el transporte y despierta el mouse. El reset global elimina los ajustes personalizados de los ocho perfiles. En las pruebas del configurador oficial, la pantalla TFT, sus ajustes y GIF se conservaron. No se envían comandos de escritura de firmware ni de multimedia.

- Paquete original `02 00 00 00 00 00 00 FD` seguido de 56 ceros. USB/2.4 GHz: Feature Report 65 bytes con ID 00. BLE: 66 bytes con ID 06 y prefijo 55.
- Antes de escribir se comprueba D3. El camino de Reset y sus lecturas de verificación **omite F6 05 y FE 40**, incluso en 2.4 GHz; las operaciones normales conservan su ruteo histórico ya probado. En el receptor solo se usa F7/FC para las consultas. La necesidad de FE/F6 en otras operaciones no se modifica en esta versión.
- Un solo envío de 02, espera de 350 ms (margen sobre las notificaciones observadas de 117/159 ms), lectura de D3, D4 de los ocho perfiles, dos lecturas consecutivas coincidentes D0 por perfil (hasta cuatro intentos de lectura) y D3 final. Los bloques de referencia se usan solo para comparar; jamás se escriben al dispositivo. Se compara el contenido DPI y el nivel activo de todos los perfiles con el patrón capturado del perfil 1; si otro perfil tiene valores de fábrica distintos, se informará que no se pudo confirmar, no se corregirá automáticamente.
- Si falla la lectura previa no se envía 02. Si falla el envío o la verificación posterior, el reset puede haberse aplicado: volver a leer y no repetir automáticamente. No se añade comando CLI, temporizador residente ni modificación a Hid.cpp. Los editores siguen requiriendo una lectura nueva al abrirse. La selección de frecuencia se invalida y se actualiza tras verificación exitosa.
- Las capturas oficiales ya confirmaron los tres formatos, pero la ejecución del nuevo camino nativo, en especial 2.4 GHz sin FE/F6, requiere prueba física. La prueba de protocolo simulada no demuestra comportamiento del firmware. No se ha verificado persistencia tras apagar por completo el mouse.

### General / perfiles

| Campo | Valores habilitados |
|---|---|
| Debounce | 1–10 ms |
| Perfil activo | 1–8 |
| Scroll Emulation | 1–255 ms |
| Ripple Correction | 0/1; preserva otros bits |
| LOD | 0 = 0.7 mm, 1 = 1 mm, 2 = 2 mm |
| Straight Correction | 0/1 |
| Suspensión Bluetooth | 0, 20, 120 segundos (solo observados) |
| Suspensión 2.4 GHz | 0, 20, 60 segundos (solo observados) |

Frecuencia: selector de la ventana principal, limitado a 1000 Hz por USB, hasta 8000 por 2.4 GHz; deshabilitado por Bluetooth. Si el D3 cableado contiene >1000 Hz, se mantiene la protección de v0.1.3: ajusta explícitamente a 1000 antes de editar D3. No se cambia automáticamente. El intervalo de doble clic y el retardo de vibración de botones se muestran en diagnóstico, pero no se escriben: sus rangos/unidades no están confirmados. También se preservan todos los bytes no identificados; no se insertan FF 08 en D3[0x11:0x13].

### DPI y colores

Se puede editar cada nivel del perfil activo: DPI (rango de prueba conservador 400–12800, pasos de 50; 0 deshabilita), RGB de seis dígitos RRGGBB y selección activa. Las dos tablas DPI se escriben con el mismo valor solo si coincidían para ese nivel. No se puede deshabilitar el nivel activo; selecciona otro primero. El byte D4[3] se conserva (no representa necesariamente el número habilitado). Por precaución, no se habilita un nivel nulo si su índice es >= D4[3], pues no se ha validado la semántica para ampliar ese campo; usa el oficial en ese caso. Los colores pueden afectar a otros perfiles. El editor no presupone ejes X/Y independientes.

### Botones

Se permite escritura experimental en los slots 1–4 (derecho, central, lateral delantero y lateral trasero). El izquierdo se protege para conservar una vía de control; slot 5 y rueda quedan en diagnóstico porque su ubicación física/función exacta no se ha confirmado completamente. Los slots reservados nunca se escriben. Lateral delantero Mute/Forward ya validado en v0.1.3; las demás combinaciones/slots requieren prueba física. Presets: clics, atrás/adelante, volumen, silenciar, DPI Cycle/+/-, A, Ctrl+C, Ctrl+Shift+Esc y Rapid-fire A. Para otros valores conocidos, elige Personalizado y usa cuatro bytes HEX separados por espacios:

- `00 K1 K2 K3`: 1–3 códigos HID Keyboard, sin huecos ni duplicados; rellena con 00. A–Z 04–1D, números 1–0 1E–27, Enter/Esc/Backspace/Tab/Espacio 28–2C, F1–F12 3A–45, modificadores E0–E7.
- `00 00 00 00`: deshabilitar.
- `0B 04 64 0A`: Rapid-fire A, 100 ms, 10 repeticiones. Intervalo y repeticiones: 1–255 (máximo observado, mínimo de prueba). No se crean macros residentes.
- `03 00 E2 00`: silenciar; E9 sube, EA baja volumen.

No se envían asignaciones arbitrarias ni códigos desconocidos. Para restaurar un botón se lee y aplica el preset original.

### Transportes y diagnóstico

| Modo | VID:PID | Colección | Transporte |
|---|---|---|---|
| 2.4 GHz | 3151:5007 | FFFF:0002 | Feature 65, ruta F6/FE, F7 y FC |
| USB | 3151:4026 | FFFF:0002 | Feature 65 |
| Bluetooth LE | 3151:402C | FF55:0202 | Input/Output 66, ID 06, prefijo 55; estado 77 |

Batería USB no disponible, BLE porcentaje candidato, versión firmware USB/BLE candidata, versión por receptor sin validar. Se mantienen los comandos de ruteo heredados F6/FE en operaciones normales; el Reset no los usa. No se añaden comandos desconocidos. Se mantienen diagnóstico, exportación TXT, comparación de capturas y CLI de v0.1.3. Los editores nuevos se ejecutan solo mediante GUI. La comunicación está serializada mediante mutex de sesión; el configurador oficial externo debe permanecer cerrado. Las llamadas Feature USB son síncronas y dependen del controlador. No hay timers ni polling continuo; durante una operación puntual existen esperas y lecturas de verificación acotadas.

### Pruebas iniciales recomendadas

Empieza en 2.4 GHz, Profile2, con el oficial cerrado. Lee General y cambia solo LOD (2 → 1), verifica D3. Lee DPI y cambia solo nivel 2 (800 → 850), verifica D4. Lee botones y cambia lateral delantero a Subir volumen, verifica D0 y el funcionamiento físico. Detén las escrituras si aparece un error o cambio inesperado. Guarda el diagnóstico. Repite después en USB y BLE. La persistencia tras apagar físicamente el mouse, batería BLE y nuevas funciones aún requieren pruebas.

## Documentación de referencia v0.1.2 (histórica)

# AJ159APEXControl v0.1.2 — AJAZZ AJ159 APEX

Utilidad experimental nativa para Windows 10/11 x64 (AMD64). C++17, Win32, HID y Task Scheduler COM. Sin .NET, Electron, WebView2, PowerShell en ejecución, controlador propio ni servicio adicional. El runtime C++ se enlaza estáticamente (/MT en Release). Solo se utilizan las DLL del sistema.

## Obtener el ejecutable

Sube el contenido de este proyecto a un repositorio GitHub (puede ser privado). En **Actions → Build AJ159APEXControl x64 → Run workflow**, ejecuta el workflow en `main`. Si compila y pasan las pruebas, descarga el artifact `AJ159APEXControl-v0.1.2-x64`: contiene el EXE, README y SHA256SUMS. No se publica automáticamente código ni una release pública. Alternativamente, desde Visual Studio Build Tools con MSVC y Windows SDK:

```cmd
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

No se incluye binario Windows precompilado en este ZIP de fuentes.

## Primer uso

1. Extrae AJ159APEXControl.exe a una ruta fija de tu cuenta (por ejemplo `%LOCALAPPDATA%\AJ159APEXControl\`).
2. Cierra el configurador oficial y los scripts AJAZZ. Conecta la base por USB, enciende el mouse en 2.4G y muévelo.
3. Abre AJ159APEXControl.exe. Pulsa **Interfaces HID**, **Leer frecuencia** y **Estado F7**. La interfaz compatible es VID 3151, PID 5007, Usage Page FFFF, Usage 0002, Feature Report 65 bytes. Solo se abre una interfaz compatible; si hay varias, no se envía ningún comando.
4. Pulsa **Sincronizar ahora** y comprueba la pantalla de la base. Un envío correcto no equivale a lectura de confirmación del reloj.
5. Elige una frecuencia y pulsa **Aplicar**. Se obtiene una lectura fresca D3, se cambia solo el byte de frecuencia y el encabezado necesario, y se verifica la respuesta. Si la escritura se intentó pero hay error, puede haberse aplicado; vuelve a leer y no repitas escrituras a ciegas. No mide la tasa efectiva USB.
6. Pulsa **Diagnostico D3 + F7** y copia el resultado de la caja de texto (Ctrl+A, Ctrl+C). Permite estudiar otros parámetros sin escribir ajustes. También puedes usar la opción F7 por separado si el mouse no entrega D3.

## Automatización opcional

Primero desactiva tu tarea anterior con `Desinstalar.cmd` de AJAZZ_Hora_Automatica. No se elimina automáticamente esa tarea ni sus archivos.

Pulsa **Activar reloj auto.** para registrar una tarea `AJ159APEXControl-Reloj-<SID>` mediante COM, con privilegios normales y sin almacenar contraseñas. Usa el EXE en su ubicación actual; no lo muevas mientras la tarea esté activa. Los disparadores son inicio de sesión, eventos de reanudación (Power-Troubleshooter 1, Kernel-Power 107/507) y desbloqueo, con 10 s de retraso. Se admite batería, sin despertar el equipo; no hay intervalo periódico. La ejecución silenciosa reintenta hasta 12 veces con 5 s de espera y finaliza; Task Scheduler limita la ejecución a dos minutos. No se crea un proceso residente. No detecta una reconexión arbitraria de la base durante una sesión activa. La tarea no se ejecuta al registrarla: prueba **Sincronizar ahora**. Consulta el resultado de la tarea en el Programador (0 = envío correcto, 1 = fallo). Verifica los disparadores en tu Predator.

Para desinstalar, pulsa **Desactivar reloj auto.** y cierra la ventana. Elimina el EXE y su carpeta si está vacía. La versión instalable se desinstala desde Configuración de Windows o el instalador. Si Windows impide registrar la tarea, no eleves por defecto: comprueba permisos de la cuenta y el mensaje de error.

## Argumentos

Ejecuta desde CMD con `start /wait ""` para esperar al proceso GUI y obtener su salida en la consola:

```cmd
start /wait "" AJ159APEXControl.exe --list
start /wait "" AJ159APEXControl.exe --sync-clock
start /wait "" AJ159APEXControl.exe --get-rate
start /wait "" AJ159APEXControl.exe --set-rate 8000
start /wait "" AJ159APEXControl.exe --status
start /wait "" AJ159APEXControl.exe --diagnostic
start /wait "" AJ159APEXControl.exe --enable-clock-task
start /wait "" AJ159APEXControl.exe --disable-clock-task
```

`--auto-clock` está destinado a la tarea: no abre ventanas ni imprime texto, y devuelve código 0 o 1. `--status` y `--diagnostic` muestran datos hexadecimales; se interpreta la batería solo cuando el estado cumple las condiciones observadas y se muestran debounce y Scroll Emulation de D3. Los informes brutos excluyen el Report ID (posición inicial de Windows). La enumeración manual muestra todas las interfaces HID presentes, incluso las que no se pueden abrir; la comunicación del protocolo sigue limitada al VID/PID y colección de la base conocidos. No se abre un canal de lectura de movimiento del mouse ni se registran eventos de entrada. Un mutex temporal evita que dos operaciones AJ159APEXControl de la misma sesión se solapen; no sustituye cerrar otros configuradores ni garantiza exclusión entre distintas sesiones de Windows.

## Protocolo y límites

Portado de los archivos aportados `AJAZZ_Cambiar_Hz (1).zip` y `AJAZZ_Hora_Automatica.zip`. Report ID cero; paquetes de 65 bytes. Reloj 28/D7 y campos de fecha local, lectura F7/F6/FE/D3/FC; escritura 53 con checksum de cabecera `255 - (sum(bytes[0..6]) & 255)` y frecuencia en byte 9 del bloque de 64 bytes. El cambio valida todos los bytes de datos 8–63 salvo el 9. Los diagnósticos usan los comandos de consulta/ruteo ya conocidos, sin comandos de modificación de ajustes. No implementa escritura de firmware, memoria de imágenes, GIF, emparejamiento, reset, ni comandos arbitrarios. DPI, botones y perfil se interpretan según los volcados confirmados; los campos desconocidos siguen como datos brutos. No interpreta datos DPI residuales de F7. No escribe debounce, Scroll Emulation, DPI ni otros ajustes nuevos. 

La interfaz es Win32 clásica; las operaciones HID síncronas pueden bloquearla brevemente mientras responda el dispositivo, y los tiempos de retorno de la API dependen del controlador. No hay temporizadores ni hilos propios permanentes. Al cerrar la aplicación, su consumo propio es cero, salvo las ejecuciones puntuales de la tarea opcional. Los 8000 Hz del dispositivo pueden aumentar por sí mismos la carga del sistema/juego, independientemente de AJ159APEXControl.

## Estructura

- `AJ159APEXControl.cpp`: ventana y argumentos.
- `src/Hid.cpp`: enumeración, filtros y transporte HID, RAII.
- `src/Protocol.cpp`: construcción y validación de paquetes, sin dependencia Win32.
- `src/App.cpp`: acciones y presentación de diagnósticos.
- `src/Automation.cpp`: registro/eliminación de tarea COM.
- `tests/ProtocolTests.cpp`: transporte simulado y validación de paquetes sin hardware.
- `.github/workflows/build.yml`: compilación x64, pruebas y artifact.

## Validación

Las pruebas del núcleo C++ se ejecutaron satisfactoriamente con GCC en Linux. Se verificaron reloj, siete códigos de frecuencia, checksum, preservación, secuencia de lectura, no escritura si ya está configurado, rechazo de respuestas incorrectas y límite de reintentos. Para esta versión quedan pendientes la compilación MSVC y la validación de las novedades con el equipo físico. No se ha medido el consumo en Windows.

Referencias API: https://learn.microsoft.com/windows-hardware/drivers/ddi/hidsdi/nf-hidsdi-hidd_setfeature y https://learn.microsoft.com/windows/win32/taskschd/task-scheduler-schema

## Cambio de nombre

El nombre definitivo del proyecto y del EXE es `AJ159APEXControl`. Si llegaste a registrar una tarea con la compilación anterior, desactívala desde aquella versión antes de activar la nueva, para evitar tareas duplicadas.

## v0.1.1 — Inspector ampliado (historial)

- `--get-d3`: frecuencia, debounce (byte 10), Scroll Emulation (byte 15) y perfil bruto.
- `--status`: batería (byte 2 de F7) si cumple la cabecera de estado observada; el dato puede ser la última respuesta almacenada, no garantiza una muestra instantánea. Base accesible y mouse disponible son estados distintos.
- `--get-dpi`, `--get-buttons`, `--get-profile`: pruebas de lectura D4, D0, 85. D4 y D0 usan el índice de perfil del D3. El encabezado sigue el checksum de cabecera de D3 y el mismo ruteo F6/FE/F7/FC; es una hipótesis aún no probada en hardware. Se muestran los 64 bytes, incluyendo respuestas con opcode inesperado, sin interpretarlas en ese caso.
- `--diagnostic-all`: F7, D3 y, si D3 responde, D4, D0, 85. Un error de bloque no elimina las demás lecturas.
- Comparar anterior: diferencias byte a byte entre las dos últimas capturas del mismo tipo en esta sesión. Guardar TXT: exporta el texto visible. No se guarda automáticamente ningún archivo.
- Referencia externa de opcodes y posiciones candidatas: https://github.com/Aiacos/ajazz-control-center/blob/develop/docs/protocols/mouse/aj_series_vendor.md . Se usa como documentación, no como código incorporado.

## v0.1.2 — Decodificación y diagnóstico de conexión

- **Interfaces HID (todas)** (`--list`): inventario puntual de interfaces presentes mediante SetupAPI, HID y Configuration Manager. Muestra nombre, VID/PID, Usage Page, Usage, tamaños de reportes, instancia y ruta. Clasifica el bus de forma orientativa por la jerarquía PnP (Bluetooth/LE/USB/desconocido). No envía reportes a interfaces descubiertas. Puede haber dispositivos sin metadatos accesibles o canales Bluetooth GATT que no aparezcan como HID.
- **D3**: polling, debounce, Ripple Correction, Scroll Emulation, LOD, Straight Correction y tiempos de suspensión. Double click interval y retardo de vibración izquierdo/derecho se muestran en bruto porque sus unidades no se han confirmado.
- **D4**: ocho niveles, valor de las dos tablas LE16, RGB, nivel activo y cantidad de niveles no nulos. No confunde el byte 0x03 con el número de niveles habilitados, ni supone que las tablas sean X/Y. Colores parecen globales en las pruebas; los DPI y nivel activo dependen del perfil.
- **D0**: 16 registros de 4 bytes sin cabecera D0. Interpreta teclas de una a tres pulsaciones, volumen, DPI, Rapid-fire, deshabilitado y funciones de mouse conocidas. Las posiciones físicas no verificadas se indican como candidatas o desconocidas. Se solicitan dos respuestas consecutivas idénticas (máximo cuatro consultas); se descarta la firma F7 observada y el bloque vacío, se verifica el perfil con 85 antes de mostrar las asignaciones interpretadas. La consistencia no garantiza integridad total; no se habilita escritura D0.
- **85**: perfiles 1–8; índices 0–7. Confirmados físicamente 1, 2, 3 y 8. D3/85/D4 tienen sus campos de índice propios.
- Se preservan las únicas escrituras existentes: reloj y frecuencia. No se añaden escrituras D0/D4/perfiles ni comandos de firmware, imágenes, GIF o emparejamiento. No se cambia la tarea opcional ni se crean servicios o procesos residentes.

### Próximas pruebas de conexión (sin modificar ajustes)

1. Receptor USB conectado, mouse en 2.4G: cierra el software oficial y pulsa Interfaces HID (todas). Guarda el TXT como `24G.txt`.
2. Desconecta la base y el cable, conecta el mouse por Bluetooth, confirma que mueve el cursor. Repite y guarda `Bluetooth.txt`.
3. Desconecta Bluetooth y la base; conecta el mouse al PC con un cable USB de datos, en el modo cableado si existe. Repite y guarda `USB.txt`.

Los TXT contienen identificadores de otros dispositivos y posiblemente direcciones Bluetooth o números de serie. Antes de compartirlos, puedes ocultar esos datos, manteniendo VID/PID, Usage Page, Usage, tamaño de reportes y tipo de bus. No se necesita acceso administrativo para la prueba normal. Solo se identifican interfaces: la comunicación directa por Bluetooth/USB cableado todavía no está implementada ni validada.

Pruebas v0.1.2: compilación del núcleo y tests en Linux con GCC/CMake; se incluyen volcados de referencia, decodificación y reintentos D0. GitHub Actions compila y prueba el EXE MSVC x64. Sin mediciones de CPU/RAM ni prueba física de esta versión en este entorno.

## v0.1.5 — cambios experimentales
- Editor DPI: introducir X/Y (800/1200), o un valor para ambos. Conserva rango anterior, checksum y verificación.
- `--identity` (también con `--usb` o `--bluetooth`): consulta experimental 8F, identificador candidato de 32 bits LE y bloque bruto. No se ejecuta automáticamente.
- Bluetooth: respuesta 88 informa suspensión; eco vacío de 77 se rechaza. Un reporte de batería cero indistinguible del eco también se rechaza.
- Reset y reloj sin cambios. No se han habilitado escrituras de macros o TFT.
- Referencias de investigación: OpenMouse-Project/mouse-protocol, `src/drivers/gearhub/hid.ts`; Aiacos/ajazz-control-center, `docs/protocols/mouse/aj_series_opcode_table.md`. Implementación propia; no se incluyen archivos de esos repositorios.
- Pendientes: validar 8F y DPI X/Y en el AJ159 APEX; firmware y batería USB; macros 96/16 (fragmentación y checksum no confirmados); campos D3 adicionales; TFT separado. No se fija licencia del proyecto sin decisión del autor.

## v0.1.6 — mantenimiento y optimización

- Reset y referencias de fábrica separados en `src/FactoryReset.cpp`, sin cambios de secuencia.
- Checksum centralizado; mismas operaciones y bytes.
- Diagnósticos: historial de bloques binarios de 64 bytes en lugar de texto completo; una sola extracción por lectura.
- Bluetooth: un evento por sesión HID, reutilizado únicamente tras completar o cancelar la operación anterior; ecos vacíos descartados dentro del límite existente.
- Conversión de mensajes ASCII compartida en `include/Text.h`.
- No se habilitan nuevas escrituras experimentales ni se cambian los tiempos HID.
- Pruebas del núcleo en Linux; GUI, MSVC y hardware pendientes. No hay mediciones de RAM/CPU en Windows.


## v0.1.7 — detección automática y distribución

- `Automático` es la selección inicial. Se enumeran interfaces compatibles al abrir, al recuperar foco, al recibir eventos HID y antes de operar. `Actualizar` permite repetir la detección si el interruptor físico no genera un evento PnP. No hay sondeo periódico. Orden: USB cableado (D3 válido), 2.4 GHz (F7 y D3 válidos), Bluetooth (77). F7 puede reflejar estado almacenado; se exige una lectura D3 por receptor antes de elegirlo. La disponibilidad física se comprueba de nuevo mediante el protocolo al operar. No se escribe configuración para detectar. La selección manual sigue disponible para diagnóstico y para resolver transportes ambiguos. No se identifica de forma inequívoca el mismo mouse entre varios transportes: desconecta otros ratones compatibles antes de escribir.
- Controles deshabilitados según capacidades ya conocidas del proyecto: polling no editable por Bluetooth, límite USB 1000 Hz, batería USB no implementada, firmware por receptor no validado. No se afirma que reproduzca todas las restricciones del programa oficial. La base se detecta independientemente del transporte del mouse.
- La CLI selecciona automáticamente el transporte por defecto. `--receiver`, `--usb` y `--bluetooth` permiten fijarlo. `--sync-clock`, `--auto-clock`, `--list` y la gestión de tareas no necesitan detectar el mouse. La lectura de batería Bluetooth existente se conserva.
- Portable: extraer y ejecutar. No registra tareas automáticamente; si se desea, puede activarse manualmente el reloj desde la GUI. Desactivar la tarea antes de mover o borrar un portable que la haya registrado.
- Instalador: aplicación Win32 x64 con el mismo icono, incluye el EXE exacto de la compilación. Instala en `%LOCALAPPDATA%\AJ159APEXControl`, crea acceso directo y registro de desinstalación HKCU, registra la tarea de reloj para la cuenta actual, sin elevación por defecto. Cierra el configurador antes de actualizar o desinstalar; no se fuerza la terminación de operaciones HID. Si alguna etapa falla puede quedar una instalación parcial; repetir la instalación o desinstalación. La desinstalación desde Configuración usa una copia temporal del instalador, cuya limpieza al reiniciar es de mejor esfuerzo (puede requerir eliminación manual del archivo temporal). Se conservan otros archivos del usuario.
- La tarea existente usa `--auto-clock` directamente, sin consola, con inicio de sesión, reanudación y desbloqueo. En arranque en frío se ejecuta después del inicio de sesión de esa cuenta, no antes de iniciar sesión. No hay proceso residente tras completar la operación. Si la base no está conectada se mantienen los reintentos limitados de la versión previa. El instalador no elimina tareas del software oficial ni de otras cuentas.
- Se mantienen el reset, checksum, rutas de comunicación, icono y escrituras ya implementadas. No se habilitan macros, TFT ni otras escrituras todavía no verificadas.
- Pruebas en Windows pendientes: compilar ambos EXE, instalar/actualizar/desinstalar, verificar el contenido del recurso embebido, confirmar tarea de reloj al inicio/desbloqueo/reanudación, probar detección y cambios físicos de transporte (incluida base sola y mouse dormido), verificar que no se abren consolas ni quedan procesos. No se ha medido consumo en Windows.


## v0.1.8 — consolidación de capacidades

- USB cableado: sin batería, 125/250/500/1000 Hz. 2.4 GHz: batería y 125–8000 Hz. Bluetooth: batería, sin selector ni operaciones CLI de frecuencia. Las lecturas D3 de diagnóstico siguen disponibles como datos brutos; no se modifica el byte de frecuencia en otros editores. La lectura de batería Bluetooth existente no cambia.
- Se ocultan los controles incompatibles y se centraliza la matriz en el núcleo. Las operaciones no admitidas con transporte explícito se rechazan antes de abrir HID o enviar reportes.
- `Info. equipo` / `--device-info`: consulta identidad 8F y versión 80 (USB) o 77 (Bluetooth, candidata), informa errores por separado y conserva los volcados hexadecimales. La versión por receptor sigue pendiente. `ID1755_V302` es una referencia de la captura del software oficial, no un valor leído ni un resultado fijo. `--version` muestra la versión de la aplicación sin acceder al mouse.
- Se rechazan ecos exactos de D3 y respuestas de identidad/versión vacías o 0xFF. Se conserva la ruta y el checksum originales.
- Regresión de las cuatro capturas USB de frecuencia y dos asignaciones de botones de GearHub. No se añaden resets parciales: se conserva el reset global 02.
- Sin macros nuevas (pendientes de evaluación), GIF, escritura TFT, actualización de firmware ni selector de idioma. Español y ejecución silenciosa. Tarea de reloj existente, icono y protocolo de reset intactos.
- Pendiente de validar MSVC y pruebas físicas, incluyendo instalación, desinstalación, detección y reloj al inicio de sesión/desbloqueo. No se mide RAM/CPU en este entorno. Licencia de código abierto aún por definir; no se incluyen archivos de los repositorios externos.
