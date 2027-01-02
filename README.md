# AjazzControl

**Configurador independiente para el mouse AJAZZ AJ159 APEX.**

Windows 10/11 x64 · C++17 y Win32 nativo · Español · **v0.2.12 (candidata de revisión visual)**

Desarrollado por **Abel Elias Ledo Amachi (By Abel Ledo)** — **Spectrum Engineer Technologies**.

Permite leer y modificar la configuración del mouse mediante HID, sin instalar el software de AJAZZ ni controladores adicionales. Los ajustes se guardan en el dispositivo; la aplicación verifica las escrituras mediante relectura. No necesita permanecer abierta para que los ajustes aplicados sigan funcionando.

## v0.2.7 — estado de validación

Nuevo nombre AjazzControl, icono Crosshair, navegación de 20 px, Botones y Parámetros reorganizados y ajustes de Macros/TFT. Se mantienen 4 px entre encabezado y navegación, 6 px entre filas y fondo claro blanco. Los protocolos HID se conservan.

**Actualización desde AJ159APEXControl:** desinstala la versión anterior antes de instalar esta versión, o deshabilita su tarea de reloj si usabas el ejecutable portátil. La aplicación no registra una segunda tarea si encuentra la anterior habilitada. La carpeta antigua se conserva; no se migran automáticamente preferencias, macros ni diseños. La nueva carpeta es `%LOCALAPPDATA%\GDIEngineApps\AjazzControl`. Se conserva el identificador del mutex HID para evitar operaciones simultáneas con versiones antiguas.

Consulta `docs/AUDITORIA_V0.2.7.md` para el alcance y las pruebas pendientes en Windows.

## Características

| Función | USB | 2.4 GHz | Bluetooth LE |
|---|---|---|---|
| Detección automática | Sí | Sí | Sí |
| Lectura de batería | No | Sí | Sí |
| Frecuencia de sondeo configurable | 125–1000 Hz | 125–8000 Hz | No |
| Ocho perfiles y ocho niveles DPI | Sí | Sí | Sí |
| DPI independientes X/Y y colores RGB | Sí | Sí | Sí |
| Configuración general y asignación de botones | Sí | Sí | Sí |
| Restauración de fábrica | Sí | Sí | Sí |
| Identidad y versión de firmware (solo lectura) | Experimental | Identidad experimental | Experimental |

La tabla describe el alcance del código, no una certificación de todas las operaciones físicas. La batería puede reflejar la última respuesta válida. La frecuencia es el valor almacenado, no una medición de la tasa de sondeo real. En Bluetooth se oculta el selector de frecuencia; por USB se oculta la batería.

El reloj de la base TFT es independiente del transporte del mouse.

## Novedades de la v0.2.5

- Cinco apartados: Botones, DPI, Parámetros, Macros y TFT. Encabezado `Ajazz AJ159APEX`, sin barra inferior. Información de versión en Acerca de.
- Restauración global mediante icono rojo superior izquierdo de Botones, con confirmación. Diagnóstico disponible por CLI, no en una pestaña.
- Cuenta regresiva de 1 a 90 s en Botones → TFT, slider GDIEngine y aplicación explícita. No se escribe al arrastrar; la duración inicial del editor no es una lectura del dispositivo.
- Matriz DPI alineada; parámetros agrupados; archivos, respaldo y operaciones de macros/TFT en menús de acciones; reloj automático sin controles en TFT.
- Macros: asignación disponible por BLE; programación por BLE experimental, con doble lectura y verificación. El transporte se infiere del protocolo BLE existente; requiere ensayo físico. La grabación automática de desplazamientos X/Y queda descartada.
- Configuración durante la carga mediante el transporte disponible; no se incorpora un ajuste `chargingSwitch` de otros modelos. Sin suspensión profunda, colores de batería ni lectura de imágenes TFT.
- GDIEngine desde `main` enlazado estáticamente; feedback temporal mediante el motor, sin barra fija ni proceso residente.

Validación y límites: [auditoría v0.2.5](docs/AUDITORIA_V0.2.5.md).

## Novedades de la v0.2.4 (histórico)

