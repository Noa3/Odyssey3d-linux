# Portar a Windows: el mapa

Estado: **primer paso hecho** (v1.18). El programa sigue siendo solo de Linux; lo que cambia es que la parte que habla con
el escritorio y con los aparatos está separada y contada, para que un port sepa qué tiene que escribir.

## Cómo está partido el código

| Dónde | Qué es | Para otra plataforma |
|---|---|---|
| `src/*.h` de plataforma | Las interfaces: `wm.h`, `capture.h`, `overlay.h`, `atajos.h`, `notify.h`, `bandeja.h`, `mpris.h`, `camera.h`, `lens.h`, `scaler.h`, `ircam.h`, `plataforma.h` | Se quedan como están: son el contrato |
| `src/linux/` | Sus implementaciones de Linux (12 ficheros) | Una carpeta hermana (`src/windows/`) con los mismos nombres |
| `src/posix/` | Lo que Linux comparte con macOS: casi toda la lente y el lanzar programas ([PORT-MAC.md](PORT-MAC.md)) | No sirve en Windows: allí `lens` y `plataforma` van enteros |
| El resto de `src/` | Código común | Parte no toca el sistema; parte todavía lo llama por su cuenta (abajo) |

`CMakeLists.txt` elige la carpeta con `PLAT` y, fuera de Linux, se detiene diciendo qué implementaciones faltan.

## Qué hace cada pieza y qué sería en Windows

| Interfaz | En Linux (`src/linux`) | En Windows |
|---|---|---|
| `wm.h` — las ventanas: cuál está a pantalla completa, activarla, mandarla debajo, a otra salida | protocolo de ventanas de KWin (Wayland) | `EnumWindows`, `SetWindowPos`, `SetForegroundWindow`, ganchos de foco |
| `overlay.h` — la tarjeta, el panel y el velo encima de todo, sin tomar el foco | wlr-layer-shell | ventana `WS_EX_LAYERED \| WS_EX_TOPMOST \| WS_EX_NOACTIVATE` |
| `capture.h` — los cuadros de una ventana | PipeWire (DMA-BUF o memoria) | Windows Graphics Capture; entrega texturas de Direct3D 11 que hay que compartir con Vulkan (`VK_KHR_external_memory_win32`) |
| `atajos.h` — atajos globales | KGlobalAccel por D-Bus | `RegisterHotKey` |
| `notify.h`, `bandeja.h` — avisos y bandeja | D-Bus (notificaciones, StatusNotifierItem) | `Shell_NotifyIcon` |
| `mpris.h` — pausar y reanudar el reproductor | MPRIS por D-Bus | `GlobalSystemMediaTransportControls` |
| `camera.h`, `ircam.h` — la cámara de ojos | V4L2 y sus controles de extensión | Media Foundation; los controles de la IR, por `IKsControl` |
| `lens.h` — la placa de la lente | puerto serie (`/dev/ttyACM0`) | puerto COM |
| `scaler.h` — el modo 3D del monitor | orden SCSI (`SG_IO`) | `IOCTL_SCSI_PASS_THROUGH` |
| `plataforma.h` — procesos, abrir direcciones, el propio ejecutable | `fork`/`exec`, `xdg-open`, `/proc` | `CreateProcess`, `ShellExecute`, `GetModuleFileName` |

Con el SDK oficial de la plataforma del monitor (LeiaSR; se pide a Leia, no es de descarga pública) `lens`, `scaler`,
`camera`, `ircam` y la calibración se podrían sustituir por sus llamadas: es la vía corta para el 3D en Windows.

## Lo que sirve tal cual

El dibujado (Vulkan y GLFW), la trama y los efectos (los sombreadores y el compilador de ReShade), la red de profundidad
(ONNX Runtime), la interfaz (se pinta con código propio) y la lógica de Steam. Medido al hacer el primer paso: 61 ficheros
de `src/` (17 500 líneas de 52 800) no llaman a nada de la plataforma.

## Lo que aún llama al sistema desde el código común

Contado el 28-nov (llamadas a procesos, a `/proc` y `/sys`, a ficheros POSIX y a D-Bus fuera de `src/linux`). Es la lista
de lo que queda por pasar por `plataforma.h` o por una interfaz propia:

| Fichero | Lo que hace por su cuenta |
|---|---|
| `preferencias.cpp` | lanzar programas (instalar, actualizar, Steam), ficheros POSIX, D-Bus del portapapeles |
| `main.cpp` | el servicio: procesos (lanzar y recoger el visor), señales, `/proc` |
| `vkview.cpp` | la región de entrada de su ventana (Wayland), lanzar el panel, `/proc` |
| `efectos.cpp`, `efectos_fuentes.cpp`, `mako.cpp`, `mako_instalar.cpp`, `fgvideo.cpp` | bajar y descomprimir (`curl`, `tar`), lanzar el generador de cuadros |
| `integraciones.cpp`, `util.cpp`, `monitor.cpp`, `pantallas.h`, `informe.h`, `capasajenas.cpp` | leer `/sys` y `/proc` (tarjetas, pantallas, USB, variables de un proceso) |

## Lo que no tiene equivalente directo

- **La profundidad de DLSS** (`capa/odysseyvk_capa.cpp`): es una capa de Vulkan que funciona porque Proton traduce el juego
  a Vulkan. En Windows los juegos van por Direct3D: haría falta otro gancho.
- **MAKO, gamescope, Neural Forge y la línea de Steam con variables**: son de Linux.
- **El servicio de systemd, el instalador y la actualización**: hay que rehacerlos.

## Orden propuesto

1. (hecho) Separar las implementaciones y abrir `plataforma.h`.
2. Pasar por `plataforma.h` lo que queda en la tabla de arriba, fichero a fichero, sin cambiar nada en Linux.
3. `src/windows/`: primero `plataforma`, `wm`, `overlay` y `capture`, con el visor plano (ShaderHub) como primera meta:
   no necesita ni lente ni cámara.
4. El 3D en Windows, sobre el SDK de LeiaSR si se consigue.

`tools/prueba_plataforma.cpp` es el contrato de `plataforma.h`: lo que tiene que pasar la implementación de cada plataforma.
