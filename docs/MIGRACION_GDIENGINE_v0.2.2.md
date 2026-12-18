# Migración GDIEngine — v0.2.2

Base: AJ159APEXControl v0.2.1. Motor de referencia: GDIEngine v0.8.45 entregado por el autor. GitHub Actions sigue recuperando main y registrando el commit. CMake exige el target estático y enlaza aplicación e instalador; no se incluye el código del motor.

## Cambios

- Botones: GDIGrid, dibujo GDIEngine, siete puntos seleccionables, categorías, edición contextual, HEX avanzado, restauración y deshabilitación. Selección local; las verificaciones D0/D3 siguen en el núcleo.
- Macros: tabla de eventos, editar, añadir, quitar, mover, copiar y pegar texto, abrir/guardar AJM. La grabación automática y otros eventos no identificados no se añaden en esta versión.
- Diagnóstico: tabla con visualización por fragmentos; exportación TXT conserva el contenido íntegro.
- Cuenta regresiva, confirmaciones con propietario, estados e instalador: controles del motor. Los avisos sin propietario, diálogos de archivo y UAC permanecen del sistema. Se conserva Win32, plantillas RC de disposición, GDI para copiar píxeles y GDI+ para decodificar imágenes. El adaptador mantiene recuperación de controles de plantilla si falla su creación.
- No se modifican paquetes, transportes, reset, automatización del reloj, ni lógica de transmisión TFT.

## Archivos eliminados

- `include/NativeUi.h`
- `src/NativeUi.cpp`

Si se superpone el ZIP de cambios (o el completo) a un repositorio existente, los archivos ausentes no se eliminan automáticamente. Desde la raíz del proyecto:

```bat
git rm --ignore-unmatch include/NativeUi.h src/NativeUi.cpp
```

## Validación

Linux: CMake Release, CTest 2/2 suites (protocol_tests, button_editor_tests). Motor de referencia: 28/28 pruebas portátiles. No se ejecutó la interfaz Windows ni el instalador; faltan compilación MSVC x64, validación visual, DPI, consumo y pruebas físicas. Probar selección por dibujo/tabla, edición de cada categoría, perfiles, scroll, cambio de transporte, tema, reset, edición macro, transferencia TFT y cierre durante transferencia. No se certifica aún una migración 100 % en ejecución.