- Macros: grabación local de teclado y cinco botones, retardo real o fijo, supresión de repetición automática, límite de espacio y liberaciones al finalizar. No se instala un hook global ni se graba fuera del área dedicada. Edición manual de F9 X/Y con signo; escritura y borrado físico experimental con confirmación y doble lectura. Los eventos F9 compactos ambiguos se rechazan.
- Biblioteca local: los diálogos `.ajm` y `.ajt` ofrecen carpetas `Macros` y `TFT` bajo `%LOCALAPPDATA%\GDIEngineApps\AjazzControl`. Se conservan formatos y se permite elegir otra ruta.
- TFT: selección interactiva de rectángulo, borde, recorte reescalado, texto, PNG del cuadro actual y GIF animado de paleta 256 colores; envío parcial estático A5/25 con confirmación explícita. No hay respaldo de imágenes desde la base.
- Perfiles: AJF1 para un perfil (D3/D4/D0, referencias de macro), AJB1 para ocho perfiles y veinte slots compartidos; copia e importación por USB o 2.4 GHz, conservando los campos no editables del destino y el último clic izquierdo. Seleccionar perfiles durante el respaldo es una escritura del perfil activo; se intenta restaurar el activo original. Las restauraciones son secuenciales, no atómicas. No se restaura ciegamente un bloque completo ni se reintenta tras errores.
- Ahorro energético D3[12].4: control experimental con confirmación y verificación de bit; el efecto físico sigue pendiente.
- Se mantiene GDIEngine desde `main`, enlace estático y runtime `/MT`. No se redistribuye el JS original ni se añade Electron.

El ZIP de fuentes no contiene binarios Windows compilados. El núcleo C++ y las dos suites CTest pasan en Linux; MSVC, la interfaz y todas las operaciones nuevas sobre el hardware requieren comprobación. Véase [auditoría de v0.2.4](docs/AUDITORIA_V0.2.4.md).

## Novedades de la v0.2.3 (histórico)

- Edición compacta de los seis apartados, una sola línea de estado y sin cuadros de resultados interactivos.
- Lectura automática de macros al seleccionar slot; la relectura verificada se reutiliza como nueva referencia. Actualizar recarga el editor actual.
- Las operaciones habituales se aplican con su botón directo, sin confirmación adicional. Se conserva la confirmación del reset global, del borrado de imágenes de la base y de descartar un diseño TFT al crear otro.
- Cambiar perfil o transporte, actualizar y cambiar de slot macro descartan los borradores no aplicados correspondientes. Guarda antes de cambiar.
- La vista Sistema ofrece información, diagnóstico completo, exportación TXT y reset de fábrica; las consultas individuales siguen disponibles en CLI. Se retira la comparación gráfica de capturas y la auditoría opcional de macros durante el reset (su efecto físico sobre macros sigue sin determinarse).
- Se mantiene fuera de la distribución `include/NativeUi.h` y `src/NativeUi.cpp`; ya no estaban en el ZIP completo de v0.2.2, pero pueden quedar en instalaciones actualizadas por superposición. Los tests de regresión y las notas técnicas se conservan fuera del ejecutable.
- No se cambia el motor GDIEngine ni el formato de paquetes HID. Compilación MSVC y verificación visual en Windows pendientes.

## Novedades de la v0.2.2 (histórico)

- Botones: matriz GDIGrid, dibujo vectorial con siete puntos seleccionables, categorías de acciones, combinación de teclado y HEX avanzado. Sin selector redundante de tecla ni lectura manual.
- Macros: matriz GDIGrid y edición individual de eventos; copia y pegado textual, importación y exportación AJM.
- Confirmaciones con GDIDialog, controles de cuenta regresiva, estados, diagnóstico e instalador con GDIEngine.
- Enlace estático desde main, sin modificar el motor ni el núcleo HID. Eliminados `include/NativeUi.h` y `src/NativeUi.cpp`.
- Los selectores de archivos, UAC y avisos sin ventana propietaria siguen siendo del sistema. Win32 se conserva como plataforma; GDI+ decodifica imágenes y el lienzo copia píxeles mediante GDI. Los recursos RC sirven de plantilla de distribución.
- Pruebas portátiles superadas: 2 suites de la aplicación y 28 del motor. Pendiente compilación MSVC y validación visual/física; no es una certificación de migración al 100 % en ejecución.
- Para actualizar con un ZIP superpuesto, eliminar explícitamente los dos archivos obsoletos. Ver [registro de migración](docs/MIGRACION_GDIENGINE_v0.2.2.md).

