# Árbol de la aplicación

```text
cmake/                        plantillas de compilación
include/                      interfaces públicas por capa
  app/                        
  core/                       
  device/                     
  ui/                         
installer/                    instalador y desinstalador
  setup/                      
res/                          recursos e icono
src/                          
  app/                        arranque (main.cpp)
    automation/               tarea programada del reloj
    commands/                 órdenes de consola y diagnóstico
    window/                   ventana principal
      handlers/               eventos y comandos
      layout/                 distribución y tema
      status/                 detección, batería y estado
  core/                       
    backup/                   respaldo de perfiles
    decode/                   decodificación de reportes
    macro/                    codificación de macros
    protocol/                 protocolo del mouse
      apply/                  
      device/                 
      packets/                
      read/                   
      writes/                 
    reset/                    restauración
    tft/                      imágenes y envío a la base
  device/                     detección de dispositivos
    hid/                      transporte HID
  ui/                         
    common/                   utilidades de interfaz
    macro/                    editor de macros
      actions/                
      grid/                   
      record/                 
      text/                   
    page/                     base de las páginas
    settings/                 configuración
      buttons/                botones
      dpi/                    DPI y color
      general/                parámetros
      profiles/               perfiles y respaldos
    tft/                      editor de la pantalla
      actions/                
      canvas/                 
      files/                  
      text/                   
      thumbnails/             
      toolbar/                
tests/                        pruebas de protocolo y botones
```

## Compilar

Requiere MSVC x64, CMake 3.21 o superior y GDIEngine en `external/GDIEngine`.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
```
