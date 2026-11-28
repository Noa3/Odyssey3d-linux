/* entorno.h — (v1.18) que ofrece este escritorio y que funciona en el.
   Rodolfo: «tambien prepara o revisa que tan bien corren en linux otros entornos de escritorio como gnome».
   OdysseyVK se hizo sobre KDE Plasma y varias piezas hablan protocolos que solo tiene KWin. MEDIDO el 28-nov dentro de
   gamescope (un compositor que no es KWin): `serve` se salia con «el compositor no ofrece
   org_kde_plasma_window_management» y systemd lo volvia a lanzar cada 4 segundos, sin fin y sin decirle nada al usuario.
   Aqui, de lo que se ve del escritorio (las interfaces que anuncia el compositor, los nombres del bus del usuario y
   algun programa), que funciona, que no y que hay en su lugar que se podria usar. Sirve para tres cosas: la orden
   `odysseyvk entorno`, que cualquiera puede correr en su escritorio y pegar; el servicio, que donde no puede trabajar lo
   dice una vez y se queda quieto; y la tabla de docs/ESCRITORIOS.md.
   La parte de aqui no toca el sistema (tools/prueba_entorno.cpp); mirarlo es de cada plataforma: src/linux/entorno.cpp */
#pragma once

#include <set>
#include <string>
#include <vector>