## Novedades de la v0.2.0 (histórico)

- Diseño A: seis apartados superiores, encabezado de GDIEngine, temas claro/oscuro, transporte y perfil visibles.
- Editores de botones, DPI, parámetros, macros y TFT embebidos en la ventana; desplazamiento para conservar todos los controles de v0.1.24. No es todavía un rediseño píxel a píxel de las páginas.
- `GDIEngine.lib` se compila desde `spectrum95654/GDIEngine`, rama `main`, y se enlaza estáticamente; no se distribuye una DLL del motor. Los módulos de Studio y las pruebas de desarrollo no se incluyen en el binario.
- Tema guardado en `%LOCALAPPDATA%\GDIEngineApps\AjazzControl\settings.ini`. El núcleo HID, macros, reset y TFT de v0.1.24 no cambia.
- Quedan por validar MSVC/Windows, disposición a 100 % DPI, transporte físico y consumo. Las listas, cuadros multilínea, captura de atajos, diálogos de archivo y el instalador aún usan elementos Win32.

## Novedades de la v0.1.24

- Restauración individual de los siete controles físicos del perfil activo, con protección del último clic izquierdo y verificación D0.
- Restauración exclusiva de los ocho DPI X/Y del perfil activo y selección del segundo nivel (800 DPI). Conserva colores y cabecera D4, igual que el comportamiento del botón oficial respecto a los colores.
- Restauración de parámetros D3 conocidos: debounce, intervalo doble clic, emulación rueda/botón, Ripple, LOD, Straight y suspensión. Conserva frecuencia, perfil y campos desconocidos; no cambia DPI, asignaciones ni macros. Es una función propia, no un reset parcial del firmware.
- Borrado TFT físico experimental: comando AC de la base, igual al botón Clear Screen oficial, con preconsulta AD, confirmación AA AA 55 55, espera de 55 s y sin reintentos automáticos. El alcance real del borrado del chip todavía debe comprobarse. No hay recuperación de imágenes desde el dispositivo.
- Editor TFT: nuevo lienzo local, pincel izquierdo, borrador derecho, selector de color, limpiar lienzo, deshacer/rehacer hasta 20 cambios del fotograma actual. No se escribe en HID al dibujar. La historia se reinicia al cambiar de fotograma o diseño.
- Auditoría opcional de macros antes y después del reset global por USB/2.4 GHz. No se escribe en los slots de macros durante la auditoría. El resultado depende del hardware; si la lectura previa falla, se cancela antes del reset. BLE aún no admite lectura macro.
- Limpieza del borrador de macros local, sin borrar el slot físico.
- Pruebas simuladas de los resets parciales en los tres transportes y del borrado TFT. MSVC y hardware pendientes. La administración avanzada de perfiles, grabación de macros y migración GDIEngine no se completaron en esta versión.

## Novedades de la v0.1.23 (histórico)

- Protección dinámica del clic izquierdo por perfil, comprobada contra D0 actual antes de escribir, incluso en los atajos CLI. Los siete controles son editables; la rueda no cuenta como botón pulsable de respaldo.
- Se rechazan macros mientras se pulsa en las dos direcciones de rueda, como en el software oficial.
- La compilación MSVC y la validación física de estos cambios siguen pendientes.

## Novedades de la v0.1.22 (histórico)

