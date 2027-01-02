## v0.2.16 — altura de las secciones

- Botones, DPI y Parámetros ocupan el alto de la ventana.
- Marcadores del mouse recortados en círculo.

## v0.2.15 — navegación de GDIEngine

- El menú lateral usa `create_navigation`.

## v0.2.14 — menú lateral

- Navegación lateral agrupada en lugar de las pestañas superiores; ventana de 800 px de ancho.

## v0.2.13 — limpieza y documentación

- Eliminado código sin uso.
- Archivos reubicados según su función y formato aplicado a todo el proyecto.
- README solo con funcionalidades; documentación reducida a protocolo y arquitectura.

## v0.2.12 — orden del código

- Código reformateado y estilo fijado en `.clang-format`.
- Funciones de los diálogos y ventanas separadas en archivos `actions/` y `handlers/`.
- Un solo mapa de teclas: la captura para botones reconoce `< >` y la grabación de macros reconoce Bloq Despl, Pausa y Menú.
- Unificados el envío TFT en segundo plano y la conversión de fotograma a bitmap.

## v0.2.11 — diálogos de restauración

- Fábrica, DPI, parámetros y respaldo muestran la conexión en uso, qué se restaura y qué se conserva.
- Aviso final o de error en la restauración de fábrica.

## v0.2.10 — botones y diálogos

- Lista de las siete asignaciones, cambios pendientes y deshacer.
- Captura de más teclas y modificadores como casillas.
- Diálogos con botones descriptivos y una frase por línea.

## v0.2.9 — instalador renovado

- Instalador modular (`installer/setup/`) con cabecera propia, tema claro/oscuro, créditos, barra de progreso y registro de operaciones.
- Opciones: acceso directo en el escritorio y abrir después de instalar (sin elevación).
- Cierra AjazzControl de forma ordenada y espera la sincronización del reloj antes de reemplazar o borrar archivos.

## v0.2.8 — rediseño visual

- Paleta propia grafito y turquesa; pestañas compactas con iconos nuevos.
- Botones: mouse vectorial con la selección resaltada y mejor uso de la altura.
- DPI: selector de perfil visible, color con franja lateral y filas repartidas.
- Parámetros, Macros y TFT organizados en tarjetas.
- TFT: barra de progreso durante el envío.
- Diálogos propios con controles de GDIEngine.

## v0.2.6 — candidata de integración

## v0.2.7 — AjazzControl

- Renombrado de ejecutable, instalador, recursos, tarea de reloj, configuración y paquetes.
- Icono Crosshair del motor en encabezado y créditos; recurso ICO multirresolución.
- Reorganización de Botones y Parámetros con controles alineados y switches a la derecha.
- Macros: tres columnas de datos centradas y numeración de fila no editable, menús con indicador y altura adaptable.
- TFT: más miniaturas visibles, disposición adaptable, botones de transferencia con iconos y muestra de color contrastada.
- Se conserva la exclusión mutua HID entre versiones y se evita crear una segunda tarea de reloj activa.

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

- Cinco apartados: Botones, DPI, Parámetros, Macros y TFT. Encabezado `Ajazz AJ159APEX`, sin barra inferior. Información de versión en Acerca de.
- Restauración global mediante icono rojo superior izquierdo de Botones, con confirmación. Diagnóstico disponible por CLI, no en una pestaña.
- Cuenta regresiva de 1 a 90 s en Botones → TFT, slider GDIEngine y aplicación explícita. No se escribe al arrastrar; la duración inicial del editor no es una lectura del dispositivo.
- Matriz DPI alineada; parámetros agrupados; archivos, respaldo y operaciones de macros/TFT en menús de acciones; reloj automático sin controles en TFT.
- Macros: asignación disponible por BLE; programación por BLE experimental, con doble lectura y verificación. El transporte se infiere del protocolo BLE existente; requiere ensayo físico. La grabación automática de desplazamientos X/Y queda descartada.
- Configuración durante la carga mediante el transporte disponible; no se incorpora un ajuste `chargingSwitch` de otros modelos. Sin suspensión profunda, colores de batería ni lectura de imágenes TFT.
- GDIEngine desde `main` enlazado estáticamente; feedback temporal mediante el motor, sin barra fija ni proceso residente.

Validación y límites: [auditoría v0.2.5](docs/AUDITORIA_V0.2.5.md).

## v0.2.4 — ampliación experimental de funciones

