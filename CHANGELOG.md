# Historial de cambios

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
