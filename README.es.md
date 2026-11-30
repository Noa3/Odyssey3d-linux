<p align="center">
  <img src="docs/img/readme/es/banner.svg" width="960" alt="SpatialHub: 3D sin gafas en Linux para el Samsung Odyssey 3D. ShaderHub: sombreadores y generación de cuadros en cualquier pantalla.">
</p>

[English](README.md) · **Español**

Samsung solo publica su programa para Windows. Este es un programa hecho desde cero en C++ y Vulkan para **Linux**:
maneja el Odyssey 3D (G90XF) sin gafas y, en cualquier otra pantalla, pone sombreadores y generación de cuadros sobre
tus juegos.

<p align="center"><img src="docs/img/readme/es/videos.svg" width="960" alt="Nuevo: los vídeos llevan reescalado con FSR 1, generación de cuadros hasta x4, ShaderBeam y efectos de ReShade"></p>

Cualquier vídeo a pantalla completa, en el navegador o en un reproductor: sin configurar nada, y cada cosa con su interruptor.

## Cómo funciona

<p align="center"><img src="docs/img/readme/es/how.svg" width="960" alt="Juego o vídeo, profundidad, dos vistas, tramadas para la lente, tus ojos"></p>

Pones un juego o un vídeo a pantalla completa y lo demás pasa solo. Al salir, todo se vuelve a apagar.

## La profundidad sale del propio juego

<p align="center"><img src="docs/img/readme/es/depth.svg" width="960" alt="Tiempo por mapa de profundidad: la del propio juego, de 6 a 8 ms; una red neuronal, de 11 a 13 ms; la imagen sola, de 8,5 a 14 ms"></p>

La mayoría de los conversores de 2D a 3D adivinan la profundidad mirando la imagen. Este lee la que el juego ya
dibuja: la geometría real, estable y sin cargar ningún modelo. No depende de DLSS ni de una marca de tarjeta. Cuando
un juego no la da, y en los vídeos, entra la red sola.

<p align="center"><img src="docs/img/readme/game-and-depth.png" width="960" alt="Un cuadro de un juego y la profundidad leída de él"></p>
<p align="center"><sub>Cyberpunk 2077 y la profundidad leída de él. Lo claro es lo cercano: el interior del coche; la calle queda lejos.</sub></p>

<p align="center"><img src="docs/img/readme/dlss-and-use.png" width="960" alt="La profundidad que recibe DLSS y la leída sin DLSS, lado a lado"></p>
<p align="center"><sub>Raji: la profundidad que el juego le da a DLSS (izquierda) y la leída sin DLSS (derecha). Difieren un 0,02 %.</sub></p>

## Dos caras, un programa

<p align="center"><img src="docs/img/readme/es/faces.svg" width="960" alt="SpatialHub en el Odyssey 3D, ShaderHub en cualquier otra pantalla"></p>

El panel sabe en qué pantalla está: azul y con los controles del 3D en el Odyssey, rojo y sin ellos en las demás.

<p align="center"><img src="docs/img/readme/es/panel-spatialhub.png" width="960" alt="El panel en el monitor 3D"></p>
<p align="center"><img src="docs/img/readme/es/panel-shaderhub.png" width="960" alt="El panel en una pantalla normal"></p>

Sobre un juego, una pastilla pequeña te da los interruptores sin quitarle el foco al juego:

<p align="center">
  <img src="docs/img/readme/es/pill-spatialhub.png" width="470" alt="La pastilla en el monitor 3D">
  <img src="docs/img/readme/es/pill-shaderhub.png" width="470" alt="La pastilla en una pantalla normal, con el modo rendimiento puesto">
</p>

Además: un panel en 7 idiomas, ajustes por juego, las opciones de lanzamiento de Steam escritas por ti y
actualizaciones desde este repositorio.

## Instalar

Arch / CachyOS:

```bash
sudo pacman -S --needed cmake gcc pkgconf git glfw openssl libpng freetype2 vulkan-icd-loader vulkan-headers spirv-headers glslang wayland plasma-wayland-protocols libpipewire systemd-libs mpv onnxruntime-cuda cuda cudnn
```

```bash
git clone https://github.com/the-cave-dweller/SpatialHub.git && cd SpatialHub && ./install.sh
```

```bash
odysseyvk doctor
```

Con una tarjeta de AMD, cambia `onnxruntime-cuda cuda cudnn` por `onnxruntime-rocm`. La orden y el servicio se siguen
llamando `odysseyvk`, el nombre del proyecto hasta la v1.18.

## Qué funciona y dónde

| | |
|---|---|
| **Escritorio** | KDE Plasma con Wayland: todo. En los demás, `odysseyvk entorno` dice qué funciona. [Detalles](docs/ESCRITORIOS.md) |
| **Tarjeta gráfica** | Hecho y probado en NVIDIA. En AMD, la lectura de la profundidad del juego está probada con el controlador de AMD en una escena de prueba, aún no con juegos de verdad |
| **Monitor 3D** | Samsung Odyssey 3D G90XF. Para otro monitor 3D sin gafas, el panel tiene un botón para pedirlo |
| **Windows y macOS** | Todavía no. El código se está preparando: [Windows](docs/PORT-WINDOWS.md), [macOS](docs/PORT-MAC.md) |

Las cifras de arriba se midieron en una RTX 4090 y una RTX 5080. Cómo se midieron está en [CAMBIOS.md](CAMBIOS.md).

## Más

- [Referencia completa](docs/REFERENCIA.md): cada función, ajuste y atajo.
- [Manual completo](docs/GUIA.md) · [Guía corta en inglés](docs/GUIDE.md) · [Cambios](CAMBIOS.md)
- [La profundidad del juego sin DLSS](docs/PROFUNDIDAD-FSR.md): cómo se lee y qué se midió.

## Créditos

Hecho sobre el trabajo de [macdissey-3d](https://github.com/Fulviuus/macdissey-3d) y
[Linux_3D_SBS_Player](https://github.com/m-j-tilley/Linux_3D_SBS_Player), con
[Depth Anything V2](https://github.com/DepthAnything/Depth-Anything-V2), [YuNet](https://github.com/opencv/opencv_zoo),
el [Blur Busters CRT Beam Simulator](https://github.com/blurbusters/crt-beam-simulator) según lo adaptó
[ShaderBeam](https://github.com/mausimus/ShaderBeam), y el aspecto y la letra de
[vkDaedalus](https://github.com/Daaboulex/vkDaedalus) ([Barlow](https://github.com/jpt/barlow), SIL OFL 1.1).
La lista entera está en la [referencia](docs/REFERENCIA.md). Licencia MIT.

Los dibujos y las capturas de esta página se hacen con `python3 tools/graficos-readme.py`.
