# Portar a macOS: el mapa

Estado: **preparado, nada escrito** (v1.18). El programa sigue siendo solo de Linux. Esta guía acompaña a
[PORT-WINDOWS.md](PORT-WINDOWS.md), que explica cómo está partido el código; aquí va lo que es distinto en macOS.

## La diferencia con Windows: macOS es POSIX

Lanzar procesos, los ficheros, el puerto serie y las rutas del usuario funcionan igual que en Linux. Por eso hay una
tercera carpeta:

| Dónde | Qué es | Líneas |
|---|---|---|
| `src/posix/` | Lo que Linux y macOS comparten: el protocolo de la lente por su puerto serie (`lens.cpp`) y lanzar un programa suelto (`plataforma.cpp`) | 277 |
| `src/linux/` | Lo que es solo de Linux (12 ficheros) | 5 033 |
| `src/mac/` | No existe todavía: los mismos nombres que `src/linux` | — |

`CMakeLists.txt` en macOS se detiene diciendo qué falta. Windows no usa `src/posix`: allí `lens` y `plataforma` van enteros.

## Qué sería cada pieza en macOS

| Interfaz | En Linux | En macOS | Dificultad |
|---|---|---|---|
| `plataforma.h` | `/proc`, `xdg-open` | `_NSGetExecutablePath`, `open`, `libproc` (`proc_name`); `lanzarSuelto` ya sirve | baja |
| `lens.h` (dar con el puerto) | `/sys/class/tty` | recorrer IOKit por VID/PID hasta `/dev/cu.usbmodem*`; el resto ya sirve | baja |
| `notify.h`, `bandeja.h` | D-Bus | `UNUserNotificationCenter`, `NSStatusItem` | baja |
| `atajos.h` | KGlobalAccel | `RegisterEventHotKey` (Carbon) | baja |
| `overlay.h` | wlr-layer-shell | `NSPanel` que no se activa, en un nivel de ventana alto | media |
| `capture.h` | PipeWire | ScreenCaptureKit (macOS 12.3 o más); entrega `IOSurface`, que entra en Vulkan por `VK_EXT_metal_objects` | media |
| `wm.h` | protocolo de KWin | la API de Accesibilidad (`AXUIElement`) y `CGWindowList` | media: no todo lo que hace KWin se puede |
| `mpris.h` | MPRIS | no hay API pública para mandar sobre el reproductor de otro programa; queda simular la tecla de pausa | media |
| `camera.h` | V4L2 | AVFoundation | media |
| `ircam.h` | controles de extensión de UVC | no hay API pública: peticiones de control USB por IOKit | alta, sin medir |
| `scaler.h` | orden SCSI (`SG_IO`) | no hay equivalente directo: IOKit (`SCSITaskUserClient`) y, si el sistema ya tomó el aparato como disco, puede no dejar | alta, sin medir |

Todo eso es Objective-C++ (`.mm`) salvo `plataforma` y `lens_puerto`.

## Lo que el código común da por hecho y en macOS no existe

Contado el 28-nov en `src/*.cpp` y `src/*.h` (fuera de las carpetas de plataforma). Es lo que hay que pasar por
`plataforma.h` o por una interfaz antes de que compile en macOS; es el mismo paso 2 de la guía de Windows:

| Qué | Dónde aparece |
|---|---|
| `/proc` (procesos, sus variables, su memoria) | 16 ficheros: `main.cpp` 5, `vkview.cpp` 3, `util.cpp` 3, `capasajenas.cpp` 3 y otros |
| `/sys` (tarjetas, pantallas y su EDID, USB) | 9 ficheros: `util.cpp` 5, `pantallas.h` 3, `puerto3d.h` 3 y otros |
| D-Bus (`sd-bus`) | `preferencias.cpp` 13 (portapapeles y portales), `bususuario.h` |
| Wayland directo | `vkview.cpp` 24, `main.cpp` 10 |
| `systemctl` y `pkexec` | `main.cpp` 17 (el servicio, instalar, volver de versión) |
| `fopen` con la `e` de glibc | 42 veces en 14 ficheros: a comprobar si la libc de macOS la admite |

Lo que sí sirve tal cual: `fork`/`exec`/`waitpid`, los ficheros POSIX y las rutas bajo la carpeta del usuario.

## Vulkan en macOS

No hay Vulkan nativo: va sobre Metal con MoltenVK.

- El programa pide Vulkan 1.3. Las versiones recientes de MoltenVK dicen cubrirlo; **sin medir** (`odysseyvk vkprobe`).
- Extensiones que usa y que en macOS no existen: `VK_EXT_external_memory_dma_buf`, `VK_EXT_image_drm_format_modifier`,
  `VK_KHR_external_memory_fd`, `VK_KHR_external_semaphore_fd`, `VK_EXT_pci_bus_info`. Son las de la captura y las de
  elegir tarjeta: la captura entra por otro camino (arriba) y lo de las tarjetas sobra en un Mac.
- Los sombreadores propios son de fragmentos (4) y de vértices (3): no hay de geometría, que es lo que MoltenVK no tiene.

## Lo que macOS pide y Linux no

- **Permisos**: grabar la pantalla (captura), Accesibilidad (ventanas) y, según cómo se hagan, los atajos. Se conceden
  a una aplicación firmada: el programa tiene que ir como `.app`.
- **El servicio**: un agente de `launchd` en lugar de systemd.

## Lo que no tiene sentido o no se sabe

- **El 3D del monitor**: Samsung solo da programa para Windows. La lente es un puerto serie y debería responder; el
  modo 3D del scaler y la cámara de infrarrojos son los dos puntos sin medir de la tabla. Nadie ha comprobado que el
  monitor entre en 3D desde un Mac.
- **Los juegos**: en macOS no hay Proton, gamescope ni MAKO, y la capa de profundidad de DLSS no tiene dónde engancharse.
  Lo que queda con sentido es **ShaderHub** (sombreadores sobre una ventana) y el 3D de vídeo y de conversión.

## Dónde se puede probar

| Dónde | Sirve para | No sirve para |
|---|---|---|
| Una máquina virtual de macOS en un PC | compilar, las pruebas sin tarjeta, el panel pintado en CPU | el visor: sin aceleración no hay Metal y MoltenVK no arranca; los aparatos del monitor |
| Las máquinas de macOS de GitHub Actions (son Mac de verdad; gratis en un repositorio público) | compilar y las pruebas en cada subida | nada con pantalla; si dan Metal está **sin medir** |
| Un Mac de verdad | todo lo de ShaderHub | el 3D, si el monitor no está conectado a él |

Dos avisos sobre la máquina virtual en un PC:

- La licencia de macOS solo permite instalarlo y virtualizarlo en ordenadores de Apple.
- Hay un proyecto de la comunidad (`qemux/qemu-macos`, con «Reims») que dice dar aceleración a un macOS invitado sobre
  Vulkan del anfitrión. **Sin probar**; si funcionara, cambiaría la primera fila.

## Orden propuesto

1. (hecho) `src/posix` con lo compartido, y CMake que distingue macOS.
2. El paso 2 de Windows: pasar por `plataforma.h` lo de la tabla de arriba. Sirve a los dos ports.
3. `src/mac/plataforma.cpp` y `lens_puerto.cpp`, y que compilen las pruebas sin tarjeta en una máquina de macOS.
4. `capture`, `overlay` y `wm` para ShaderHub: necesita un Mac con Metal.
5. El 3D, solo si alguien con el monitor y un Mac mide `scaler` e `ircam`.
