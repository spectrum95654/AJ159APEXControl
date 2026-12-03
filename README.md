# AJ159APEXControl v0.1.1 — AJAZZ AJ159 APEX

Utilidad experimental nativa para Windows 10/11 x64 (AMD64). C++17, Win32, HID y Task Scheduler COM. Sin .NET, Electron, WebView2, PowerShell en ejecución, controlador propio ni servicio adicional. El runtime C++ se enlaza estáticamente (/MT en Release). Solo se utilizan las DLL del sistema.

## Obtener el ejecutable

Sube el contenido de este proyecto a un repositorio GitHub (puede ser privado). En **Actions → Build AJ159APEXControl x64 → Run workflow**, ejecuta el workflow en `main`. Si compila y pasan las pruebas, descarga el artifact `AJ159APEXControl-v0.1.1-x64`: contiene el EXE, README y SHA256SUMS. No se publica automáticamente código ni una release pública. Alternativamente, desde Visual Studio Build Tools con MSVC y Windows SDK:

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

Para desinstalar, pulsa **Desactivar reloj auto.** y cierra la ventana. Elimina el EXE y su carpeta si está vacía. No hay instalador separado en esta primera versión. Si Windows impide registrar la tarea, no eleves por defecto: comprueba permisos de la cuenta y el mensaje de error.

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

`--auto-clock` está destinado a la tarea: no abre ventanas ni imprime texto, y devuelve código 0 o 1. `--status` y `--diagnostic` muestran datos hexadecimales; se interpreta la batería solo cuando el estado cumple las condiciones observadas y se muestran debounce y Scroll Emulation de D3. Los informes brutos excluyen el Report ID (posición inicial de Windows). La enumeración muestra solo interfaces del VID/PID conocido accesibles. No se abre un canal de lectura de movimiento del mouse ni se registran eventos de entrada. Un mutex temporal evita que dos operaciones AJ159APEXControl de la misma sesión se solapen; no sustituye cerrar otros configuradores ni garantiza exclusión entre distintas sesiones de Windows.

## Protocolo y límites

Portado de los archivos aportados `AJAZZ_Cambiar_Hz (1).zip` y `AJAZZ_Hora_Automatica.zip`. Report ID cero; paquetes de 65 bytes. Reloj 28/D7 y campos de fecha local, lectura F7/F6/FE/D3/FC; escritura 53 con checksum de cabecera `255 - (sum(bytes[0..6]) & 255)` y frecuencia en byte 9 del bloque de 64 bytes. El cambio valida todos los bytes de datos 8–63 salvo el 9. Los diagnósticos usan los comandos de consulta/ruteo ya conocidos, sin comandos de modificación de ajustes. No implementa escritura de firmware, memoria de imágenes, GIF, emparejamiento, reset, ni comandos arbitrarios. DPI se muestra como hipótesis solo cuando la respuesta tiene opcode D4; botones y perfil son experimentales. No interpreta datos DPI residuales de F7. No escribe debounce, Scroll Emulation, DPI ni otros ajustes nuevos. 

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

Las pruebas del núcleo C++ se ejecutaron satisfactoriamente con GCC en Linux. Se verificaron reloj, siete códigos de frecuencia, checksum, preservación, secuencia de lectura, no escritura si ya está configurado, rechazo de respuestas incorrectas y límite de reintentos. Quedan pendientes la compilación MSVC, pruebas de interfaz Win32, registro real de tarea y pruebas con AJ159 APEX físico. No se ha medido el consumo en Windows.

Referencias API: https://learn.microsoft.com/windows-hardware/drivers/ddi/hidsdi/nf-hidsdi-hidd_setfeature y https://learn.microsoft.com/windows/win32/taskschd/task-scheduler-schema

## Cambio de nombre

El nombre definitivo del proyecto y del EXE es `AJ159APEXControl`. Si llegaste a registrar una tarea con la compilación anterior, desactívala desde aquella versión antes de activar la nueva, para evitar tareas duplicadas.

## v0.1.1 — Inspector ampliado

- `--get-d3`: frecuencia, debounce (byte 10), Scroll Emulation (byte 15) y perfil bruto.
- `--status`: batería (byte 2 de F7) si cumple la cabecera de estado observada; el dato puede ser la última respuesta almacenada, no garantiza una muestra instantánea. Base accesible y mouse disponible son estados distintos.
- `--get-dpi`, `--get-buttons`, `--get-profile`: pruebas de lectura D4, D0, 85. D4 y D0 usan el índice de perfil del D3. El encabezado sigue el checksum de cabecera de D3 y el mismo ruteo F6/FE/F7/FC; es una hipótesis aún no probada en hardware. Se muestran los 64 bytes, incluyendo respuestas con opcode inesperado, sin interpretarlas en ese caso.
- `--diagnostic-all`: F7, D3 y, si D3 responde, D4, D0, 85. Un error de bloque no elimina las demás lecturas.
- Comparar anterior: diferencias byte a byte entre las dos últimas capturas del mismo tipo en esta sesión. Guardar TXT: exporta el texto visible. No se guarda automáticamente ningún archivo.
- Referencia externa de opcodes y posiciones candidatas: https://github.com/Aiacos/ajazz-control-center/blob/develop/docs/protocols/mouse/aj_series_vendor.md . Se usa como documentación, no como código incorporado.

Primera prueba: conserva el DPI 1 en 450, cierra el software oficial, pulsa DPI (D4) y copia el resultado completo. Si responde, cambia solo a 400 en el software oficial, ciérralo y repite la misma lectura. No se implementan escrituras nuevas.
