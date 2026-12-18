# Migración GDIEngine v0.2.0 (preliminar)

## Integración

- Fuente comprobada localmente: ZIP GDIEngine-main entregado por el usuario, proyecto 0.8.45.
- Dependencia de compilación: `spectrum95654/GDIEngine`, `main`, checkout en `external/GDIEngine`.
- `add_subdirectory` + objetivo `GDIEngine` de tipo `STATIC_LIBRARY`, runtime MSVC /MT; módulos selectivos. No hay DLL propia del motor ni copia de sus fuentes dentro de este paquete.
- La rama `main` es mutable. CI registra el SHA exacto en el resumen y en `gdiengine-commit.txt`. Para una reproducción exacta, usar ese SHA.
- Studio y pruebas de desarrollo del motor desactivados en la compilación de la aplicación. Si el repositorio es privado, configurar `GDIENGINE_TOKEN` con acceso de lectura; el checkout público puede usar `github.token`.

## Cambios de UI

Ventana inicial 640 × 480 a 96 DPI con encabezado de 28 DIP, seis botones de navegación, selector de transporte y perfil. Los diálogos de recursos existentes son ahora páginas hijas con `DS_CONTROL` y desplazamiento de GDIEngine. Los controles se sustituyen antes de poblarlos: botones, combos con CB_*, sliders TBM_*, checkbox redondeado y campos de una línea. Se usa el selector de color modal del motor. Las listas y campos de varias líneas siguen siendo Win32. La cuenta regresiva, los cuadros de confirmación originales y el instalador siguen usando diálogos separados. No se ha dibujado aún la matriz visual de mouse aprobada ni reorganizado cada página según la maqueta definitiva.

El tema se guarda en `settings.ini`. La automatización de reloj, CLI y los archivos de protocolo siguen siendo los originales. Las páginas de mouse se reconstruyen si cambia el transporte o perfil observado; descartan borradores anteriores. Las operaciones de TFT bloquean cambio de página y cierre hasta terminar. Al ocultar la página TFT se detiene la reproducción local.

## Verificación y pendientes

- Núcleo portátil: CMake + CTest en Linux, sin cambios en Protocol.cpp, FactoryReset.cpp, Macro.cpp, TftImage.cpp, Hid.cpp ni sus encabezados.
- No se ejecutó MSVC ni el GUI en Windows ni se tuvo acceso al mouse/base en este entorno. No se asegura equivalencia visual ni de comportamiento hasta esas pruebas.
- Comprobar navegación y desplazamiento, foco por teclado, temas, DPI de Windows, cambio de perfil, pérdida/reconexión de transporte, transferencia y cancelación de cierre, los resets, reloj e instalador.
- Pendientes: editor definitivo, matriz visual, biblioteca de archivos, grabación de macros, exportación PNG/GIF, copia/exportación integral de perfiles, medición RAM/CPU y validación física. No se introducen cambios al protocolo para estos pendientes.
