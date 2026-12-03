# AJ159APEXControl

**Configurador independiente para el mouse AJAZZ AJ159 APEX.**

Windows 10/11 x64 · C++17 y Win32 nativo · Español · **v0.1.13 (experimental)**

Desarrollado por **Abel Elias Ledo Amachi (By Abel Ledo)** — **Spectrum Engineer Technologies**.

Permite leer y modificar la configuración del mouse mediante HID, sin instalar el software de AJAZZ ni controladores adicionales. Los ajustes se guardan en el dispositivo; la aplicación verifica las escrituras mediante relectura. No necesita permanecer abierta para que los ajustes aplicados sigan funcionando.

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

## Novedades de la v0.1.13

- La frecuencia se carga al detectar el mouse, reutilizando D3 en modo automático. Se elimina el botón «Leer» de la ventana principal.
- El editor DPI muestra los ocho niveles, sus valores X/Y, el color RGB y su estado. Se carga al abrirse y actualiza la tabla con la relectura verificada de cada cambio.
- El editor general muestra los ocho ajustes simultáneamente, con listas desplegables, deslizadores y casillas nativas. Los cambios se aplican en un único bloque D3, previa confirmación.
- Los editores se cargan al abrirse. No se escriben ajustes al seleccionar una opción o mover un control.
- Se mantienen el selector RGB, la batería junto a la versión, el icono, los créditos y la sincronización automática. No se añaden temporizadores ni procesos residentes.
- `build.yml` no cambia; la versión procede de CMake.

Consulta [CHANGELOG.md](CHANGELOG.md) para el historial completo.

## Instalación y primer uso

Los binarios se generan mediante GitHub Actions. El archivo de fuentes no contiene ejecutables precompilados.

| Paquete | Uso |
|---|---|
| `AJ159APEXControl_v0.1.13_Portable_x64.zip` | Extraer y ejecutar `AJ159APEXControl.exe`. No registra tareas por defecto. |
| `AJ159APEXControl_v0.1.13_Setup_x64.exe` | Instalar, actualizar o desinstalar para la cuenta actual. Habilita la tarea de sincronización del reloj. |
| `SHA256SUMS.txt` | Verificar la integridad de los paquetes. |

El instalador nativo utiliza `%LOCALAPPDATA%\AJ159APEXControl`, crea un acceso directo en el menú Inicio y registra la desinstalación en Windows. No requiere elevación por defecto. Cierra la aplicación antes de actualizar o desinstalar; no se fuerza la interrupción de operaciones HID. Si no se puede programar el borrado de la copia temporal del desinstalador, se muestra su ruta para eliminarla manualmente.

1. Cierra GearHub, el configurador de AJAZZ y cualquier otra herramienta que acceda al mouse.
2. Abre la aplicación y deja el transporte en **Automático**. Si el mouse está suspendido o cambiaste su interruptor, muévelo y pulsa **Actualizar**.
3. Usa el panel de configuración de la izquierda. El panel de diagnóstico y selección manual está a la derecha.
4. Abre el editor correspondiente: los valores se leen automáticamente. Modifica los ajustes y pulsa **Aplicar cambio** o **Aplicar cambios**.
5. Confirma la escritura. DPI y General conservan la relectura verificada; en Botones, vuelve a leer antes de otra escritura. Si falla una verificación, actualiza antes de reintentar.

La detección automática utiliza eventos de Windows y verificaciones puntuales (prioridad USB, 2.4 GHz, Bluetooth). Si hay varias interfaces del mismo transporte, se rechaza la selección automática; desconecta otros dispositivos compatibles o utiliza la selección manual si es inequívoca. La presencia de la base no garantiza que el mouse esté conectado por 2.4 GHz.

## Configuración

### Frecuencia de sondeo

La frecuencia almacenada se selecciona automáticamente al abrir la aplicación o actualizar la detección. Elige un valor compatible y pulsa **Aplicar**; la selección por sí sola no escribe. Si la lectura es inválida, no se muestra un valor inventado. USB admite 125, 250, 500 y 1000 Hz. El receptor admite además 2000, 4000 y 8000 Hz. Bluetooth no permite cambiarla.

### DPI y colores

El editor muestra los niveles 1–8 simultáneamente. Selecciona una fila para modificar sus valores o su color. La tabla se actualiza tras verificar cada cambio. Introduce `5600` para configurar ambos ejes por igual o `800/1200` para X/Y independientes. El rango conservador de edición es 400–12800 DPI, en pasos de 50; no representa los límites máximos del sensor. Un valor existente fuera de ese rango puede conservarse.

