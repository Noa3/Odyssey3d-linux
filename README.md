<p align="center">
  <img src="docs/img/readme/banner.svg" width="960" alt="SpatialHub: glasses-free 3D on Linux for the Samsung Odyssey 3D. ShaderHub: shaders and frame generation on any display.">
</p>

**English** · [Español](README.es.md)

Samsung only ships software for Windows. This is a from-scratch C++/Vulkan program for **Linux** that drives the
Odyssey 3D (G90XF) without glasses and, on any other display, puts shaders and frame generation over your games.

<p align="center"><img src="docs/img/readme/videos.svg" width="960" alt="New: videos get FSR 1 upscaling, frame generation up to x4, ShaderBeam and ReShade effects"></p>

Any fullscreen video, in the browser or a player: nothing to set up, and each piece has its own switch.

## How it works

<p align="center"><img src="docs/img/readme/how.svg" width="960" alt="Game or video, depth, two views, woven for the lens, your eyes"></p>

Put a game or a video in fullscreen and the rest happens by itself. When you leave, everything turns off again.

## The depth comes from the game itself

<p align="center"><img src="docs/img/readme/depth.svg" width="960" alt="Time per depth map: the game's own depth 6 to 8 ms, a neural network 11 to 13 ms, the picture alone 8.5 to 14 ms"></p>

Most 2D-to-3D converters guess the depth from the picture. This one reads the depth the game already draws: the real
geometry, steady, with no AI model to load. Nothing in it is tied to DLSS or to one GPU brand. When a game doesn't
give it, and for videos, the network takes over by itself.

<p align="center"><img src="docs/img/readme/game-and-depth.png" width="960" alt="A game frame and the depth read from it"></p>
<p align="center"><sub>Cyberpunk 2077 and the depth read from it. Bright is near: the car's cabin; the street is far.</sub></p>

<p align="center"><img src="docs/img/readme/dlss-and-use.png" width="960" alt="The depth DLSS receives and the one read without DLSS, side by side"></p>
<p align="center"><sub>Raji: the depth the game hands to DLSS (left) and the one read without DLSS (right). They differ by 0.02 %.</sub></p>

## Two faces, one program

<p align="center"><img src="docs/img/readme/faces.svg" width="960" alt="SpatialHub on the Odyssey 3D, ShaderHub on any other display"></p>

The panel knows which display it is on: blue with the 3D controls on the Odyssey, red without them anywhere else.

<p align="center"><img src="docs/img/readme/panel-spatialhub.png" width="960" alt="The panel on the 3D monitor"></p>
<p align="center"><img src="docs/img/readme/panel-shaderhub.png" width="960" alt="The panel on a normal display"></p>

Over a game, a small pill gives you the switches without taking the game's focus:

<p align="center">
  <img src="docs/img/readme/pill-spatialhub.png" width="470" alt="The pill on the 3D monitor">
  <img src="docs/img/readme/pill-shaderhub.png" width="470" alt="The pill on a normal display, with performance mode on">
</p>

Also: a panel in 7 languages, settings per game, Steam launch options written for you, and updates from this repository.

## Install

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

With an AMD card, swap `onnxruntime-cuda cuda cudnn` for `onnxruntime-rocm`. The command and the service are still
called `odysseyvk`, the project's name until v1.18.

## What works where

| | |
|---|---|
| **Desktop** | KDE Plasma on Wayland: everything. On others, `odysseyvk entorno` tells you what works. [Details](docs/ESCRITORIOS.md) |
| **Graphics card** | Built and tested on NVIDIA. On AMD, reading the game's depth is tested with AMD's driver on a test scene, not yet with real games |
| **3D monitor** | Samsung Odyssey 3D G90XF. For another glasses-free 3D monitor, the panel has a button to request it |
| **Windows and macOS** | Not yet. The code is being prepared: [Windows](docs/PORT-WINDOWS.md), [macOS](docs/PORT-MAC.md) |

The figures above were measured on an RTX 4090 and an RTX 5080. How they were measured is in [CAMBIOS.md](CAMBIOS.md).

## More

- [Full reference](docs/REFERENCE.md): every feature, setting and shortcut.
- [Short guide](docs/GUIDE.md) · [Manual completo](docs/GUIA.md) · [Changes](CAMBIOS.md)
- [The game's depth without DLSS](docs/PROFUNDIDAD-FSR.md): how it is read and what was measured (Spanish).

## Credits

Built on the work of [macdissey-3d](https://github.com/Fulviuus/macdissey-3d) and
[Linux_3D_SBS_Player](https://github.com/m-j-tilley/Linux_3D_SBS_Player), with
[Depth Anything V2](https://github.com/DepthAnything/Depth-Anything-V2), [YuNet](https://github.com/opencv/opencv_zoo),
the [Blur Busters CRT Beam Simulator](https://github.com/blurbusters/crt-beam-simulator) as adapted in
[ShaderBeam](https://github.com/mausimus/ShaderBeam), and the look and typeface of
[vkDaedalus](https://github.com/Daaboulex/vkDaedalus) ([Barlow](https://github.com/jpt/barlow), SIL OFL 1.1).
The full list is in the [reference](docs/REFERENCE.md#credits). MIT license.

The drawings and screenshots on this page are made with `python3 tools/graficos-readme.py`.
