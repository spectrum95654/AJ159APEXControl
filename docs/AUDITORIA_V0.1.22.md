# Auditoría v0.1.22 — alcance de los 19 puntos aprobados

Base: v0.1.21, probada por el usuario. Referencia: JavaScript oficial AJAZZ 2.1.94, clases específicas del APEX. No se incorpora el backend oficial ni firmware. Se conservan los reportes HID, rutas, exclusión y comprobaciones de escritura existentes.

| Punto | Resultado en esta versión |
|---|---|
| 1 | D3 0E y 10, lectura/escritura validada a nivel de protocolo; 1–255. No activar campos ocultos de otros modelos. |
| 2 | Nueve acciones oficiales, con pruebas de aceptación y rechazo. |
| 3 | Lista sincronizada de siete controles físicos y sus asignaciones. No es todavía un dibujo interactivo del mouse. |
| 4 | Selectores del rango HID admitido 04–73, E0–E7. Los códigos sin etiqueta se muestran en HEX. |
| 5 | Control HOTKEY de Windows: Ctrl, Alt, Shift y tecla compatible (hasta tres códigos). Win y otras teclas mediante los selectores. |
| 6 | Repetición configurable: tecla, intervalo y cantidad (1–255). |
| 7 | Límite calculado de 194 fotogramas; prueba de construcción de paquete máximo. No se confirma capacidad física. |
| 8 | Ajuste proporcional ya existente, giro 90 grados y espejo por cuadro. Pendientes texto, recorte manual y dibujo. |
| 9 | Navegar, reproducir, pausar, añadir, duplicar, quitar y reordenar cuadros. |
| 10 | Guardar/abrir diseños .ajt mediante archivos locales. Pendiente gestor integrado de biblioteca. |
| 11 | Lista de eventos, edición textual existente, añadir/quitar y reordenar. |
| 12 | Pendiente grabador de macros. |
| 13 | Pendiente identificar y validar codificación de movimientos/otros eventos. |
| 14 | Guardar/abrir .ajm local; pendiente gestor integrado con nombres y carpetas. |
| 15 | Pendiente gestión integral de ocho perfiles; se conserva selección existente. |
| 16 | Exportar/importar parámetros generales D3 .ajp, sin escritura automática ni cambio de perfil. Pendiente copia integral D4/D0/macros. |
| 17 | Pendiente GDIEngine: no se dispone de su fuente en este entorno; se conserva Win32 existente. |
| 18 | Pruebas simuladas del núcleo; validación física requiere mouse y base. |
| 19 | Actualizado README y changelog. |

## Transportes

- USB 3151:4026, hasta 1000 Hz, sin batería. No se altera el encapsulado.
- Receptor 3151:5007, hasta 8000 Hz, batería. Se mantienen las rutas verificadas.
- BLE 3151:402C, batería, sin configuración de frecuencia. D3 ya no exige decodificar el byte 09; se conserva su valor. Las acciones experimentales de macro/cuenta regresiva continúan bloqueadas en BLE.
- TFT se comunica con la base de forma independiente del transporte del mouse.
- La lógica oficial no prueba por sí sola el encapsulado físico BLE; se conserva el obtenido por ingeniería inversa y validado anteriormente.

## Validación

Compilar núcleo con CMake/CTest; la GUI solo se compila con MSVC x64 y queda pendiente en esta entrega. No probar automáticamente escrituras HID, no actualizar firmware, no borrar flash ni quitar protección al clic izquierdo. Los archivos locales no realizan escrituras sin una acción explícita posterior.
