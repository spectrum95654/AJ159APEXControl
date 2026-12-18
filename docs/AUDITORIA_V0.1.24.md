# Auditoría de pendientes y validación física

Base v0.1.23. Se mantienen los transportes existentes y la protección de clic izquierdo pulsable por perfil. La versión no es una migración gráfica completa.

| Punto | Estado |
|---|---|
| Reset global | Existente; no alterado |
| Reset por USB, 2.4 GHz, BLE | Existente; nuevas pruebas parciales simuladas |
| Reset individual | Implementado con 50 y D0 |
| Reset todos DPI | Implementado con 54, perfil activo y colores preservados |
| Reset parámetros | Implementado con 53, campos conocidos, frecuencia y perfil preservados |
| Borrado TFT | Implementado experimental AC; confirmación de aceptación, alcance físico pendiente |
| Auditoría macros tras reset | Opcional USB/2.4 GHz; falta ejecutar en hardware |
| Restricciones | Último clic izquierdo pulsable y macro mantener en rueda ya protegidos; auditoría exhaustiva pendiente |
| Perfiles/capas | Selección existente; copiar/exportar perfil completo pendiente |
| TFT | Lienzo/pincel/borrador/colores/historial implementados; exportación PNG/GIF y biblioteca integrada pendientes |
| Macros | Limpiar borrador local implementado; grabación/eventos adicionales/biblioteca integrada pendientes |
| GDIEngine | No se ha incorporado la dependencia; código fuente actual no disponible en este entorno |
| MSVC x64 y hardware | Pendientes |

## Prueba física propuesta

1. Guardar parámetros, diseños y macros importantes; no existe lectura de respaldo de imágenes TFT. Cerrar AJAZZ oficial.
2. En cada transporte, modificar un botón lateral, restaurarlo, confirmar D0 y comprobar el clic real. Probar rueda arriba/abajo y protección del último clic izquierdo. No cambiar el transporte durante una escritura.
3. Modificar valores y colores DPI, restaurar solo DPI y verificar que los valores X/Y regresen a fábrica, colores persistan y los demás perfiles no cambien.
4. Cambiar parámetros D3 conocidos, restaurarlos y verificar frecuencia/perfil/otros bytes sin cambios.
5. Con una macro de prueba guardada, realizar reset global con auditoría opcional USB o 2.4 GHz. Registrar si los slots quedan iguales, cambian o se vacían. No ejecutar solo para comprobar si hay información importante sin respaldo.
6. Con diseños locales de respaldo y aceptación del riesgo, borrar imágenes TFT desde la base USB. Mantener conectada hasta finalizar; comprobar reloj, imágenes, animaciones y mouse. Si AC falla, no repetir sin diagnóstico.
7. Compilar MSVC x64 y verificar editores, foco, dibujo y cierres durante operaciones. Las pruebas C++ de Linux no compilan las ventanas Win32.
