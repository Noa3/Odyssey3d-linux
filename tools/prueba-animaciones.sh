#!/usr/bin/env bash
# prueba-animaciones.sh — (v1.18) las animaciones de la interfaz (vkui.h), sin pantalla y sin tocar el HOME de verdad.
# Corre `odysseyvk ctl hud` con ODYSSEYVK_HUD_ANIMA en una casa de mentira: mueve el raton por la pestana de Ajustes y
# por la pastilla, pica una casilla, cambia de pestana y corre la lista, cuadro a cuadro y con el reloj a mano. Mira que:
#   - repintando solo la zona que cambio (Hud::zonaCambiada, lo que hace la capa de Wayland) sale lo mismo que
#     pintando el cuadro entero;
#   - las animaciones acaban (nada se queda «en camino» para siempre, que seria repintar sin parar);
#   - con las animaciones quitadas no hay ningun cuadro con algo en camino.
#
#   tools/prueba-animaciones.sh [BINARIO]      (de fabrica build/odysseyvk)
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
bin=${1:-$here/build/odysseyvk}
[ -x "$bin" ] || { echo "no esta compilado: $bin" >&2; exit 1; }
casa=$(mktemp -d "${TMPDIR:-/tmp}/odysseyvk-anima.XXXXXX")
limpia() { rm -rf -- "$casa"; }
trap limpia EXIT
mal=0
corre() {   # NOMBRE [VAR=valor ...]
  local nombre=$1; shift
  local sal
  sal=$(env HOME="$casa" XDG_CONFIG_HOME="$casa/.config" XDG_STATE_HOME="$casa/.local/state" XDG_DATA_HOME="$casa/.local/share" \
        XDG_RUNTIME_DIR="$casa" ODYSSEYVK_IDIOMA=es ODYSSEYVK_STEAM_ABIERTO=0 "$@" "$bin" ctl hud --w 1920 --h 1080 2>&1 | grep "anima:" || true)
  if ! grep -q "(iguales)" <<<"$sal"; then echo "MAL  $nombre: la zona repintada no sale igual que el cuadro entero"; mal=1
  elif grep -q "NO PARO" <<<"$sal"; then echo "MAL  $nombre: algo se queda animandose para siempre"; mal=1
  else echo "bien $nombre: $(grep -o '[0-9]* cuadros ([0-9]* con algo en camino' <<<"$sal" | head -1)) · $(grep -o 'de media el [0-9.]* % de la ventana' <<<"$sal")"; fi
  if [ "${SIN:-}" = 1 ] && ! grep -q "(0 con algo en camino" <<<"$sal"; then echo "MAL  $nombre: sin animaciones, algo se anima"; mal=1; fi
}
guion="200 411,651; 250 pica; 250 1392,747; 250 pica; 300 pestana 1; 300 pestana 3; 300 rueda 240; 200 900,500"
corre "el panel (Ajustes)" ODYSSEYVK_HUD_PANEL=3 ODYSSEYVK_HUD_RATON=600,560 "ODYSSEYVK_HUD_ANIMA=$guion"
corre "la pastilla del 3D" ODYSSEYVK_HUD_ASK=0 ODYSSEYVK_HUD_RATON=1000,300 "ODYSSEYVK_HUD_ANIMA=200 1100,30; 700 1915,30; 200 1500,300"
corre "la pastilla de ShaderHub" ODYSSEYVK_HUD_ASK=0 ODYSSEYVK_HUD_PASTILLA2D=1,2 ODYSSEYVK_HUD_RATON=1000,300 "ODYSSEYVK_HUD_ANIMA=200 1100,30; 700 1915,30; 200 1500,300"
SIN=1 corre "el panel, sin animaciones" ODYSSEYVK_HUD_PANEL=3 ODYSSEYVK_HUD_RATON=600,560 ODYSSEYVK_HUD_ANIMA_SIN=1 "ODYSSEYVK_HUD_ANIMA=$guion"
[ $mal -eq 0 ] && echo "todo bien" || { echo "hay fallos"; exit 1; }