- D3: intervalo doble clic y botón como rueda (1–255). Bluetooth conserva el código de frecuencia no configurable aunque sea desconocido; USB y receptor mantienen sus validaciones.
- Botones: nueve acciones adicionales, matriz en lista de los siete controles, tres selectores HID, captura de atajos Win32 (Ctrl/Alt/Shift + tecla admitida), edición de rapid-fire. Mantiene clic izquierdo protegido.
- TFT: hasta 194 cuadros según el descriptor; navegación, reproducción/pausa, añadir, duplicar, quitar, reordenar, girar y espejo. Archivos locales `.ajt` contienen cuadros RGB888 y retardo, no firmware.
- Macros: lista de eventos, añadir/quitar/reordenar, guardar/abrir archivos `.ajm` de 256 bytes. Escritura sigue siendo experimental, USB/2.4 GHz y con relectura. No se borra un slot vacío ni se introducen eventos no identificados.
- Parámetros: exportar/importar borrador D3 en `.ajp`, sin cambiar el perfil de destino ni escribir hasta Aplicar cambios. No es un respaldo completo de DPI, botones o macros.
- Migración GDIEngine, grabación de macros, movimientos de ratón y respaldo completo de perfiles aún pendientes. Compilación MSVC y pruebas físicas pendientes.

## Novedades de la v0.1.21

- Siete controles físicos visibles, seis editables; clic izquierdo protegido. Rueda arriba/abajo en slots 14/15, con acciones originales disponibles. Confirmación experimental antes de escribir la rueda.
- Mapeo contrastado con la matriz oficial APEX y la captura D0 de fábrica. Pruebas simuladas, sin validación física.

## Novedades de la v0.1.20 (histórico)

- Suspensión editable con teclado en segundos: 0, 20 o múltiplos de 60 hasta 3600. Los valores existentes desconocidos se conservan si no se modifican. La validación del borrador no realiza I/O.
- Personalizar TFT: importación BMP/JPEG/PNG/GIF mediante GDI+ de Windows, ajuste proporcional a 128 × 128, vista previa GDI y cinco capas para imagen estática. GIF con intervalo uniforme editable (1–255 ms), máximo calculado de 194 fotogramas (pendiente de validar físicamente), capa 1. Transferencia experimental A5/25 con confirmación, un único hilo temporal y exclusión HID. No existe lectura de respaldo de imágenes; comprobar físicamente el resultado.
- Macros internas: 20 slots declarados, editor textual de códigos HID, pulsación/liberación y retardo; lectura doble y escritura con relectura experimental por USB/2.4 GHz. Movimientos y otros eventos desconocidos se preservan sin editar; no se escribe una macro vacía. Asignación desde Editar botones, con tres modos de repetición.
- Cuenta regresiva 1–99 s y asignación a botón, experimental sin relectura. BLE no habilitado para estas nuevas funciones.
- Nuevas acciones multimedia, navegador y aplicaciones. Se conserva la protección del clic izquierdo y el método de escritura D0 anterior.
- Sin cambios en firmware, automatización de reloj, instalador ni workflow. No se integró GDIEngine en esta revisión; el decodificador usa una biblioteca del sistema, no una dependencia redistribuible externa.

Consulta [AUDITORIA_V0.1.20.md](docs/AUDITORIA_V0.1.20.md) para evidencia, límites y pruebas. Esta versión no está validada físicamente ni compilada con MSVC en el entorno de desarrollo.

## Novedades de la v0.1.19 (histórico)

- Contraste de la ingeniería inversa existente con los descriptores AJ159 APEX del configurador oficial 2.1.94.
- DPI 50–42000 en pasos de 50; ocho niveles y ejes independientes conservados.
- Suspensión normal Bluetooth/2.4 GHz: desactivada, 20 segundos (observado) y 1–60 minutos.
- Botón Información TFT y comando `--tft-info`: consulta AD directa a la base, incluso sin mouse conectado. Versiones TFT/flash en formato entero bruto.
- Diagnóstico D3 ampliado con campos recuperados; no habilita escrituras sobre funciones no confirmadas para este modelo.
- Módulo `TftImage` de construcción y transferencia de paquetes RGB565, con editor desde v0.1.20; el usuario confirmó funcionamiento general de TFT en v0.1.24.
- Sin actualización de firmware, borrado de flash, servicios adicionales ni cambios en la automatización del reloj o el flujo de compilación.