namespace entorno {

struct Visto {
  std::string escritorio;            /* XDG_CURRENT_DESKTOP */
  bool wayland = false;              /* se pudo conectar con un compositor de Wayland */
  bool busUsuario = false;           /* se pudo abrir el bus del usuario */
  std::set<std::string> globales;    /* las interfaces que anuncia el compositor */
  std::set<std::string> bus;         /* los nombres del bus del usuario: con dueno o que se activan solos */
  std::set<std::string> programas;   /* de los que se miran, los que estan en el PATH */
};

enum Estado { Si, AMedias, No };
struct Funcion {
  std::string id, nombre;
  Estado estado;
  std::string detalle;   /* por que no, o con que condicion; vacio si funciona sin mas */
};

/* lo que se ve de este escritorio (src/linux/entorno.cpp) */
Visto mira();

inline bool tiene(const std::set<std::string> &s, const char *k) { return s.count(k) > 0; }

/* el servicio (poner el 3D solo) necesita saber que ventanas hay, y eso solo esta hecho para KWin */
inline bool servicioPuede(const Visto &v) { return v.wayland && tiene(v.globales, "org_kde_plasma_window_management"); }

inline std::vector<Funcion> evalua(const Visto &v) {
  std::vector<Funcion> f;
  const auto &g = v.globales;
  const bool kwin = tiene(g, "org_kde_plasma_window_management");
  const bool capa = v.wayland && tiene(g, "zwlr_layer_shell_v1");
  const bool portal = tiene(v.bus, "org.freedesktop.portal.Desktop");

  {
    std::string d;
    if (!kwin) {
      d = "solo sabe que ventanas hay con KWin (org_kde_plasma_window_management)";
      if (tiene(g, "zwlr_foreign_toplevel_manager_v1"))
        d += "; este compositor ofrece zwlr_foreign_toplevel_manager_v1: se podria escribir";
      else if (tiene(g, "ext_foreign_toplevel_list_v1"))
        d += "; este compositor ofrece ext_foreign_toplevel_list_v1 (la lista de ventanas, sin poder mandar sobre ellas)";
      else
        d += "; este compositor no ofrece ningun protocolo para eso";
    }
    f.push_back({"servicio", "El 3D solo al poner algo a pantalla completa (el servicio)", servicioPuede(v) ? Si : No, d});
  }
  {
    const bool si = v.wayland && tiene(g, "zkde_screencast_unstable_v1");
    std::string d;
    if (!si) {
      d = "solo captura con KWin (zkde_screencast_unstable_v1)";
      if (tiene(g, "ext_image_copy_capture_manager_v1"))
        d += "; este compositor ofrece ext_image_copy_capture_manager_v1: se podria escribir";
      else if (portal)
        d += "; queda el portal de captura (org.freedesktop.portal.ScreenCast), que le pregunta al usuario: sin escribir";
    }
    f.push_back({"captura", "Capturar una ventana (un juego a 3D, ShaderHub)", si ? Si : No, d});
  }
  f.push_back({"capa", "La tarjeta, la pastilla y el panel encima del juego", capa ? Si : No,
               capa ? "" : "este compositor no ofrece zwlr_layer_shell_v1: no hay como poner nada encima de un juego sin ser una ventana mas"});
  f.push_back({"cursor", "Usar el panel sin que el juego pierda el foco", !capa ? No : kwin ? Si : AMedias,
               !capa ? "va con la capa de encima"
                     : kwin ? "" : "sin medir fuera de KWin: depende de que el compositor suelte el cursor atrapado al pasar por una capa"});
  {
    /* KGlobalAccel recibe las teclas de KWin: que su nombre este en el bus (KDE instalado al lado, o una sesion
       anidada) no basta. MEDIDO dentro de gamescope con el bus de Plasma: el nombre estaba y alli no hay quien le de teclas */
    const bool nombre = tiene(v.bus, "org.kde.kglobalaccel");
    const bool si = nombre && kwin;
    std::string d;
    if (!si) {
      d = nombre ? "KGlobalAccel esta en el bus, pero sin KWin no recibe las teclas" : "solo con KGlobalAccel (KDE)";
      if (portal) d += "; queda el portal de atajos (org.freedesktop.portal.GlobalShortcuts), si este escritorio lo tiene: sin escribir";
    }
    f.push_back({"atajos", "Los atajos globales", si ? Si : No, d});
  }
  bool modo = false;
  {
    modo = tiene(v.programas, "kscreen-doctor") && tiene(g, "kde_output_management_v2");
    std::string d;
    if (!modo) {
      d = "a mano antes de entrar en 3D: 3840x2160, escala 1 y sin rotar (solo esta hecho con kscreen-doctor, de KDE)";
      if (tiene(g, "zwlr_output_manager_v1")) d += "; este compositor ofrece zwlr_output_manager_v1: se podria escribir";
    }
    f.push_back({"modo", "Poner el panel en su modo nativo al entrar en 3D", modo ? Si : AMedias, d});
  }
  {
    const bool si = v.wayland && tiene(g, "wl_compositor") && tiene(g, "xdg_wm_base");
    f.push_back({"visor", "El visor 3D lanzado a mano (odysseyvk play, odysseyvk test)", si ? Si : No,
                 !si ? "no hay un compositor de Wayland con xdg_wm_base" : modo ? "" : "con el panel puesto a mano en su modo nativo"});
  }
  {
    const bool otros = portal || tiene(v.bus, "org.freedesktop.Notifications") || tiene(v.programas, "notify-send");
    f.push_back({"avisos", "Los avisos", capa ? Si : otros ? AMedias : No,
                 capa ? "" : otros ? "sin la tarjeta propia: por las notificaciones del escritorio, que quedan debajo de un juego a pantalla completa"
                                   : "ni capa de encima ni notificaciones del escritorio"});
  }
  {
    const bool si = tiene(v.bus, "org.kde.StatusNotifierWatcher");
    f.push_back({"bandeja", "El icono de la bandeja", si ? Si : No,
                 si ? "" : "no hay bandeja de StatusNotifierItem (en GNOME hace falta la extension AppIndicator)"});
  }
  {
    const bool si = tiene(v.bus, "org.kde.klipper") || tiene(v.programas, "wl-copy");
    f.push_back({"portapapeles", "Copiar y pegar en el panel", si ? Si : No, si ? "" : "ni Klipper (KDE) ni wl-copy (paquete wl-clipboard)"});
  }
  return f;
}

/* la tabla, para la orden y para el registro del servicio */
inline std::string texto(const Visto &v, const std::vector<Funcion> &f) {
  std::string t = "escritorio: " + (v.escritorio.empty() ? std::string("(sin XDG_CURRENT_DESKTOP)") : v.escritorio) +
                  " · Wayland: " + (v.wayland ? "si" : "NO") + " · bus del usuario: " + (v.busUsuario ? "si" : "NO") + "\n";
  for (const Funcion &x : f) {
    t += std::string("  ") + (x.estado == Si ? "si        " : x.estado == AMedias ? "a medias  " : "NO        ") + x.nombre + "\n";
    if (!x.detalle.empty()) t += "            " + x.detalle + "\n";
  }
  return t;
}

/* en un renglon: «todo», o lo que falta y lo que va a medias (por su id) */
inline std::string resumen(const std::vector<Funcion> &f) {
  std::string no, medias;
  for (const Funcion &x : f) {
    if (x.estado == No) no += (no.empty() ? "" : ", ") + x.id;
    if (x.estado == AMedias) medias += (medias.empty() ? "" : ", ") + x.id;
  }
  if (no.empty() && medias.empty()) return "todo";
  std::string r;
  if (!no.empty()) r = "falta " + no;
  if (!medias.empty()) r += (r.empty() ? "" : " · ") + std::string("a medias ") + medias;
  return r;
}

/* para probarlo sin ese escritorio: "ESCRITORIO|global,global|nombre.del.bus,otro|programa,programa" */
inline Visto deTexto(const std::string &t) {
  Visto v;
  std::vector<std::string> campo(1);
  for (char c : t) {
    if (c == '|') campo.emplace_back();
    else campo.back().push_back(c);
  }
  campo.resize(4);
  auto lista = [](const std::string &s, std::set<std::string> &a) {
    std::string p;
    for (size_t i = 0; i <= s.size(); i++) {
      if (i == s.size() || s[i] == ',' || s[i] == ' ') {
        if (!p.empty()) a.insert(p);
        p.clear();
      } else {
        p.push_back(s[i]);
      }
    }
  };
  v.escritorio = campo[0];
  lista(campo[1], v.globales);
  lista(campo[2], v.bus);
  lista(campo[3], v.programas);
  v.wayland = !v.globales.empty();
  v.busUsuario = !v.bus.empty();
  return v;
}

}  // namespace entorno