- `0/0`: deshabilitar el nivel seleccionado. Ambos ejes se habilitan o deshabilitan juntos.
- `RRGGBB`: color RGB, por ejemplo `FF0000`. Pulsa **Elegir color...** para abrir el selector nativo de Windows o introduce el código manualmente. Aceptar en el selector no escribe en el mouse; pulsa **Aplicar cambio** para confirmar. Los colores pueden afectar a otros perfiles.
- **Seleccionar como DPI activo**: seleccionar un nivel habilitado. No se puede deshabilitar el nivel activo ni dejar la tabla sin un nivel activo válido.
- Desde la v0.1.9 se permite ampliar el campo de tabla D4 de `06` a `08` al habilitar el nivel 7 u 8. La regla está probada con datos simulados; falta confirmar físicamente esta transición tras un reset.

### General / perfiles

Los ajustes se leen al abrir y se muestran juntos. Debounce y Scroll Emulation usan deslizadores, los perfiles, LOD y suspensión usan listas y las correcciones usan casillas. Pulsa **Aplicar cambios** para validar y escribir conjuntamente los campos modificados; no se escribe al mover los controles. Los valores existentes fuera de los rangos de prueba se conservan si no se modifican.

| Ajuste | Valores del editor |
|---|---|
| Perfil activo | 1–8 |
| Debounce | 1–10 ms |
| Scroll Emulation | 1–255 ms |
| Ripple Correction | 0/1 |
| LOD | 0 = 0,7 mm; 1 = 1 mm; 2 = 2 mm |
| Straight Correction | 0/1 |
| Suspensión Bluetooth | 0, 20, 120 s |
| Suspensión 2.4 GHz | 0, 20, 60 s |

Se mantienen los rangos de prueba conservadores. El intervalo de doble clic y el retardo de vibración se muestran como valores brutos en el diagnóstico, no se editan.

### Editar botones

Permite editar clic derecho, clic central y los dos botones laterales mediante funciones conocidas, teclado, multimedia, DPI y pulsación repetida (Rapid-fire). El clic izquierdo y los registros no identificados están protegidos. No se incluyen macros internas de firmware. Se pueden introducir cuatro bytes HEX de formatos conocidos; se rechazan las asignaciones no autorizadas.

### Restaurar configuración de fábrica

Utiliza el comando `02`, no los resets parciales de GearHub. Restaura los ajustes del mouse y verifica D3 y los ocho perfiles D4/D0. Las referencias de fábrica solo se usan para comparar, no para reconstruir la configuración. En las pruebas anteriores se conservaron los datos de la pantalla de la base. No se escriben imágenes ni firmware.

**Precaución:** el programa conserva los bytes desconocidos y evita escrituras redundantes. Si falla una verificación posterior, el cambio podría haberse aplicado. Vuelve a leer antes de reintentar; no hay reversión ni reintento automático de la escritura.

## Reloj de la base TFT

| Evento | Portable | Instalable |
|---|---|---|
| Abrir la interfaz | Sí, un intento | Sí, un intento |
| Sincronizar ahora | Sí | Sí |
| Inicio de sesión, desbloqueo y reanudación | Si se activa la tarea | Sí, tarea registrada por el instalador |

La tarea ejecuta directamente `AJ159APEXControl.exe --auto-clock` sin CMD ni PowerShell. Utiliza los disparadores de inicio de sesión, desbloqueo y eventos de reanudación, con un retraso de 10 segundos y hasta 12 intentos separados por 5 segundos si falla el envío (límite de tarea: 2 minutos). En un arranque en frío se ejecuta **después de iniciar sesión**, no antes.

La base debe estar conectada, aunque el mouse puede estar apagado. El envío usa la hora local de Windows; no hay lectura de confirmación del reloj. Al cerrar la interfaz finaliza su proceso. La tarea invoca el mismo ejecutable temporalmente y termina al finalizar. No se añade un servicio ni un proceso residente.

Para activar o eliminar manualmente la tarea, usa los botones de reloj automático. Antes de mover o borrar un portable con tarea activa, desactívala. Si existe otra tarea de AJAZZ, desactívala para evitar duplicaciones; la aplicación no elimina tareas ajenas.

## Consola y diagnóstico

El ejecutable usa el subsistema gráfico de Windows. En CMD, `start /wait` permite esperar su finalización:

