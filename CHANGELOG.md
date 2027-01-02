## v0.2.12 — orden del código

- Código reformateado y estilo fijado en `.clang-format`.
- Funciones de los diálogos y ventanas separadas en archivos `actions/` y `handlers/`.
- Un solo mapa de teclas: la captura para botones reconoce `< >` y la grabación de macros reconoce Bloq Despl, Pausa y Menú.
- Unificados el envío TFT en segundo plano y la conversión de fotograma a bitmap.
- Sin compilar con MSVC ni probar en Windows.

## v0.2.11 — diálogos de restauración

- Fábrica, DPI, parámetros y respaldo muestran la conexión en uso, qué se restaura y qué se conserva.
- Aviso final o de error en la restauración de fábrica.
- Sin compilar ni probar.

## v0.2.10 — botones y diálogos

- Lista de las siete asignaciones, cambios pendientes y deshacer.
- Captura de más teclas y modificadores como casillas.
- Diálogos con botones descriptivos y una frase por línea.
- Sin compilar ni probar.

## v0.2.9 — instalador renovado

- Instalador modular (`installer/setup/`) con cabecera propia, tema claro/oscuro, créditos, barra de progreso y registro de operaciones.
- Opciones: acceso directo en el escritorio y abrir después de instalar (sin elevación).
- Cierra AjazzControl de forma ordenada y espera la sincronización del reloj antes de reemplazar o borrar archivos.
- Pendiente: compilación MSVC y prueba de instalación, actualización y desinstalación en Windows.

## v0.2.8 — rediseño visual

- Paleta propia grafito y turquesa; pestañas compactas con iconos nuevos.
- Botones: mouse vectorial con la selección resaltada y mejor uso de la altura.
- DPI: selector de perfil visible, color con franja lateral y filas repartidas.
- Parámetros, Macros y TFT organizados en tarjetas.
- TFT: barra de progreso durante el envío.
- Diálogos propios con controles de GDIEngine.
- Pendiente: validación visual en Windows, compilación MSVC y prueba de envío TFT.

## v0.2.6 — candidata de integración

## v0.2.7 — AjazzControl

- Renombrado de ejecutable, instalador, recursos, tarea de reloj, configuración y paquetes.
- Icono Crosshair del motor en encabezado y créditos; recurso ICO multirresolución.
- Reorganización de Botones y Parámetros con controles alineados y switches a la derecha.
- Macros: tres columnas de datos centradas y numeración de fila no editable, menús con indicador y altura adaptable.
- TFT: más miniaturas visibles, disposición adaptable, botones de transferencia con iconos y muestra de color contrastada.
- Se conserva la exclusión mutua HID entre versiones y se evita crear una segunda tarea de reloj activa.
- Pendiente de compilación MSVC y prueba visual/física en Windows.

- Reorganización de encabezado, carga, Botones, DPI, Parámetros, Macros y TFT.
- Tema claro blanco, icono Mouse del motor, créditos compactos y espaciado lógico 4/6 px.
- Aplicación de DPI y parámetros mediante las rutas de verificación existentes; limitación DPI con confirmación.
- GDIGrid editable para macros; miniaturas y DIB reutilizable para TFT.
- Pruebas portátiles 2/2; compilación MSVC, validación visual, medición de recursos y pruebas HID físicas pendientes.

## v0.2.5 — interfaz reorganizada

- Cinco pestañas, encabezado `Ajazz AJ159APEX`, sin barra inferior. Restauración global en icono superior izquierdo de Botones; diagnóstico interno y CLI conservados.
- Cuenta regresiva de 1–90 s en Botones → TFT, con slider y envío explícito. Se elimina el grupo de reloj e información TFT; sincronización automática mediante la tarea existente.
- Alineación DPI, agrupación de parámetros y menús de acciones GDIEngine en perfiles, macros y TFT.
- Asignaciones de macro por Bluetooth y programación BLE experimental, con doble lectura/verificación. No se añade configuración de carga de otros modelos.
- Núcleo y CTest Linux 2/2; compilación y validación visual Windows/hardware pendientes. Enlace estático GDIEngine main conservado.

## v0.2.4 — ampliación experimental de funciones

- Grabador local de macros, retardo fijo/medido, F9 extendido, borrado explícito de slots.
- TFT: región parcial, recorte, rectángulo, texto, PNG y GIF.
- Exportación/importación AJF1, respaldo AJB1 de ocho perfiles/20 macros y copia entre perfiles.
- Carpetas locales para macros y diseños; bit experimental de ahorro D3.
- Pruebas de formato, límites, simulación de transporte y regresión. CTest Linux 2/2; Windows y hardware no verificados.
- Dependencia GDIEngine main estática sin cambios.

