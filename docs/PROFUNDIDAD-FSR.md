# La profundidad del juego sin DLSS: hacia FSR y las tarjetas de AMD

Estado (v1.18): **escrita y probada en NVIDIA; en AMD, probada la copia pero no con un juego.** Hasta ahora la capa de
Vulkan solo encontraba la profundidad del juego cuando el juego usaba DLSS, es decir, con una tarjeta de NVIDIA. Aquí
está cómo se lee también sin DLSS y con cualquier tarjeta, y lo que se midió por el camino.

## Por qué lo de DLSS no vale para FSR

Con Proton, DLSS corre como núcleos de CUDA que se lanzan por Vulkan (`vkCmdCuLaunchKernelNVX`), y la capa mira qué
imagen de profundidad les pasa el juego. Eso solo existe en NVIDIA. FSR son sombreadores de cómputo normales del juego
(Direct3D 12, que vkd3d-proton traduce a Vulkan): no hay un punto así donde engancharse.

## Lo que FSR sí deja ver

Leído en el código de AMD:

- FSR2 guarda la profundidad del juego en una textura suya, `FSR2_DilatedDepth`: `R32_FLOAT`, a la resolución de render.
  Es de color, no de profundidad: se copia sin más.
- FSR3 tiene la suya, `FSR3UPSCALER_DilatedDepth` (este nombre sale de un resumen del fichero, no de su texto literal).
- El nombre se lo pone siempre (`SetName` en su parte de Direct3D 12, sin `#ifdef`).

## Lo medido el 28-nov (Cyberpunk, menú, con la sonda)

`ODYSSEYVK_CAPA_NOMBRES=1` enciende la sonda de la capa, que solo apunta (en `/tmp/odysseyvk-capa-<uid>/nombres-<pid>.log`).

- **Los nombres llegan a Vulkan, pero hay que pedirlo**: con `VKD3D_CONFIG=debug_utils` en la línea del juego,
  vkd3d-proton enciende `VK_EXT_debug_utils` y pasa los nombres; sin ella, ninguno. La opción está en el vkd3d-proton
  de GE-Proton.
- **Llegan los de las bibliotecas de terceros**, que es lo que hace falta: los de XeSS (`XeSS_i25_pass1`...), los de
  Streamline de NVIDIA (`nv.sl.common.clone.tagVolatile.kBufferTypeDepth.0`...). Los de FSR no salieron porque el
  juego estaba en DLSS y FSR no llegó a crearse.
- **No cuesta cuadros**: 373 por segundo con la opción y 372 sin ella.
- **El otro camino también se ve**: el búfer de profundidad en el que más se dibuja es, con diferencia, el de la
  resolución de render (853x480 con DLSS en Ultra rendimiento: unas 2000 pasadas por segundo contra 180 de los demás).
  Es el método de ReShade, y no depende de ningún escalador ni de la opción de vkd3d-proton.

## Con FSR elegido (28-nov, segunda tanda)

Con permiso de Rodolfo se puso el escalador de Cyberpunk en FSR2 un momento (su `UserSettings.json`, con copia; se
devolvió y se comprobó que quedó idéntico). El menú dibuja la escena con el escalador, así que basta el menú.

- **FSR2 corre**: el juego pasa a dibujar a 1506x847 (2560x1440 entre 1,7, su modo equilibrado).
- **Sus texturas están, pero sin su nombre**: a esa resolución hay cinco `R32_SFLOAT` y cuatro `R32_UINT`, que es lo
  que crea FSR2 para la profundidad, y todas llevan el nombre que les pone vkd3d-proton («Committed Texture (zeroed)
  (cookie 6391)»), no `FSR2_DilatedDepth`. La DLL de FSR de este juego (`amd_fidelityfx_upscaler_dx12.dll`) tiene esos
  nombres dentro, pero no llegan a Vulkan. **El camino del nombre no vale en Cyberpunk.**
- **El búfer de profundidad más usado se distingue igual**: el de 1506x847, con 11 pasadas por cuadro, contra una de
  cada uno de los demás.
- Con el valor `FSR3` escrito a mano el juego se quedó sin escalador (a 2560x1440): no se sabe qué valor espera.

## Los dos caminos

| | Por el nombre de FSR | Por el búfer más usado |
|---|---|---|
| Vale para | juegos de Direct3D 12 con FSR2 o FSR3 | cualquier juego que pase por Vulkan |
| Necesita | `VKD3D_CONFIG=debug_utils` en la línea (la pueden poner las Integraciones) | nada |
| Qué se copia | una textura de color ya hecha por FSR | un búfer de profundidad, en el momento justo |
| Lo difícil | poco: copiarla al presentar | saber cuándo está completa y antes de que el juego la reutilice |

Los dos sirven igual con AMD, Intel y NVIDIA: no usan nada propio de una marca. **Después de la segunda tanda, el que
queda es el del búfer más usado**: el del nombre falló en el primer juego en que se miró.

## La lectura por el búfer más usado (hecha)

En `capa/odysseyvk_capa.cpp`, «la profundidad por uso»:

- **Cuál**: el búfer de profundidad con más pasadas de dibujo por cuadro, de entre los que tienen la forma de la pantalla
  (los de las sombras son cuadrados) y una sola muestra. Para cambiar de elegido, el nuevo tiene que ganar tres cuadros.
- **Cuándo**: justo antes de la pasada que lo limpia, la primera de cada cuadro. Ahí tiene entera la profundidad del
  cuadro que acaba de terminar, y la pasada dice en qué estado está la imagen. Llega con un cuadro de retraso.
- **A dónde**: a la misma memoria compartida que la de DLSS. El visor no cambia; solo dice de dónde viene («su búfer
  más usado, sin DLSS»).

`ODYSSEYVK_PROF_USO` (desde el 29-nov, sin poner va ella primero, «la profundidad nativa», y la de DLSS de reserva; `1` = lo de antes): sin poner, valía siempre que DLSS no estuviera dando la suya, con cualquier tarjeta; `2` = siempre
(para compararlas); `0` = nunca. En el visor la apaga el interruptor de la profundidad del juego.

**En el visor** la toma el 3D del monitor igual que ShaderHub, y también el **modo rendimiento**, que antes iba solo
con la imagen: cuando el juego da su profundidad la usa (no es un modelo, es su geometría) y, cuando no, sigue como
antes. Sus preajustes de relieve, topes y paralaje siguen siendo los suyos.

### El espejo: lo que hacía falta para AMD

Con el controlador de AMD (RADV) la capa **no podía compartir nada**: la tarjeta de NVIDIA escribe directamente en la
memoria compartida, y RADV no deja importar esa memoria (es un archivo de `/dev/shm` y solo admite memoria anónima).
Medido en la Radeon 610M: «no se pudo importar la memoria compartida en Vulkan». Ahora, si la importación falla, la
tarjeta escribe en un búfer normal del controlador y un hilo de la capa pasa cada cuadro entero a la memoria compartida,
con el mismo orden del protocolo. Cuesta una copia de la CPU por cuadro, en ese hilo. `ODYSSEYVK_CAPA_ESPEJO=1` lo
fuerza donde la importación sí va.

### Lo medido (28-nov)

`tools/lee-capa.py` hace de visor: le dice a la capa que lee y guarda la profundidad que recibe.

- **Raji, en la RTX 4090, el menú** (1708x964): el búfer que la capa elige por su uso **es el mismo que lee DLSS** (la
  misma imagen, 15 a 17 pasadas por cuadro). Las dos profundidades, tomadas en dos arranques: mismo rango (0 a 0,0066),
  misma media (0,004705 y 0,004704) y una diferencia mediana de 0,0000016, un 0,02 % del rango; a la vista, la misma
  escena. 182 copias por segundo por uso, 191 por DLSS.
- **Cyberpunk, el menú**: DLSS ahí no da profundidad; por uso, 191 copias por segundo de un plano de suelo coherente.
- **La Radeon 610M (RADV)**, con el cubo de `vkcube` y el modo de prueba de la capa: la importación falla, entra el
  espejo y llega la profundidad del cubo (de 0,956 a 1, el fondo limpio a 1), a 165 copias por segundo. En la RTX 4090,
  forzando el espejo: lo mismo que sin él.

### Lo que le cuesta al juego (28-nov, dentro de una partida)

Cyberpunk, en la ciudad, con la RTX 4090 al 97-98 % (300 W): la tarjeta llena, que es donde se notaría. Con
`tools/lee-capa.py --fases`, que alterna tandas en las que el visor lee (y la capa copia en cada cuadro) con tandas en
las que no, sin tocar nada más:

| | cuadros presentados por segundo | copias por segundo |
|---|---|---|
| sin copiar (3 tandas) | 259,9 · 258,0 · 254,4 (media 257,4) | 0 |
| copiando (3 tandas) | 256,6 · 255,4 · 259,7 (media 257,2) | 128 a 130 |

**No se nota**: la diferencia (0,1 %) es menor que lo que varía de una tanda a otra. Es una copia de 853x480 por
cuadro de verdad (la mitad de los presentados son de la generación de cuadros). La profundidad de la partida sale
bien: el interior del coche cerca y la calle lejos. El búfer elegido tenía de 23 a 46 pasadas por cuadro.

## Lo que falta

1. **Un juego de verdad en AMD.** Cyberpunk y Raji no llegaron a dibujar nada en la Radeon 610M en 5 minutos (es poca
   tarjeta), así que en AMD está probado el camino de la copia (con el cubo), no la elección por uso con un juego.
2. Compararla con la de DLSS dentro de la partida (en el menú de Raji salieron iguales).
3. Los juegos que dibujan con pasadas de render clásicas (`vkCmdBeginRenderPass`): la capa aún no cuenta sus pasadas.
4. Un juego que limpie ese búfer más de una vez por cuadro: se copia antes de la primera, que puede no ser la buena.
   El registro dice cuántas limpiezas hubo.
5. Los rótulos del panel siguen diciendo «Profundidad de DLSS».