- Grabador local de macros, retardo fijo/medido, F9 extendido, borrado explícito de slots.
- TFT: región parcial, recorte, rectángulo, texto, PNG y GIF.
- Exportación/importación AJF1, respaldo AJB1 de ocho perfiles/20 macros y copia entre perfiles.
- Carpetas locales para macros y diseños; bit experimental de ahorro D3.
- Pruebas de formato, límites, simulación de transporte y regresión. CTest Linux 2/2; Windows y hardware no verificados.
- Dependencia GDIEngine main estática sin cambios.

- Macros: grabación local de teclado y cinco botones, retardo real o fijo, supresión de repetición automática, límite de espacio y liberaciones al finalizar. No se instala un hook global ni se graba fuera del área dedicada. Edición manual de F9 X/Y con signo; escritura y borrado físico experimental con confirmación y doble lectura. Los eventos F9 compactos ambiguos se rechazan.
- Biblioteca local: los diálogos `.ajm` y `.ajt` ofrecen carpetas `Macros` y `TFT` bajo `%LOCALAPPDATA%\GDIEngineApps\AjazzControl`. Se conservan formatos y se permite elegir otra ruta.
- TFT: selección interactiva de rectángulo, borde, recorte reescalado, texto, PNG del cuadro actual y GIF animado de paleta 256 colores; envío parcial estático A5/25 con confirmación explícita. No hay respaldo de imágenes desde la base.
- Perfiles: AJF1 para un perfil (D3/D4/D0, referencias de macro), AJB1 para ocho perfiles y veinte slots compartidos; copia e importación por USB o 2.4 GHz, conservando los campos no editables del destino y el último clic izquierdo. Seleccionar perfiles durante el respaldo es una escritura del perfil activo; se intenta restaurar el activo original. Las restauraciones son secuenciales, no atómicas. No se restaura ciegamente un bloque completo ni se reintenta tras errores.
- Ahorro energético D3[12].4: control experimental con confirmación y verificación de bit; el efecto físico sigue pendiente.
- Se mantiene GDIEngine desde `main`, enlace estático y runtime `/MT`. No se redistribuye el JS original ni se añade Electron.

El ZIP de fuentes no contiene binarios Windows compilados. El núcleo C++ y las dos suites CTest pasan en Linux; MSVC, la interfaz y todas las operaciones nuevas sobre el hardware requieren comprobación. Véase [auditoría de v0.2.4](docs/AUDITORIA_V0.2.4.md).

## v0.2.3

- Compacta los seis apartados; elimina los cuadros de resultados y centraliza el estado.
- Corrige la consulta del estado real de transferencia TFT, elimina mensajes antiguos al cambiar de página y mantiene bloqueo durante transferencias.
- Elimina confirmaciones redundantes, conserva las destructivas.
- Carga macros automáticamente y reutiliza la referencia verificada; actualiza el encabezado tras DPI y parámetros.
- Simplifica Sistema; elimina auditoría de reset opcional y comparación de capturas de la GUI.
- Retira código de diagnóstico gráfico obsoleto; mantiene fuera del paquete los dos archivos NativeUi eliminados en v0.2.2. Conserva tests automatizados.

- Edición compacta de los seis apartados, una sola línea de estado y sin cuadros de resultados interactivos.
- Lectura automática de macros al seleccionar slot; la relectura verificada se reutiliza como nueva referencia. Actualizar recarga el editor actual.
- Las operaciones habituales se aplican con su botón directo, sin confirmación adicional. Se conserva la confirmación del reset global, del borrado de imágenes de la base y de descartar un diseño TFT al crear otro.
- Cambiar perfil o transporte, actualizar y cambiar de slot macro descartan los borradores no aplicados correspondientes. Guarda antes de cambiar.
- La vista Sistema ofrece información, diagnóstico completo, exportación TXT y reset de fábrica; las consultas individuales siguen disponibles en CLI. Se retira la comparación gráfica de capturas y la auditoría opcional de macros durante el reset (su efecto físico sobre macros sigue sin determinarse).
- Se mantiene fuera de la distribución `include/NativeUi.h` y `src/NativeUi.cpp`; ya no estaban en el ZIP completo de v0.2.2, pero pueden quedar en instalaciones actualizadas por superposición. Los tests de regresión y las notas técnicas se conservan fuera del ejecutable.
- No se cambia el motor GDIEngine ni el formato de paquetes HID. Compilación MSVC y verificación visual en Windows pendientes.