## v0.2.3

- Compacta los seis apartados; elimina los cuadros de resultados y centraliza el estado.
- Corrige la consulta del estado real de transferencia TFT, elimina mensajes antiguos al cambiar de página y mantiene bloqueo durante transferencias.
- Elimina confirmaciones redundantes, conserva las destructivas.
- Carga macros automáticamente y reutiliza la referencia verificada; actualiza el encabezado tras DPI y parámetros.
- Simplifica Sistema; elimina auditoría de reset opcional y comparación de capturas de la GUI.
- Retira código de diagnóstico gráfico obsoleto; mantiene fuera del paquete los dos archivos NativeUi eliminados en v0.2.2. Conserva tests automatizados.

## v0.2.2 — Controles propios GDIEngine

- Botones: matriz y dibujo sincronizados, categorías, HEX avanzado, selección local sin lecturas redundantes y protección del clic izquierdo conservada.
- Macros y diagnóstico: matrices GDIGrid; editor de eventos y copia/pegado; diagnóstico TXT íntegro.
- Confirmaciones, cuenta regresiva e instalador integrados con el motor estático; selectores de archivo y UAC del sistema conservados.
- Elimina NativeUi.h y NativeUi.cpp; no cambia el núcleo HID, TFT, macros ni reset.
- 2 suites portátiles de la aplicación y 28 del motor superadas. MSVC, validación visual y física pendientes.

## v0.2.1 — Asignaciones sin lectura manual

- Sustituye el botón local «Leer dispositivo» por la etiqueta «Tecla».
- Carga D0 al abrir Botones; seleccionar una tecla no realiza I/O.
- Tras aplicar o restaurar una asignación, actualiza la matriz desde el bloque D0 ya verificado, sin exigir otra lectura manual.
- El botón global Actualizar permite recargar Botones y recuperarse de errores o cambios externos; descarta la edición pendiente de esa página.
- Conserva las comprobaciones D0/D3 previas y posteriores a la escritura, así como el núcleo HID original.

## v0.2.0 — Diseño A, migración gráfica preliminar

- Dependencia estática de GDIEngine `main` mediante CMake y GitHub Actions; SHA del motor registrado en el portable.
- Encabezado real, navegación de seis apartados, páginas embebidas, tema persistente, selector de perfil y transporte, controles y selector de colores del motor.
- Conservación íntegra de los archivos del núcleo HID, restauración y paquetes TFT/macros de v0.1.24. Los editores conservan su lógica y se integran en un viewport con desplazamiento.
- Cierre y navegación bloqueados durante una transferencia/borrado TFT. Los editores del mouse se invalidan si cambia el transporte o perfil observado.
- Pendiente: compilación MSVC, verificación física y visual, ajuste final de páginas, listas y captura de teclas, grabación de macros, bibliotecas, perfiles avanzados y exportación PNG/GIF.


## v0.1.24 (experimental)

- Reset individual de botones, reset DPI (conserva RGB) y reset de parámetros D3 conocidos con protección y relectura.
- Clear Screen oficial de base TFT AC, confirmación explícita y verificación de aceptación; alcance físico no validado.
- Auditoría opcional de los 20 slots macro antes/después de reset global USB/2.4 GHz.
- Lienzo TFT editable, color, borrador, limpiar y deshacer/rehacer por fotograma; limpiar borrador macro.
- Pruebas de regresión y nuevas pruebas simuladas de reset. Sin cambios de encapsulado HID.
- Pendientes MSVC/hardware, GDIEngine, gestión avanzada de perfiles y grabación de macros.

## v0.1.23 (experimental)

- Permite reasignar el botón físico izquierdo conservando al menos un botón pulsable con clic izquierdo por perfil.
- Rechaza macros mientras se pulsa en la rueda.
- Pruebas simuladas de los tres transportes y protección de atajos CLI.

## v0.1.22 (experimental)

- Completa D3 doble clic y botón como rueda; nueve acciones oficiales.
- Corrige validación de frecuencia en BLE sin cambiar encapsulado.
- Añade matriz de asignaciones, selector HID, captura de atajos y rapid-fire editable.
- Límite GIF 194, edición de fotogramas, transformaciones y archivos locales.
- Edición visual básica de macros y archivos locales.
- Importación/exportación de parámetros D3 con revisión antes de escritura.
- Pendientes: MSVC, hardware, GDIEngine y funciones avanzadas (ver auditoría).