Los límites nuevos y la consulta AD están pendientes de pruebas físicas. Consulta [AUDITORIA_AJAZZ_2.1.94.md](docs/AUDITORIA_AJAZZ_2.1.94.md).

Consulta [CHANGELOG.md](CHANGELOG.md) para el historial completo.

## Instalación y primer uso

Los binarios se generan mediante GitHub Actions y se publican en la sección **Releases** del repositorio. El archivo de fuentes no contiene ejecutables precompilados.

| Paquete | Uso |
|---|---|
| `AjazzControl_v0.2.4_Portable_x64.zip` | Extraer y ejecutar `AjazzControl.exe`. No registra tareas por defecto. |
| `AjazzControl_v0.2.4_Setup_x64.exe` | Instalar, actualizar o desinstalar en Archivos de programa. Habilita la tarea de sincronización para la cuenta del escritorio. |
| `SHA256SUMS.txt` | Verificar la integridad de los paquetes. |

El instalador nativo utiliza `%ProgramFiles%\AjazzControl` (normalmente `C:\Program Files\AjazzControl`). Crea el acceso directo del menú Inicio común y, opcionalmente, el del escritorio público; registra la desinstalación para el equipo y muestra el progreso y el registro de operaciones. Solo el instalador y el desinstalador requieren elevación UAC; el configurador y la tarea de reloj se ejecutan con permisos normales.

La tarea automática corresponde a la cuenta del escritorio que realizó la primera instalación; una actualización conserva esa cuenta. Las demás cuentas pueden habilitar su propia tarea desde la aplicación y deben desactivarla antes de desinstalar. Al actualizar o desinstalar, el instalador pide a la aplicación que se cierre (los cambios sin aplicar se pierden); si está ocupada o el reloj se está sincronizando, se detiene sin forzar operaciones HID. Al desinstalar desde la copia instalada, se usa un auxiliar en una carpeta protegida de Archivos de programa; su limpieza se programa para el siguiente reinicio. No se migra la instalación anterior de AppData: desinstálala primero si todavía existe.

1. Cierra GearHub, el configurador de AJAZZ y cualquier otra herramienta que acceda al mouse.
2. Abre la aplicación y deja el transporte en **Automático**. Si el mouse está suspendido o cambiaste su interruptor, muévelo y pulsa **Actualizar**.
3. Usa el panel de configuración. Pulsa **Diagnóstico y pruebas…** para desplegar las herramientas avanzadas y la selección manual a la derecha; vuelve a pulsar para ocultarlas.
4. Abre el editor correspondiente: los valores se leen automáticamente. Modifica los ajustes y pulsa **Aplicar cambio** o **Aplicar cambios**.
5. La escritura se verifica mediante relectura y solicita confirmación cuando corresponde. En Botones, la tabla D0 se carga automáticamente y se actualiza tras cada escritura verificada. Seleccionar otra tecla usa la tabla local, sin lecturas adicionales. Si falla una verificación, pulsa Actualizar arriba (recarga la página de Botones y descarta su edición pendiente) antes de reintentar.

La detección automática utiliza eventos de Windows y verificaciones puntuales (prioridad USB, 2.4 GHz, Bluetooth). Si hay varias interfaces del mismo transporte, se rechaza la selección automática; desconecta otros dispositivos compatibles o utiliza la selección manual si es inequívoca. La presencia de la base no garantiza que el mouse esté conectado por 2.4 GHz.

## Configuración

### Frecuencia de sondeo

La frecuencia almacenada se selecciona automáticamente al abrir la aplicación o actualizar la detección. Elige un valor compatible y pulsa **Aplicar**; la selección por sí sola no escribe. Si la lectura es inválida, no se muestra un valor inventado. USB admite 125, 250, 500 y 1000 Hz. El receptor admite además 2000, 4000 y 8000 Hz. Bluetooth no permite cambiarla.

### DPI y colores

La tabla presenta los ocho niveles simultáneamente. Modifica directamente los campos numéricos DPI X y DPI Y de cada fila; no existe un formulario de edición separado. El descriptor oficial APEX declara 50–42000 DPI, en pasos de 50. Los nuevos extremos aún requieren validación física. Un valor existente fuera del rango se conserva si no cambia.