## v0.2.2 — Controles propios GDIEngine

- Botones: matriz y dibujo sincronizados, categorías, HEX avanzado, selección local sin lecturas redundantes y protección del clic izquierdo conservada.
- Macros y diagnóstico: matrices GDIGrid; editor de eventos y copia/pegado; diagnóstico TXT íntegro.
- Confirmaciones, cuenta regresiva e instalador integrados con el motor estático; selectores de archivo y UAC del sistema conservados.
- Elimina NativeUi.h y NativeUi.cpp; no cambia el núcleo HID, TFT, macros ni reset.
- 2 suites portátiles de la aplicación y 28 del motor superadas. MSVC, validación visual y física pendientes.

- Botones: matriz GDIGrid, dibujo vectorial con siete puntos seleccionables, categorías de acciones, combinación de teclado y HEX avanzado. Sin selector redundante de tecla ni lectura manual.
- Macros: matriz GDIGrid y edición individual de eventos; copia y pegado textual, importación y exportación AJM.
- Confirmaciones con GDIDialog, controles de cuenta regresiva, estados, diagnóstico e instalador con GDIEngine.
- Enlace estático desde main, sin modificar el motor ni el núcleo HID. Eliminados `include/NativeUi.h` y `src/NativeUi.cpp`.
- Los selectores de archivos, UAC y avisos sin ventana propietaria siguen siendo del sistema. Win32 se conserva como plataforma; GDI+ decodifica imágenes y el lienzo copia píxeles mediante GDI. Los recursos RC sirven de plantilla de distribución.
- Para actualizar con un ZIP superpuesto, eliminar explícitamente los dos archivos obsoletos. Ver [registro de migración](docs/MIGRACION_GDIENGINE_v0.2.2.md).

## v0.2.1 — Asignaciones sin lectura manual

- Sustituye el botón local «Leer dispositivo» por la etiqueta «Tecla».
- Carga D0 al abrir Botones; seleccionar una tecla no realiza I/O.
- Tras aplicar o restaurar una asignación, actualiza la matriz desde el bloque D0 ya verificado, sin exigir otra lectura manual.
- Conserva las comprobaciones D0/D3 previas y posteriores a la escritura, así como el núcleo HID original.

## v0.2.0 — Diseño A, migración gráfica preliminar

- Dependencia estática de GDIEngine `main` mediante CMake y GitHub Actions; SHA del motor registrado en el portable.
- Encabezado real, navegación de seis apartados, páginas embebidas, tema persistente, selector de perfil y transporte, controles y selector de colores del motor.
- Conservación íntegra de los archivos del núcleo HID, restauración y paquetes TFT/macros de v0.1.24. Los editores conservan su lógica y se integran en un viewport con desplazamiento.
- Cierre y navegación bloqueados durante una transferencia/borrado TFT. Los editores del mouse se invalidan si cambia el transporte o perfil observado.

- Diseño A: seis apartados superiores, encabezado de GDIEngine, temas claro/oscuro, transporte y perfil visibles.
- Editores de botones, DPI, parámetros, macros y TFT embebidos en la ventana; desplazamiento para conservar todos los controles de v0.1.24. No es todavía un rediseño píxel a píxel de las páginas.
- `GDIEngine.lib` se compila desde `spectrum95654/GDIEngine`, rama `main`, y se enlaza estáticamente; no se distribuye una DLL del motor. Los módulos de Studio y las pruebas de desarrollo no se incluyen en el binario.
- Tema guardado en `%LOCALAPPDATA%\GDIEngineApps\AjazzControl\settings.ini`. El núcleo HID, macros, reset y TFT de v0.1.24 no cambia.
- Quedan por validar MSVC/Windows, disposición a 100 % DPI, transporte físico y consumo. Las listas, cuadros multilínea, captura de atajos, diálogos de archivo y el instalador aún usan elementos Win32.

## v0.1.24 (experimental)

- Reset individual de botones, reset DPI (conserva RGB) y reset de parámetros D3 conocidos con protección y relectura.
- Clear Screen oficial de base TFT AC, confirmación explícita y verificación de aceptación; alcance físico no validado.
- Auditoría opcional de los 20 slots macro antes/después de reset global USB/2.4 GHz.
- Lienzo TFT editable, color, borrador, limpiar y deshacer/rehacer por fotograma; limpiar borrador macro.
- Pruebas de regresión y nuevas pruebas simuladas de reset. Sin cambios de encapsulado HID.
- Pendientes MSVC/hardware, GDIEngine, gestión avanzada de perfiles y grabación de macros.