# Historial de cambios

## 0.1.21

- Muestra los siete controles físicos del APEX; clic izquierdo protegido y seis reasignables.
- Rueda arriba/abajo: slots HID 14/15, restauración de acciones originales F5 01/F5 FF.
- Confirmación experimental para escribir la rueda; mantiene lectura doble, perfil y verificación completa D0.
- Pruebas simuladas USB/2.4 GHz/BLE, sin validación física.

## 0.1.20 (experimental)

- Suspensión editable por teclado con validación local.
- Personalización TFT estática y GIF, vista previa, transferencia directa A5/25 experimental.
- Macros internas 96/16, edición textual y asignación 09, cuenta regresiva 55/0A18.
- Ampliación de acciones multimedia y teclado, sin duplicar D3/D4/D0.
- Corrección de interpretación del argumento de checksum 0 (BIT7).
- Pruebas del núcleo y simulaciones, sin validación física ni compilación MSVC completa.

## 0.1.19

- Amplía DPI a 50–42000, paso 50, y suspensión normal a 0, 20 s o 1–60 minutos, sin alterar los constructores de escritura verificada existentes.
- Consulta directa `AD` de versiones TFT y flash, accesible por botón y CLI, independiente del mouse.
- Campos D3 adicionales en diagnóstico, exclusivamente de lectura.
- Constructor de preparación A5 y bloques 25 RGB565 fuera de línea, aún sin envío al hardware. No se habilita borrado ni actualización de firmware.
- Auditoría estática y pruebas de regresión del núcleo actualizadas. MSVC y hardware pendientes; `build.yml` sin cambios.

## 0.1.18

- Instalación en `%ProgramFiles%\AJ159APEXControl`, con elevación UAC solo para el instalador y el desinstalador.
- Accesos directos comunes en escritorio y menú Inicio; registro de desinstalación en HKLM. Muestra la ruta instalada y elimina ambos accesos al desinstalar.
- Conserva la tarea de reloj de la cuenta del escritorio con privilegios mínimos, incluso cuando se usan otras credenciales para elevar el instalador.
- Auxiliar de desinstalación en carpeta protegida, con limpieza programada al reiniciar. Sin migración de AppData.
- `build.yml` sin cambios; publicación automática según la versión de CMake. Pendiente de validación en Windows.

## 0.1.17

- Habilita Common Controls v6 mediante el manifiesto integrado, sin modificar la elevación UAC.
- Solicita esquinas redondeadas DWM en la ventana principal, los editores y el instalador; Windows 10 conserva su marco nativo.
- Comparte la fuente de mensajes del sistema en ventana e instalador; mantiene Segoe UI en los editores y el diagnóstico monoespaciado. Ajusta el espaciado y los textos.
- No cambia el protocolo, la automatización ni las escrituras agrupadas. `build.yml` sin cambios. Pendiente de validación visual en Windows y medición de recursos.

## 0.1.16

- Tabla DPI editable de ocho filas con casillas de habilitación y selección activa exclusiva, campos X/Y y botón de color nativo.
- Escritura agrupada `54` con validación conjunta, detección de cambios externos y relectura. Permite cambiar el nivel activo y deshabilitar el anterior en la misma operación.
- Comparte el constructor y la verificación D4 entre interfaz y consola; evita escrituras sin cambios y reintentos automáticos.
- Editor de botones más compacto; conserva los controles generales y las restricciones por transporte.
- README y protocolo actualizados; `build.yml` sin cambios. Pendientes MSVC y pruebas físicas.

## 0.1.15

- Elimina los cuadros de confirmación de frecuencia, DPI, botones, configuración general y activación del reloj automático. Aplicar sigue siendo una acción explícita; las validaciones y relecturas permanecen intactas.
- Conserva las advertencias del reset de fábrica y la desinstalación, así como los mensajes de error.
- README actualizado; `build.yml` sin cambios.

## 0.1.14

- Cabecera de estado con DPI activos X/Y y LOD junto a versión y batería. Valida el perfil y el índice D4; muestra un guion si no hay lectura válida.
- Diagnóstico plegable mediante un botón; conserva el resultado de operaciones en ambos modos.
- Estado e información del equipo unificados, reutilizando 77 para batería y firmware Bluetooth cuando corresponde.
- Lecturas puntuales al actualizar y cerrar editores; sin temporizador ni proceso residente. Pruebas de decodificación y descarte de datos anteriores.
- `build.yml` sin cambios. Pendientes pruebas de interfaz y hardware en Windows.