- **Habilitado**: marca o desmarca la casilla. Un nivel deshabilitado se escribe como `0/0`. Los valores pendientes se mantienen al volver a marcar la casilla antes de aplicar; si el nivel ya estaba deshabilitado en el dispositivo, introduce valores no nulos.
- **Activo**: marca exactamente un nivel habilitado. Si deshabilitas el activo, elige otro antes de aplicar. No se permite guardar una tabla sin un nivel activo válido.
- **Color RGB**: se muestra el código hexadecimal en un botón por fila; púlsalo para abrir el selector de colores de GDIEngine. No hay un campo de texto RGB editable. Los colores pueden afectar a otros perfiles.
- **Aplicar cambios**: valida todas las filas, compara el bloque D4 actual con la lectura inicial, realiza una sola escritura `54` cuando hay diferencias y verifica mediante relectura. Se conservan los demás bytes. Las casillas y el selector de colores no escriben por sí solos.
- **Leer dispositivo** descarta las ediciones no guardadas y carga la tabla real. Cerrar sin aplicar tampoco escribe. Un error de comunicación requiere una nueva lectura antes de escribir.
- Desde la v0.1.9 se permite ampliar el campo de tabla D4 de `06` a `08` al habilitar el nivel 7 u 8. La regla está probada con datos simulados; falta confirmar físicamente esta transición tras un reset.

### General / perfiles

Los ajustes se leen al abrir y se muestran juntos. Debounce y Scroll Emulation usan deslizadores, los perfiles y LOD usan listas; suspensión usa campos numéricos en segundos y las correcciones usan casillas. Pulsa **Aplicar cambios** para validar y escribir conjuntamente los campos modificados; no se escribe al mover los controles. Los valores existentes fuera de los rangos de prueba se conservan si no se modifican.

| Ajuste | Valores del editor |
|---|---|
| Perfil activo | 1–8 |
| Debounce | 1–10 ms |
| Scroll Emulation | 1–255 ms |
| Ripple Correction | 0/1 |
| LOD | 0 = 0,7 mm; 1 = 1 mm; 2 = 2 mm |
| Straight Correction | 0/1 |
| Suspensión Bluetooth | 0, 20 s, 1–60 min |
| Suspensión 2.4 GHz | 0, 20 s, 1–60 min |

Se mantienen los límites anteriores de los demás ajustes; la ampliación de suspensión se basa en el descriptor oficial. El intervalo de doble clic y el retardo de vibración se muestran como valores brutos en el diagnóstico, no se editan.

### Editar botones

Permite editar los siete controles físicos mediante funciones conocidas, teclado, multimedia, DPI y pulsación repetida (Rapid-fire). Debe quedar al menos un botón pulsable (slots 0–4) con clic izquierdo; para trasladarlo, asignarlo primero a otro botón y verificar la escritura. Los registros no identificados están protegidos. La rueda no admite macros mientras se pulsa. Incluye macros internas experimentales por USB y 2.4 GHz. Se pueden introducir cuatro bytes HEX de formatos conocidos; se rechazan las asignaciones no autorizadas.

### Restaurar configuración de fábrica

Solicita una confirmación explícita, ya que elimina los ajustes personalizados. Utiliza el comando `02`, no los resets parciales de GearHub. Restaura los ajustes del mouse y verifica D3 y los ocho perfiles D4/D0. El reset global usa las referencias de fábrica solo para comparar. Los resets parciales nuevos se construyen sobre una lectura vigente y restauran solo los campos conocidos. En las pruebas anteriores se conservaron los datos de la pantalla de la base. No se escriben imágenes ni firmware.

**Precaución:** el programa conserva los bytes desconocidos y evita escrituras redundantes. Si falla una verificación posterior, el cambio podría haberse aplicado. Vuelve a leer antes de reintentar; no hay reversión ni reintento automático de la escritura.

## Reloj de la base TFT