- Restauración individual de los siete controles físicos del perfil activo, con protección del último clic izquierdo y verificación D0.
- Restauración exclusiva de los ocho DPI X/Y del perfil activo y selección del segundo nivel (800 DPI). Conserva colores y cabecera D4, igual que el comportamiento del botón oficial respecto a los colores.
- Restauración de parámetros D3 conocidos: debounce, intervalo doble clic, emulación rueda/botón, Ripple, LOD, Straight y suspensión. Conserva frecuencia, perfil y campos desconocidos; no cambia DPI, asignaciones ni macros. Es una función propia, no un reset parcial del firmware.
- Borrado TFT físico experimental: comando AC de la base, igual al botón Clear Screen oficial, con preconsulta AD, confirmación AA AA 55 55, espera de 55 s y sin reintentos automáticos. El alcance real del borrado del chip todavía debe comprobarse. No hay recuperación de imágenes desde el dispositivo.
- Editor TFT: nuevo lienzo local, pincel izquierdo, borrador derecho, selector de color, limpiar lienzo, deshacer/rehacer hasta 20 cambios del fotograma actual. No se escribe en HID al dibujar. La historia se reinicia al cambiar de fotograma o diseño.
- Auditoría opcional de macros antes y después del reset global por USB/2.4 GHz. No se escribe en los slots de macros durante la auditoría. El resultado depende del hardware; si la lectura previa falla, se cancela antes del reset. BLE aún no admite lectura macro.
- Limpieza del borrador de macros local, sin borrar el slot físico.
- Pruebas simuladas de los resets parciales en los tres transportes y del borrado TFT. MSVC y hardware pendientes. La administración avanzada de perfiles, grabación de macros y migración GDIEngine no se completaron en esta versión.

## v0.1.23 (experimental)

- Permite reasignar el botón físico izquierdo conservando al menos un botón pulsable con clic izquierdo por perfil.
- Rechaza macros mientras se pulsa en la rueda.
- Pruebas simuladas de los tres transportes y protección de atajos CLI.

- Protección dinámica del clic izquierdo por perfil, comprobada contra D0 actual antes de escribir, incluso en los atajos CLI. Los siete controles son editables; la rueda no cuenta como botón pulsable de respaldo.
- Se rechazan macros mientras se pulsa en las dos direcciones de rueda, como en el software oficial.
- La compilación MSVC y la validación física de estos cambios siguen pendientes.

## v0.1.22 (experimental)

- Completa D3 doble clic y botón como rueda; nueve acciones oficiales.
- Corrige validación de frecuencia en BLE sin cambiar encapsulado.
- Añade matriz de asignaciones, selector HID, captura de atajos y rapid-fire editable.
- Límite GIF 194, edición de fotogramas, transformaciones y archivos locales.
- Edición visual básica de macros y archivos locales.
- Importación/exportación de parámetros D3 con revisión antes de escritura.
- Pendientes: MSVC, hardware, GDIEngine y funciones avanzadas (ver auditoría).

# Historial de cambios

- D3: intervalo doble clic y botón como rueda (1–255). Bluetooth conserva el código de frecuencia no configurable aunque sea desconocido; USB y receptor mantienen sus validaciones.
- Botones: nueve acciones adicionales, matriz en lista de los siete controles, tres selectores HID, captura de atajos Win32 (Ctrl/Alt/Shift + tecla admitida), edición de rapid-fire. Mantiene clic izquierdo protegido.
- TFT: hasta 194 cuadros según el descriptor; navegación, reproducción/pausa, añadir, duplicar, quitar, reordenar, girar y espejo. Archivos locales `.ajt` contienen cuadros RGB888 y retardo, no firmware.
- Macros: lista de eventos, añadir/quitar/reordenar, guardar/abrir archivos `.ajm` de 256 bytes. Escritura sigue siendo experimental, USB/2.4 GHz y con relectura. No se borra un slot vacío ni se introducen eventos no identificados.
- Parámetros: exportar/importar borrador D3 en `.ajp`, sin cambiar el perfil de destino ni escribir hasta Aplicar cambios. No es un respaldo completo de DPI, botones o macros.
- Migración GDIEngine, grabación de macros, movimientos de ratón y respaldo completo de perfiles aún pendientes. Compilación MSVC y pruebas físicas pendientes.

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
- Campos D3 adicionales en diagnóstico, exclusivamente de lectura.
- Constructor de preparación A5 y bloques 25 RGB565 fuera de línea, aún sin envío al hardware. No se habilita borrado ni actualización de firmware.
- Auditoría estática y pruebas de regresión del núcleo actualizadas. MSVC y hardware pendientes; `build.yml` sin cambios.

