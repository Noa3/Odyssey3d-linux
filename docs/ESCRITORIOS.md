# Otros escritorios de Linux

Estado (v1.18): **hecho y probado solo en KDE Plasma con Wayland.** En otro escritorio funciona una parte, y el programa
ya lo dice él mismo:

```
odysseyvk entorno
```

Mira qué ofrece tu escritorio (las interfaces que anuncia el compositor, los nombres del bus del usuario y algún programa)
y responde, cosa por cosa, si funciona, si va a medias o si no, y qué ofrece tu compositor que se podría usar en su lugar.
Solo mira: no cambia nada. Si lo corres en un escritorio que no sea KDE, su salida es justo lo que hace falta en un informe.

## De qué depende cada cosa

| Qué | De qué depende hoy | Dónde lo hay |
|---|---|---|
| El 3D solo al poner algo a pantalla completa (el servicio) | `org_kde_plasma_window_management`: saber qué ventanas hay y mandar sobre ellas | solo KWin |
| Capturar una ventana (un juego a 3D, ShaderHub) | `zkde_screencast_unstable_v1` | solo KWin |
| La tarjeta, la pastilla y el panel encima del juego | `zwlr_layer_shell_v1` | casi todos menos GNOME |
| Los atajos globales | KGlobalAccel, por el bus | solo KDE |
| Poner el panel en su modo nativo al entrar en 3D | `kscreen-doctor` | solo KDE |
| La bandeja | StatusNotifierItem | KDE y otros; en GNOME, con la extensión AppIndicator |
| Copiar y pegar en el panel | Klipper o `wl-copy` | cualquiera con `wl-clipboard` |
| El visor 3D lanzado a mano (`odysseyvk play`, `odysseyvk test`) | un compositor de Wayland | todos |
| La lente, el scaler y la cámara | el núcleo de Linux | no dependen del escritorio |

## Qué queda en cada escritorio

Lo de KDE está medido. Lo de fuera, no en un escritorio de verdad: sale de qué protocolos publica cada compositor
(wayland.app, consultado el 28-nov) y de una prueba dentro de gamescope, que no es KWin.

| Escritorio | Hoy | Para el servicio ofrece | Para capturar ofrece | Para el modo del panel ofrece |
|---|---|---|---|---|
| KDE Plasma | todo | — | — | — |
| GNOME (Mutter) | solo el visor a mano; ni tarjeta ni panel | nada | el portal de captura | nada por Wayland |
| Sway, labwc | el visor a mano y la capa de encima | `zwlr_foreign_toplevel_manager_v1` | `ext_image_copy_capture` (a confirmar) | `zwlr_output_manager_v1` |
| Hyprland | lo mismo | `zwlr_foreign_toplevel_manager_v1` | `ext_image_copy_capture` (a confirmar) | `zwlr_output_manager_v1` |
| niri, Wayfire | lo mismo | `zwlr_foreign_toplevel_manager_v1` | el portal de captura | `zwlr_output_manager_v1` |
| COSMIC | lo mismo | solo la lista de ventanas (`ext_foreign_toplevel_list_v1`) | `ext_image_copy_capture` (a confirmar) | `zwlr_output_manager_v1` |
| Una sesión de X11 | sin medir | — | — | — |

«Ofrece» quiere decir que el compositor tiene con qué; **no está escrito**. En GNOME no hay protocolo ni para las
ventanas ni para poner algo encima: haría falta una extensión de GNOME Shell.

## Lo medido

Dentro de gamescope 3.17 sin pantalla (anuncia `zwlr_layer_shell_v1` y nada de KDE), el 28-nov:

- `odysseyvk serve` se salía con «el compositor no ofrece org_kde_plasma_window_management». Con la unidad de systemd
  eso era un reinicio cada 4 segundos, sin fin y sin decirle nada a nadie.
- El panel de ajustes abre y se pinta: la capa de encima no depende de KDE.
- `odysseyvk entorno` da allí: capa sí; servicio, captura y atajos no.

Y lo que se cambió por eso: donde el servicio no puede trabajar, escribe la tabla en su registro, avisa una vez por
escritorio con una notificación y sale con 3, que la unidad no reintenta.

## Qué habría que escribir, por orden de provecho

1. **Las ventanas con `zwlr_foreign_toplevel_manager_v1`** (otra implementación de `wm.h`): con eso arranca el servicio
   en Sway, Hyprland, niri, labwc y Wayfire.
2. **La captura** por `ext_image_copy_capture` o por el portal (que pregunta al usuario cada vez).
3. **El modo del panel** con `zwlr_output_manager_v1`.
4. **Los atajos** por el portal, donde lo haya.
5. **GNOME**: una extensión de Shell para las ventanas y la capa. Es lo más grande.

Nada de eso se puede probar sin ese escritorio delante. Para probarlo sin cambiar de sesión sirve un compositor anidado
(una ventana con otro escritorio dentro): `labwc` o `sway` para lo de wlroots, `gnome-shell` para GNOME.
