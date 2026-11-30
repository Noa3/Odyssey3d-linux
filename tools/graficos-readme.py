#!/usr/bin/env python3
"""Los graficos del README corto (v1.18), en ingles (docs/img/readme) y en español (docs/img/readme/es).

  python3 tools/graficos-readme.py            los dibujos (SVG) y las capturas de la interfaz
  python3 tools/graficos-readme.py dibujos    solo los dibujos

Rodolfo: «reescribe el git, hazlo simple, corto y con muchas explicaciones graficas de todo para resaltar sus ventajas».
Los dibujos son SVG escritos aqui (se ven igual en el tema claro y en el oscuro de GitHub: llevan su fondo). Las cifras
son las medidas, y estan en CAMBIOS.md: no se cambian aqui sin medir otra vez. Las capturas de la interfaz se pintan con
`odysseyvk ctl hud` en un HOME aparte, como en tools/capturas-readme.py. Las dos fotos de profundidad
(juego-y-profundidad.png y dlss-y-uso.png) son de cuadros reales y no se rehacen aqui."""
import os, subprocess, sys, tempfile
from xml.sax.saxutils import escape as esc

RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
BIN = os.path.join(RAIZ, "build", "odysseyvk")
FONDO, TARJETA, FILO = "#0d1016", "#151a23", "#263042"
TINTA, TENUE = "#e8ebf0", "#9aa3b2"
AZUL, ROJO, AMBAR, VERDE = "#66B8FF", "#F2666E", "#DEAA7C", "#7ED6A5"
LETRA = "'Segoe UI', system-ui, -apple-system, 'Helvetica Neue', Arial, sans-serif"

def svg(w, h, cuerpo):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" font-family="{LETRA}">\n'
            f'<rect width="{w}" height="{h}" rx="18" fill="{FONDO}"/>\n{cuerpo}</svg>\n')

def t(x, y, s, tam=16, color=TINTA, peso=400, ancla="start", op=1.0):
    opacidad = "" if op >= 1 else ' opacity="%s"' % op
    return (f'<text x="{x}" y="{y}" font-size="{tam}" fill="{color}" font-weight="{peso}" text-anchor="{ancla}"'
            f'{opacidad}>{esc(s)}</text>\n')

def caja(x, y, w, h, filo=FILO, relleno=TARJETA, r=12, grosor=1.5):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{relleno}" stroke="{filo}" stroke-width="{grosor}"/>\n'

def flecha(x0, y, x1, color=TENUE):
    return (f'<line x1="{x0}" y1="{y}" x2="{x1 - 7}" y2="{y}" stroke="{color}" stroke-width="2"/>\n'
            f'<path d="M{x1 - 9},{y - 6} L{x1},{y} L{x1 - 9},{y + 6} Z" fill="{color}"/>\n')

