/* prueba_entorno.cpp — entorno.h: de lo que se ve de un escritorio, que funciona. No mira este: son listas escritas.
   La de gamescope es la que dio `wayland-info` dentro de gamescope 3.17 el 28-nov; las otras, lo que hace falta para
   cada caso (un escritorio sin nada de KDE ni capa de encima, como GNOME; uno con capa y ventanas de wlroots, como Sway).
   g++ -std=c++17 -O1 -Isrc tools/prueba_entorno.cpp -o /tmp/entorno && /tmp/entorno */
#include "entorno.h"

#include <cstdio>

static int fallos = 0;
#define MIRA(c, que)                                         \
  do {                                                       \
    const bool bien_ = (c);                                  \
    if (!bien_) ++fallos;                                    \
    std::printf("%s  %s\n", bien_ ? "bien " : "MAL  ", que); \
  } while (0)

static entorno::Estado de(const std::vector<entorno::Funcion> &f, const char *id) {
  for (const entorno::Funcion &x : f)
    if (x.id == id) return x.estado;
  return entorno::No;
}
static std::string detalle(const std::vector<entorno::Funcion> &f, const char *id) {
  for (const entorno::Funcion &x : f)
    if (x.id == id) return x.detalle;
  return "?";
}
static bool dice(const std::string &t, const char *que) { return t.find(que) != std::string::npos; }

int main() {
  using namespace entorno;
  const Visto kde = deTexto("KDE|wl_compositor,xdg_wm_base,zwlr_layer_shell_v1,org_kde_plasma_window_management,zkde_screencast_unstable_v1,"
                            "kde_output_management_v2,zwp_pointer_constraints_v1|org.kde.kglobalaccel,org.kde.StatusNotifierWatcher,"
                            "org.kde.klipper,org.freedesktop.portal.Desktop,org.freedesktop.Notifications|kscreen-doctor,notify-send");
  const std::vector<Funcion> fk = evalua(kde);
  bool todo = true;
  for (const Funcion &x : fk) todo = todo && x.estado == Si && x.detalle.empty();
  MIRA(servicioPuede(kde) && todo && resumen(fk) == "todo", "en KDE Plasma funciona todo y no hay nada que explicar");

  const Visto gnome = deTexto("GNOME|wl_compositor,xdg_wm_base,zwp_pointer_constraints_v1|org.freedesktop.portal.Desktop,"
                              "org.freedesktop.Notifications,org.gnome.Shell|notify-send");
  const std::vector<Funcion> fg = evalua(gnome);
  MIRA(!servicioPuede(gnome) && de(fg, "servicio") == No && dice(detalle(fg, "servicio"), "no ofrece ningun protocolo"),
       "sin nada de KDE el servicio no puede, y dice que ese compositor no ofrece con que");
  MIRA(de(fg, "captura") == No && dice(detalle(fg, "captura"), "portal de captura"), "la captura tampoco, y queda el portal");
  MIRA(de(fg, "capa") == No && de(fg, "cursor") == No, "sin layer-shell no hay tarjeta, pastilla ni panel");
  MIRA(de(fg, "atajos") == No && dice(detalle(fg, "atajos"), "portal de atajos"), "los atajos no, y queda el portal");
  MIRA(de(fg, "visor") == Si && dice(detalle(fg, "visor"), "a mano") && de(fg, "modo") == AMedias,
       "el visor lanzado a mano si, con el panel puesto a mano");
  MIRA(de(fg, "avisos") == AMedias && de(fg, "bandeja") == No && de(fg, "portapapeles") == No,
       "los avisos, por las notificaciones del escritorio; ni bandeja ni portapapeles");
  MIRA(resumen(fg) == "falta servicio, captura, capa, cursor, atajos, bandeja, portapapeles · a medias modo, avisos",
       "y el resumen en un renglon lo dice todo");

  const Visto sway = deTexto("sway|wl_compositor,xdg_wm_base,zwlr_layer_shell_v1,zwlr_foreign_toplevel_manager_v1,ext_foreign_toplevel_list_v1,"
                             "ext_image_copy_capture_manager_v1,zwlr_output_manager_v1|org.freedesktop.Notifications|wl-copy,notify-send");
  const std::vector<Funcion> fs = evalua(sway);
  MIRA(de(fs, "servicio") == No && dice(detalle(fs, "servicio"), "zwlr_foreign_toplevel_manager_v1: se podria escribir"),
       "con las ventanas de wlroots el servicio aun no puede, pero dice con que se podria");
  MIRA(dice(detalle(fs, "captura"), "ext_image_copy_capture_manager_v1") && dice(detalle(fs, "modo"), "zwlr_output_manager_v1"),
       "igual la captura y el modo del panel");
  MIRA(de(fs, "capa") == Si && de(fs, "cursor") == AMedias && de(fs, "avisos") == Si && de(fs, "portapapeles") == Si,
       "con layer-shell hay capa y avisos; el cursor, sin medir fuera de KWin; wl-copy vale de portapapeles");

  const Visto gs = deTexto("|gamescope_control,wl_compositor,wl_data_device_manager,wl_drm,wl_output,wl_seat,wl_shm,wp_presentation,"
                           "xdg_wm_base,zwlr_layer_shell_v1,zwp_linux_dmabuf_v1,zwp_pointer_constraints_v1||");
  const std::vector<Funcion> fgs = evalua(gs);
  MIRA(!servicioPuede(gs) && de(fgs, "capa") == Si && de(fgs, "captura") == No && !gs.busUsuario,
       "gamescope (lo medido): capa si, servicio y captura no");

  const Visto mezcla = deTexto("GNOME|wl_compositor,xdg_wm_base,zwlr_layer_shell_v1|org.kde.kglobalaccel|");
  const std::vector<Funcion> fm = evalua(mezcla);
  MIRA(de(fm, "atajos") == No && dice(detalle(fm, "atajos"), "sin KWin no recibe las teclas"),
       "KGlobalAccel en el bus pero sin KWin: los atajos no");

  const Visto nada = deTexto("");
  const std::vector<Funcion> fn = evalua(nada);
  bool ninguna = true;
  for (const Funcion &x : fn) ninguna = ninguna && (x.estado == No || x.id == "modo");
  MIRA(!nada.wayland && !servicioPuede(nada) && ninguna && de(fn, "visor") == No, "sin compositor no funciona nada");

  const std::string t = texto(gnome, fg);
  MIRA(dice(t, "escritorio: GNOME") && dice(t, "NO        El 3D solo") && dice(t, "a medias  Los avisos") && dice(t, "si        El visor 3D"),
       "la tabla lleva el escritorio y cada cosa con su estado");
  std::printf("%s\n", fallos ? "HAY FALLOS" : "todo bien");
  return fallos ? 1 : 0;
}