## 0.1.18

- Instalación en `%ProgramFiles%\AJ159APEXControl`, con elevación UAC solo para el instalador y el desinstalador.
- Accesos directos comunes en escritorio y menú Inicio; registro de desinstalación en HKLM. Muestra la ruta instalada y elimina ambos accesos al desinstalar.
- Conserva la tarea de reloj de la cuenta del escritorio con privilegios mínimos, incluso cuando se usan otras credenciales para elevar el instalador.
- Auxiliar de desinstalación en carpeta protegida, con limpieza programada al reiniciar. Sin migración de AppData.

## 0.1.17

- Habilita Common Controls v6 mediante el manifiesto integrado, sin modificar la elevación UAC.
- Solicita esquinas redondeadas DWM en la ventana principal, los editores y el instalador; Windows 10 conserva su marco nativo.
- Comparte la fuente de mensajes del sistema en ventana e instalador; mantiene Segoe UI en los editores y el diagnóstico monoespaciado. Ajusta el espaciado y los textos.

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

## 0.1.9

- Permite ampliar la tabla DPI de 06 a 08 al activar los niveles 7 y 8, con verificación y protección del nivel activo.
- Regresión de activación, desactivación, checksum, preservación de bytes y relectura simulada en los tres transportes.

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

## v0.1.21

- Siete controles físicos visibles, seis editables; clic izquierdo protegido. Rueda arriba/abajo en slots 14/15, con acciones originales disponibles. Confirmación experimental antes de escribir la rueda.
- Mapeo contrastado con la matriz oficial APEX y la captura D0 de fábrica. Pruebas simuladas, sin validación física.

## v0.1.20

- Suspensión editable con teclado en segundos: 0, 20 o múltiplos de 60 hasta 3600. Los valores existentes desconocidos se conservan si no se modifican. La validación del borrador no realiza I/O.
- Macros internas: 20 slots declarados, editor textual de códigos HID, pulsación/liberación y retardo; lectura doble y escritura con relectura experimental por USB/2.4 GHz. Movimientos y otros eventos desconocidos se preservan sin editar; no se escribe una macro vacía. Asignación desde Editar botones, con tres modos de repetición.
- Cuenta regresiva 1–99 s y asignación a botón, experimental sin relectura. BLE no habilitado para estas nuevas funciones.
- Nuevas acciones multimedia, navegador y aplicaciones. Se conserva la protección del clic izquierdo y el método de escritura D0 anterior.
- Sin cambios en firmware, automatización de reloj, instalador ni workflow. No se integró GDIEngine en esta revisión; el decodificador usa una biblioteca del sistema, no una dependencia redistribuible externa.

Consulta [AUDITORIA_V0.1.20.md](docs/AUDITORIA_V0.1.20.md) para evidencia, límites y pruebas. Esta versión no está validada físicamente ni compilada con MSVC en el entorno de desarrollo.

## v0.1.19

- Contraste de la ingeniería inversa existente con los descriptores AJ159 APEX del configurador oficial 2.1.94.
- DPI 50–42000 en pasos de 50; ocho niveles y ejes independientes conservados.
- Suspensión normal Bluetooth/2.4 GHz: desactivada, 20 segundos (observado) y 1–60 minutos.
- Botón Información TFT y comando `--tft-info`: consulta AD directa a la base, incluso sin mouse conectado. Versiones TFT/flash en formato entero bruto.
- Diagnóstico D3 ampliado con campos recuperados; no habilita escrituras sobre funciones no confirmadas para este modelo.
- Módulo `TftImage` de construcción y transferencia de paquetes RGB565, con editor desde v0.1.20; el usuario confirmó funcionamiento general de TFT en v0.1.24.
- Sin actualización de firmware, borrado de flash, servicios adicionales ni cambios en la automatización del reloj o el flujo de compilación.

Los límites nuevos y la consulta AD están pendientes de pruebas físicas. Consulta [AUDITORIA_AJAZZ_2.1.94.md](docs/AUDITORIA_AJAZZ_2.1.94.md).

Consulta [CHANGELOG.md](CHANGELOG.md) para el historial completo.