## 0.1.13

- Frecuencia leída automáticamente a partir del D3 existente en la detección; elimina el botón Leer Hz de la ventana principal.
- Vista simultánea de ocho niveles DPI con X/Y, RGB y estado; actualización con el bloque D4 verificado, sin una lectura extra para refrescar la tabla.
- Editor general con deslizadores, listas y casillas nativas; una sola escritura D3 por conjunto de cambios, con comprobación previa y posterior. Se conservan campos no modificados y se omiten escrituras redundantes.
- Carga automática de editores, documentación actualizada y pruebas de regresión. Pendientes MSVC y pruebas físicas de la interfaz y escritura conjunta.
- `build.yml` sin cambios.

## 0.1.12

- Batería junto a la versión, oculta por USB y sin valor cuando no hay respuesta válida. Reutiliza F7/77 de la detección automática y las lecturas de estado. Sin sondeo periódico.
- Selector RGB nativo de Windows en el editor DPI; no escribe hasta confirmar el cambio.
- Decodificación de batería compartida y pruebas de valores válidos, inválidos, suspensión y USB.
- `build.yml` sin cambios: toma la versión de CMake.

## 0.1.11

- Refactoriza las rutas de escritura de configuración, DPI y botones; la interfaz y la consola comparten las verificaciones. Se conserva la ruta especial del reset.
- Rechaza ecos de D0 repetidos y actualiza el selector de frecuencia a partir de la lectura real, sin una consulta extra.
- Revisión de textos en español y conversión UTF-8 compartida. Los errores del instalador usan Unicode.
- Versión de compilación centralizada en CMake; recursos de versión compartidos por la aplicación y el instalador. El recurso con el ejecutable integrado se regenera cuando cambia el binario.
- **build.yml modificado:** nombres de paquetes y artefactos derivados de `build/version.txt`; no hay que editar el YAML para cambiar únicamente la versión.
- README y documentación técnica revisados. Pruebas de regresión del núcleo aprobadas; MSVC y pruebas físicas pendientes.

## 0.1.10

- Configuración visible a la izquierda; diagnóstico y herramientas de prueba a la derecha.
- Sincronización de la base al abrir la interfaz, un intento por apertura, sin proceso residente ni diálogos de error de inicio.
- Conserva las tareas silenciosas existentes y el reset validado.
- `build.yml`: solo nombres de artefactos y paquetes actualizados a 0.1.10.
- Pendiente de comprobación de la interfaz y del envío de hora en Windows.

## 0.1.9

- Permite ampliar la tabla DPI de 06 a 08 al activar los niveles 7 y 8, con verificación y protección del nivel activo.
- Regresión de activación, desactivación, checksum, preservación de bytes y relectura simulada en los tres transportes.
- README reorganizado; documentación de protocolo separada e historial resumido. Versionado actualizado. Pendiente prueba física de la corrección.

## 0.1.8

- Capacidades por transporte centralizadas: USB hasta 1000 Hz sin batería; Bluetooth con batería y sin ajuste de Hz.
- Información de identidad y firmware experimental; rechazo de ecos de D3; pruebas de capturas de GearHub.
- Créditos del autor en la ventana y metadatos, y editor del instalador.

## 0.1.7

- Selección automática de transporte por eventos y verificación puntual; selector manual conservado.
- Instalador nativo por usuario y distribución portable; sincronización de reloj sin consola al inicio de sesión, reanudación y desbloqueo.

## 0.1.6

- Optimización del almacenamiento de diagnósticos, centralización de checksum y texto, reutilización de evento Bluetooth y separación del reset.
- Icono nativo integrado.

## 0.1.5

- Editor X/Y independiente, consulta 8F, detección de suspensión BLE y rechazo de eco.

## 0.1.4

- Editores de configuración general, DPI y botones; lectura previa y verificación posterior.
- Reset global 02, sin F6/FE en esa ruta, con verificación de ocho perfiles.

## 0.1.3

- Escrituras de debounce, perfil, DPI1 y botón lateral delantero investigadas en USB, receptor y BLE.

## 0.1.2 y anteriores

- Lectura de batería, configuración, DPI, botones y perfiles; enumeración HID, diagnósticos y comparación de capturas.
- Ajuste de frecuencia y sincronización del reloj; núcleo Win32 x64 y tarea opcional COM.