TEXTO = {
 "en": {
  "lema1": "Glasses-free 3D on Linux", "lema1b": "for the Samsung Odyssey 3D",
  "lema2": "Shaders and frame generation", "lema2b": "on any display",
  "pie": "One program, two faces  ·  Vulkan  ·  Wayland  ·  open source",
  "como": "How the 3D is made",
  "p": [("Game or video", "anything fullscreen"), ("Depth", "how far each point is"), ("Two views", "one per eye"),
        ("Woven", "for the monitor's lens"), ("Your eyes", "the camera follows you")],
  "prof": "Where the depth comes from", "prof2": "time per depth map in the viewer · shorter is better",
  "f": [("The game's own depth", "NEW", "exact geometry · no model · any GPU"),
        ("A neural network", "", "guessed from the picture · needs a GPU"),
        ("The picture alone", "", "rough · CPU only · performance mode's fallback")],
  "coste": "Giving it costs the game nothing you can measure:", "coste2": "257.4 → 257.2 frames per second",
  "coste3": "Cyberpunk 2077, in game, RTX 4090 at 98 %",
  "caras": "Two faces",
  "s": ["On the Odyssey 3D", "Lens and eye tracking, switched on and off for you", "Games and 2D video turned into 3D",
        "Side-by-side and top-bottom video", "The picture shifts as you move your head"],
  "h": ["On any other display", "ReShade effects over any game", "Frame generation", "Performance mode: no depth, no model",
        "Its own settings for every game"],
  "nuevo": "NEW", "videos": "Videos get the full treatment", "videos2": "on the 3D monitor and on any other display",
  "v": [("FSR 1", "Upscaling", "144p to 1440p, brought up to", "your screen. It measures the", "video by itself. On by default."),
        ("×4", "Frame generation", "A 24 fps film at up to 96,", "generated between frames", "inside the viewer."),
        ("CRT", "ShaderBeam", "The Blur Busters beam simulator", "for motion clarity, with a view", "that tells you if it is working."),
        ("FX", "ReShade effects", "Your effects on videos too,", "with their own profiles and", "a split preview you can drag.")],
 },
 "es": {
  "lema1": "3D sin gafas en Linux", "lema1b": "para el Samsung Odyssey 3D",
  "lema2": "Sombreadores y generación de cuadros", "lema2b": "en cualquier pantalla",
  "pie": "Un programa, dos caras  ·  Vulkan  ·  Wayland  ·  código abierto",
  "como": "Cómo se hace el 3D",
  "p": [("Juego o vídeo", "a pantalla completa"), ("Profundidad", "qué está cerca y qué lejos"),
        ("Dos vistas", "una por ojo"), ("Tramadas", "para la lente del monitor"), ("Tus ojos", "la cámara te sigue")],
  "prof": "De dónde sale la profundidad", "prof2": "tiempo por mapa de profundidad en el visor · cuanto más corto, mejor",
  "f": [("La profundidad del propio juego", "NUEVO", "geometría exacta · sin modelo · cualquier tarjeta"),
        ("Una red neuronal", "", "adivinada de la imagen · necesita una tarjeta"),
        ("La imagen sola", "", "aproximada · solo CPU · respaldo en rendimiento")],
  "coste": "Darla no le cuesta al juego nada que se pueda medir:", "coste2": "257,4 → 257,2 cuadros por segundo",
  "coste3": "Cyberpunk 2077, dentro de la partida, RTX 4090 al 98 %",
  "caras": "Dos caras",
  "s": ["En el Odyssey 3D", "Lente y seguimiento de ojos, sin tocar nada", "Juegos y vídeo 2D convertidos a 3D",
        "Vídeo lado a lado y arriba-abajo", "La imagen se mueve cuando mueves la cabeza"],
  "h": ["En cualquier otra pantalla", "Efectos de ReShade sobre cualquier juego", "Generación de cuadros",
        "Modo rendimiento: sin profundidad ni modelo", "Ajustes propios para cada juego"],
  "nuevo": "NUEVO", "videos": "Los vídeos, con todo", "videos2": "en el monitor 3D y en cualquier otra pantalla",
  "v": [("FSR 1", "Reescalado", "De 144p a 1440p, subidos a", "tu pantalla. Mide el vídeo", "solo. Encendido de fábrica."),
        ("×4", "Generación de cuadros", "Una película de 24 cuadros", "hasta a 96, generados entre", "cuadro y cuadro en el visor."),
        ("CRT", "ShaderBeam", "El simulador del haz de Blur", "Busters para la nitidez al moverse,", "con una vista que dice si funciona."),
        ("FX", "Efectos de ReShade", "Tus efectos también en los", "vídeos, con sus perfiles y una", "vista previa partida que se arrastra.")],
 },
}