```cmd
start /wait "" AJ159APEXControl.exe --version
start /wait "" AJ159APEXControl.exe --help
start /wait "" AJ159APEXControl.exe --diagnostic-all
start /wait "" AJ159APEXControl.exe --usb --get-dpi
start /wait "" AJ159APEXControl.exe --bluetooth --status
start /wait "" AJ159APEXControl.exe --receiver --get-rate
start /wait "" AJ159APEXControl.exe --usb --device-info
start /wait "" AJ159APEXControl.exe --sync-clock
```

La selección automática es la predeterminada. Los argumentos `--usb`, `--receiver` y `--bluetooth` fijan el transporte. `--device-info` muestra identidad y firmware candidatos; `ID1755_V302` es una referencia observada en el software oficial, no una identificación fija del dispositivo conectado. La versión por receptor está pendiente de validación. Para las escrituras, se recomienda utilizar los editores de la interfaz.

El panel de diagnóstico enumera interfaces HID, permite leer bloques, comparar capturas del mismo tipo y guardar el resultado visible como TXT en UTF-8. No captura movimientos del mouse. El mutex de sesión evita operaciones simultáneas de esta aplicación, pero no coordina otros configuradores.

## Compilar

Requisitos: Visual Studio 2022 / Build Tools con MSVC, Windows SDK y CMake 3.20 o superior. Solo Windows x64 (AMD64), runtime C++ estático.

```cmd
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

El ejecutable y el instalador se generan en `build/Release/`. El instalador integra el ejecutable de esa configuración. En GitHub, **Actions → Build AJ159APEXControl x64 → Run workflow** genera un artefacto con los dos paquetes y sus hashes si pasan la compilación y las pruebas. No publica una release automáticamente.

La versión de compilación está definida en `project(... VERSION ...)` de `CMakeLists.txt`. CMake genera `Version.h` y `version.txt`; el workflow lee este último. Los nombres del artefacto y de los paquetes no necesitan cambiarse manualmente en el YAML cada vez que aumenta la versión. README y CHANGELOG se actualizan al preparar cada versión.

Para ejecutar las pruebas del núcleo sin Windows ni mouse:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Organización

```text
AJ159APEXControl.cpp / .rc / .ico  Ventana, recursos e icono
include/                         Interfaces y utilidades compartidas
src/
  App.cpp                        Operaciones y diagnóstico
  Automation.cpp                 Tareas programadas mediante COM
  Decode.cpp                     Interpretación de respuestas
  DeviceManager.cpp              Selección de transporte
  FactoryReset.cpp               Reset y referencias de fábrica
  Hid.cpp                        Comunicación y enumeración HID
  Protocol.cpp                   Paquetes, validación y escrituras
  Settings.cpp                   Editores Win32
installer/                       Instalación y desinstalación por usuario
tests/ProtocolTests.cpp          Pruebas del núcleo sin hardware
.github/workflows/build.yml      Compilación y empaquetado x64
```

Detalles técnicos: [docs/PROTOCOLO.md](docs/PROTOCOLO.md).

## Alcance y validación

Sin .NET, Qt, Electron, WebView, telemetría ni procesos residentes obligatorios. No se incluyen carga de GIF/imágenes, actualización de firmware, resets parciales ni selector de idioma. Las operaciones HID síncronas pueden bloquear temporalmente la interfaz. No se han medido aún RAM, CPU ni latencia real en Windows.

La v0.1.13 supera las pruebas de regresión del núcleo en Linux. Quedan pendientes la compilación MSVC completa, la validación física de la expansión DPI 7/8, el instalador/desinstalador (incluido el recurso integrado), la detección y sincronización en Windows, la nueva presentación de batería, el selector de colores, la distribución de los editores, la escritura agrupada de D3 y la medición de recursos. No se considera una versión estable hasta completar esas pruebas.

## Autoría y licencia

**By Abel Ledo** — Abel Elias Ledo Amachi · Spectrum Engineer Technologies. Los créditos están integrados en la aplicación y en los recursos de versión.

Proyecto independiente con intención de distribución de código abierto. La licencia definitiva está pendiente de elección por el autor; este README no otorga permisos adicionales. No es un producto oficial de AJAZZ.

Referencias de investigación: [OpenMouse / mouse-protocol](https://github.com/OpenMouse-Project/mouse-protocol), [AJAZZ Control Center](https://github.com/Aiacos/ajazz-control-center) y capturas propias de GearHub. No se distribuyen archivos de código de esos repositorios en este paquete.