| Evento | Portable | Instalable |
|---|---|---|
| Abrir la interfaz | Sí, un intento | Sí, un intento |
| Inicio de sesión, desbloqueo y reanudación (suspensión/hibernación) | Registro automático al abrir la GUI | Sí, para la cuenta registrada por el instalador |

La tarea ejecuta directamente `AjazzControl.exe --auto-clock` sin CMD ni PowerShell. Utiliza los disparadores de inicio de sesión, desbloqueo y eventos de reanudación, con un retraso de 10 segundos y hasta 12 intentos separados por 5 segundos si falla el envío (límite de tarea: 2 minutos). En un arranque en frío se ejecuta **después de iniciar sesión**, no antes.

La base debe estar conectada, aunque el mouse puede estar apagado. El envío usa la hora local de Windows; no hay lectura de confirmación del reloj. Al cerrar la interfaz finaliza su proceso. La tarea invoca el mismo ejecutable temporalmente y termina al finalizar. No se añade un servicio ni un proceso residente.

La GUI registra la tarea si no existe una tarea propia válida y habilitada. Antes de mover o borrar un portable con tarea activa, usa `--disable-clock-task` desde la CLI. Al volver a abrir la GUI se registra automáticamente si hace falta. Si existe otra tarea de AJAZZ, desactívala para evitar duplicaciones; la aplicación no elimina tareas ajenas.

## Consola y diagnóstico

El ejecutable usa el subsistema gráfico de Windows. En CMD, `start /wait` permite esperar su finalización:

```cmd
start /wait "" AjazzControl.exe --version
start /wait "" AjazzControl.exe --help
start /wait "" AjazzControl.exe --diagnostic-all
start /wait "" AjazzControl.exe --usb --get-dpi
start /wait "" AjazzControl.exe --bluetooth --status
start /wait "" AjazzControl.exe --receiver --get-rate
start /wait "" AjazzControl.exe --usb --device-info
start /wait "" AjazzControl.exe --sync-clock
```

La selección automática es la predeterminada. Los argumentos `--usb`, `--receiver` y `--bluetooth` fijan el transporte. `--device-info` reúne el estado de batería (si está disponible), la identidad y el firmware candidato; `ID1755_V302` es una referencia observada en el software oficial, no una identificación fija del dispositivo conectado. La versión por receptor está pendiente de validación. Para las escrituras, se recomienda utilizar los editores de la interfaz.

El panel de diagnóstico enumera interfaces HID, permite leer bloques, comparar capturas del mismo tipo y guardar el resultado visible como TXT en UTF-8. No captura movimientos del mouse. El mutex de sesión evita operaciones simultáneas de esta aplicación, pero no coordina otros configuradores.

## Compilar

Requisitos: Visual Studio 2022 / Build Tools con MSVC, Windows SDK y CMake 3.21 o superior. Solo Windows x64 (AMD64), runtime C++ estático.