def cabecera(L):
    c = ""
    c += t(60, 92, "SpatialHub", 52, AZUL, 700)
    c += t(62, 128, L["lema1"], 20, TINTA, 600) + t(62, 154, L["lema1b"], 17, TENUE)
    c += f'<line x1="480" y1="44" x2="480" y2="166" stroke="{FILO}" stroke-width="2"/>\n'
    c += t(520, 92, "ShaderHub", 52, ROJO, 700)
    c += t(522, 128, L["lema2"], 20, TINTA, 600) + t(522, 154, L["lema2b"], 17, TENUE)
    c += t(480, 206, L["pie"], 14, TENUE, 400, "middle")
    return svg(960, 232, c)

def icono(k, cx, cy, color):
    if k == 0:   # un triangulo de reproducir
        return f'<path d="M{cx - 11},{cy - 15} L{cx + 15},{cy} L{cx - 11},{cy + 15} Z" fill="{color}"/>\n'
    if k == 1:   # de cerca (claro) a lejos (oscuro)
        return "".join(f'<rect x="{cx - 24 + i * 12}" y="{cy - 14}" width="12" height="28" fill="{color}" opacity="{1.0 - i * 0.22:.2f}"/>\n' for i in range(4))
    if k == 2:   # dos vistas, una corrida
        return (f'<rect x="{cx - 24}" y="{cy - 15}" width="34" height="24" rx="3" fill="none" stroke="{color}" stroke-width="2.5"/>\n'
                f'<rect x="{cx - 10}" y="{cy - 9}" width="34" height="24" rx="3" fill="{TARJETA}" stroke="{color}" stroke-width="2.5"/>\n')
    if k == 3:   # la trama: rayas inclinadas
        return "".join(f'<line x1="{cx - 22 + i * 9}" y1="{cy + 15}" x2="{cx - 13 + i * 9}" y2="{cy - 15}" stroke="{color}" stroke-width="3.5" opacity="{1.0 if i % 2 == 0 else 0.45}"/>\n' for i in range(5))
    # un ojo
    return (f'<path d="M{cx - 25},{cy} Q{cx},{cy - 21} {cx + 25},{cy} Q{cx},{cy + 21} {cx - 25},{cy} Z" fill="none" stroke="{color}" stroke-width="2.5"/>\n'
            f'<circle cx="{cx}" cy="{cy}" r="7.5" fill="{color}"/>\n')

def como(L):
    c = t(40, 46, L["como"], 22, TINTA, 700)
    w, hueco, x0, y0 = 152, 30, 40, 72
    for i, (a, b) in enumerate(L["p"]):
        x = x0 + i * (w + hueco)
        col = [TENUE, VERDE, AZUL, AZUL, TINTA][i]
        c += caja(x, y0, w, 132)
        c += icono(i, x + w / 2, y0 + 40, col)
        c += t(x + w / 2, y0 + 88, a, 17, TINTA, 700, "middle")
        c += t(x + w / 2, y0 + 110, b, 11.5, TENUE, 400, "middle")
        if i < 4: c += flecha(x + w + 4, y0 + 66, x + w + hueco - 4)
    return svg(960, 236, c)

def profundidad(L):
    c = t(40, 46, L["prof"], 22, TINTA, 700) + t(40, 70, L["prof2"], 13.5, TENUE)
    datos = [(6.0, 8.0, VERDE, "6–8 ms"), (11.0, 13.0, AZUL, "11–13 ms"), (8.5, 14.0, AMBAR, "8.5–14 ms")]
    x0, ancho, tope = 40, 560, 15.0
    for i, ((nombre, marca, nota), (lo, hi, col, ms)) in enumerate(zip(L["f"], datos)):
        y = 104 + i * 74
        c += t(x0, y, nombre, 17, TINTA, 700)
        if marca:
            wn = 9.0 * len(nombre) + 16
            c += f'<rect x="{x0 + wn}" y="{y - 15}" width="{9 * len(marca) + 14}" height="20" rx="10" fill="{col}"/>\n'
            c += t(x0 + wn + (9 * len(marca) + 14) / 2, y - 1, marca, 11, FONDO, 700, "middle")
        c += f'<rect x="{x0}" y="{y + 12}" width="{ancho}" height="18" rx="9" fill="{TARJETA}"/>\n'
        c += f'<rect x="{x0}" y="{y + 12}" width="{ancho * hi / tope:.0f}" height="18" rx="9" fill="{col}" opacity="0.35"/>\n'
        c += f'<rect x="{x0}" y="{y + 12}" width="{ancho * lo / tope:.0f}" height="18" rx="9" fill="{col}"/>\n'
        c += t(x0 + ancho + 18, y + 27, ms.replace(".", ",") if L is TEXTO["es"] else ms, 17, col, 700)
        c += t(x0 + ancho + 18, y + 2, nota, 12, TENUE)
    y = 104 + 3 * 74 + 4
    c += caja(40, y - 22, 880, 62, VERDE, TARJETA, 12, 1.2)
    c += t(60, y + 4, L["coste"], 14.5, TINTA) + t(60, y + 27, L["coste3"], 12.5, TENUE)
    c += t(900, y + 16, L["coste2"], 19, VERDE, 700, "end")
    return svg(960, 388, c)

def caras(L):
    c = t(40, 46, L["caras"], 22, TINTA, 700)
    for k, (nombre, col, filas) in enumerate((("SpatialHub", AZUL, L["s"]), ("ShaderHub", ROJO, L["h"]))):
        x = 40 + k * 450
        c += caja(x, 68, 430, 214, col, TARJETA, 14, 1.8)
        c += t(x + 24, 108, nombre, 26, col, 700) + t(x + 24, 132, filas[0], 14, TENUE)
        for i, f in enumerate(filas[1:]):
            y = 166 + i * 28
            c += f'<circle cx="{x + 30}" cy="{y - 5}" r="4" fill="{col}"/>\n' + t(x + 46, y, f, 14.5, TINTA)
    return svg(960, 306, c)

def videos(L):
    """(v1.23) lo nuevo de los videos, para que se vea: cuatro fichas con su cifra grande (Rodolfo: «actualiza el readme un
    poco solo con lo llamativo y que destaque mucho»). Sin «Movie Mode»: «no me gusta lo del movie mode porque no me parece
    util aun»"""
    c = caja(40, 26, 76, 30, AMBAR, AMBAR, 8, 0) + t(78, 47, L["nuevo"], 15, FONDO, 800, "middle")
    c += t(132, 50, L["videos"], 28, TINTA, 800) + t(920, 50, L["videos2"], 14, TENUE, 400, "end")
    for k, ((cifra, titulo, l1, l2, l3), col) in enumerate(zip(L["v"], (AZUL, VERDE, AMBAR, ROJO))):
        x = 40 + k * 224
        c += caja(x, 78, 208, 212, col, TARJETA, 14, 2.2)
        c += f'<rect x="{x}" y="78" width="208" height="6" rx="3" fill="{col}"/>\n'
        c += t(x + 104, 150, cifra, 52, col, 800, "middle")
        c += t(x + 104, 184, titulo, 17, TINTA, 700, "middle")
        for i, l in enumerate((l1, l2, l3)):
            c += t(x + 104, 214 + i * 20, l, 12.5, TENUE, 400, "middle")
    return svg(960, 314, c)

def dibujos():
    for lengua, dest in (("en", "docs/img/readme"), ("es", "docs/img/readme/es")):
        L = TEXTO[lengua]
        os.makedirs(os.path.join(RAIZ, dest), exist_ok=True)
        for nombre, f in (("banner", cabecera), ("how", como), ("depth", profundidad), ("faces", caras), ("videos", videos)):
            ruta = os.path.join(RAIZ, dest, nombre + ".svg")
            open(ruta, "w", encoding="utf-8").write(f(L))
            print("  ", os.path.relpath(ruta, RAIZ))

if __name__ == "__main__":
    dibujos()