```cmd
git clone --branch main --single-branch https://github.com/spectrum95654/GDIEngine.git external/GDIEngine
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Para usar un checkout local del motor, configura con `-DGDI_ENGINE_SOURCE_DIR="D:/ruta/GDIEngine"`. GitHub Actions obtiene `main` y registra el SHA exacto en `gdiengine-commit.txt` del paquete portable. Si el repositorio del motor es privado, crea el secreto de Actions `GDIENGINE_TOKEN` con permiso de lectura de Contents sobre GDIEngine. No guardes el token en el código.

El ejecutable y el instalador se generan en `build/Release/`. El instalador integra el ejecutable de esa configuración. En GitHub, **Actions → Build AjazzControl x64 → Run workflow** genera un artefacto con los dos paquetes y sus hashes si pasan la compilación y las pruebas.

### Publicar una release

Sube todos los archivos de la versión a la rama predeterminada (`main` o `master`). GitHub Actions compila, ejecuta las pruebas y publica automáticamente la versión indicada en CMake en **Releases** si aún no existe. También puedes publicar mediante un tag `vX.Y.Z` coincidente o desde **Actions → Build AjazzControl x64 → Run workflow**, seleccionando la rama predeterminada y activando `publish_release`.

La publicación automática es una release normal; en la ejecución manual puedes marcar `prerelease` si prefieres una versión preliminar. Se incluyen el ZIP portable, el instalador x64 y `SHA256SUMS.txt`. El resumen del job de publicación contiene su enlace. Los pull requests solo compilan y generan artefactos.

No se reemplazan releases existentes ni se mueven tags. Si ya existe un borrador o faltan archivos en una release publicada, el job informa del problema para que se revise manualmente. Para publicar una versión nueva, incrementa la versión en CMake. El job de publicación utiliza `GITHUB_TOKEN` con `contents: write`; no necesita un token personal si las políticas del repositorio permiten la operación.

La versión de compilación está definida en `project(... VERSION ...)` de `CMakeLists.txt`. CMake genera `Version.h` y `version.txt`; el workflow lee este último. Los nombres del artefacto y de los paquetes no necesitan cambiarse manualmente en el YAML cada vez que aumenta la versión. README y CHANGELOG se actualizan al preparar cada versión.

Para ejecutar las pruebas del núcleo sin Windows ni mouse:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Organización

```text
src/
  app/
    automation/   Tareas programadas mediante COM
    commands/     Comandos y diagnóstico
    window/       Ventana principal (layout/, status/)
  core/
    backup/       Respaldos de perfiles
    decode/       Interpretación de respuestas
    macro/        Codificación de macros
    protocol/     Protocolo (packets/, writes/, read/, apply/, device/)
    reset/        Restauración de fábrica
    tft/          Codificación y envío TFT
  device/         Selección de transporte
    hid/          Comunicación y enumeración HID
  ui/
    common/       Utilidades de diálogo compartidas
    page/         Tema, controles y disposición de las páginas
    settings/     Editores (buttons/, dpi/, general/, profiles/)
    tft/          Editor TFT (canvas/, files/, text/, thumbnails/, toolbar/)
    macro/        Editor de macros (grid/, record/, text/)
include/          Cabeceras públicas (app, core, device, ui)
res/              Recursos, icono e información de versión
cmake/            Version.h.in
installer/        Instalación y desinstalación para el equipo
tests/            Pruebas del núcleo y del modelo de asignaciones
docs/             Protocolo, auditorías y notas de migración
.github/          Compilación, empaquetado y publicación x64
```

Detalles técnicos: [docs/PROTOCOLO.md](docs/PROTOCOLO.md).

## Alcance y validación

Sin .NET, Qt, Electron, WebView, telemetría ni procesos residentes obligatorios. Se incluyen carga de GIF/imágenes y resets parciales experimentales; no se incluye actualización de firmware ni selector de idioma. Las operaciones HID síncronas pueden bloquear temporalmente la interfaz. No se han medido aún RAM, CPU ni latencia real en Windows.

La v0.1.19 supera las pruebas de regresión del núcleo en Linux, incluidas las nuevas pruebas DPI, suspensión, consulta AD simulada y codificación TFT. Queda pendiente comprobar físicamente los límites ampliados y AD. Quedan pendientes la compilación MSVC completa, la validación física de la expansión DPI 7/8, el instalador/desinstalador (incluido el recurso integrado), la detección y sincronización en Windows, la cabecera de batería, DPI y LOD, el panel plegable de diagnóstico, el selector de colores, la distribución y los estilos visuales de los editores, las esquinas DWM y el escalado de la interfaz, las escrituras agrupadas de D3 y D4 y la medición de recursos. No se considera una versión estable hasta completar esas pruebas.

## Autoría y licencia

**By Abel Ledo** — Abel Elias Ledo Amachi · Spectrum Engineer Technologies. Los créditos están integrados en la aplicación y en los recursos de versión.

Proyecto independiente con intención de distribución de código abierto. La licencia definitiva está pendiente de elección por el autor; este README no otorga permisos adicionales. No es un producto oficial de AJAZZ.

Referencias de investigación: [OpenMouse / mouse-protocol](https://github.com/OpenMouse-Project/mouse-protocol), [AJAZZ Control Center](https://github.com/Aiacos/ajazz-control-center) y capturas propias de GearHub. No se distribuyen archivos de código de esos repositorios en este paquete.