# ---- las capturas de la interfaz: pintadas con `odysseyvk ctl hud`, en un HOME aparte ----
PANTALLAS = "DP-1|SAM|Odyssey G90XF|3840x2160;HDMI-A-1|GSM|LG ULTRAGEAR|2560x1440"

def pinta(casa, lengua, nombre, w=3840, h=2160, **env):
    from PIL import Image
    salida = os.path.join(casa, nombre + ".png")
    e = dict(os.environ, HOME=casa, XDG_CONFIG_HOME=os.path.join(casa, ".config"), XDG_STATE_HOME=os.path.join(casa, "estado"),
             XDG_RUNTIME_DIR=os.path.join(casa, "run"), ODYSSEYVK_IDIOMA=lengua, ODYSSEYVK_HUD_PNG=salida,
             ODYSSEYVK_PANTALLAS_PRUEBA=PANTALLAS)
    e.update({k: str(v) for k, v in env.items()})
    subprocess.run([BIN, "ctl", "hud", "--w", str(w), "--h", str(h)], env=e, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return Image.open(salida).convert("RGBA")

def sobre_fondo(im, caja=None, margen=40, ancho=None):
    from PIL import Image
    if caja is None: caja = im.getbbox()
    x0, y0, x1, y1 = caja
    c = im.crop((max(0, x0 - margen), max(0, y0 - margen), min(im.width, x1 + margen), min(im.height, y1 + margen)))
    bg = Image.new("RGBA", c.size, (13, 16, 22, 255))
    bg.alpha_composite(c)
    bg = bg.convert("RGB")
    if ancho and bg.width > ancho: bg = bg.resize((ancho, round(bg.height * ancho / bg.width)), Image.LANCZOS)
    return bg

def capturas():
    for lengua, dest in (("en", "docs/img/readme"), ("es", "docs/img/readme/es")):
        casa = tempfile.mkdtemp(prefix="graficos-")
        for d in (".config/odysseyvk", "estado/odysseyvk", "run"): os.makedirs(os.path.join(casa, d))
        open(os.path.join(casa, ".config", "odysseyvk", "serve.conf"), "w").write("bandeja = si\nbarra_tareas = si\n")
        dd = os.path.join(RAIZ, dest)
        def guarda(im, nombre):
            im.save(os.path.join(dd, nombre), optimize=True)
            print("  ", os.path.join(dest, nombre), im.size)
        # la cabecera del panel en el monitor 3D (SpatialHub, azul) y en uno normal (ShaderHub, rojo, con su modo
        # rendimiento): arriba, las pantallas conectadas; debajo, las teselas y las pestanas
        conf = os.path.join(casa, ".config", "odysseyvk", "serve.conf")
        def franja(im):
            im = sobre_fondo(im, margen=0, ancho=1400)
            return im.crop((0, 0, im.width, 232))
        guarda(franja(pinta(casa, lengua, "p3d", ODYSSEYVK_HUD_PANEL=3)), "panel-spatialhub.png")
        open(conf, "a").write("pantalla_hub = HDMI-A-1\n")
        guarda(franja(pinta(casa, lengua, "p2d", ODYSSEYVK_HUD_PANEL=3, ODYSSEYVK_SHADERHUB_RENDIMIENTO=1)), "panel-shaderhub.png")
        # las dos pastillas, la que flota sobre el juego
        guarda(sobre_fondo(pinta(casa, lengua, "s3d", 2560, 1440, ODYSSEYVK_HUD_ASK=0), margen=24), "pill-spatialhub.png")
        guarda(sobre_fondo(pinta(casa, lengua, "s2d", 2560, 1440, ODYSSEYVK_HUD_ASK=0, ODYSSEYVK_HUD_PASTILLA2D="1,2",
                                 ODYSSEYVK_SHADERHUB_RENDIMIENTO=1), margen=24), "pill-shaderhub.png")

if __name__ == "__main__" and (len(sys.argv) < 2 or sys.argv[1] != "dibujos"):
    capturas()
