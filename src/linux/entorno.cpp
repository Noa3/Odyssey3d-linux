/* entorno.cpp (Linux) — lo que se ve de este escritorio: ver entorno.h.
   Solo mira: se conecta al compositor, lee que interfaces anuncia y se va; le pregunta al bus del usuario que nombres
   tiene (con dueno o que se activan solos) y busca tres programas en el PATH. No crea ninguna superficie ni llama a nada. */
#include "entorno.h"

#include <algorithm>
#include <cstdlib>
#include <unistd.h>

#ifdef HAVE_WAYLAND_WM
#include <wayland-client.h>
#endif
#ifdef HAVE_SDBUS
#include "bususuario.h"
#endif

namespace entorno {

#ifdef HAVE_WAYLAND_WM
static void alGlobal(void *data, wl_registry *, uint32_t, const char *iface, uint32_t) {
  static_cast<std::set<std::string> *>(data)->insert(iface);
}
static void alQuitar(void *, wl_registry *, uint32_t) {}
#endif

#ifdef HAVE_SDBUS
static void nombresDe(sd_bus *bus, const char *metodo, std::set<std::string> &a) {
  sd_bus_message *r = nullptr;
  sd_bus_error e = SD_BUS_ERROR_NULL;
  if (sd_bus_call_method(bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", metodo, &e, &r, "") >= 0 &&
      sd_bus_message_enter_container(r, 'a', "s") >= 0) {
    const char *n = nullptr;
    while (sd_bus_message_read(r, "s", &n) > 0)
      if (n && n[0] != ':') a.insert(n);
  }
  sd_bus_error_free(&e);
  sd_bus_message_unref(r);
}
#endif

static bool enElPath(const std::string &programa) {
  const char *path = std::getenv("PATH");
  const std::string p = path ? path : "/usr/local/bin:/usr/bin:/bin";
  for (size_t i = 0; i <= p.size();) {
    const size_t f = std::min(p.find(':', i), p.size());
    if (f > i && ::access((p.substr(i, f - i) + "/" + programa).c_str(), X_OK) == 0) return true;
    i = f + 1;
  }
  return false;
}

Visto mira() {
  Visto v;
  if (const char *e = std::getenv("XDG_CURRENT_DESKTOP")) v.escritorio = e;
#ifdef HAVE_WAYLAND_WM
  if (wl_display *dpy = wl_display_connect(nullptr)) {
    v.wayland = true;
    wl_registry *reg = wl_display_get_registry(dpy);
    static const wl_registry_listener oye = {alGlobal, alQuitar};
    wl_registry_add_listener(reg, &oye, &v.globales);
    wl_display_roundtrip(dpy);
    wl_registry_destroy(reg);
    wl_display_disconnect(dpy);
  }
#endif
#ifdef HAVE_SDBUS
  sd_bus *bus = nullptr;
  if (abrirBusUsuario(&bus) >= 0 && bus) {
    v.busUsuario = true;
    nombresDe(bus, "ListNames", v.bus);
    nombresDe(bus, "ListActivatableNames", v.bus);
    sd_bus_flush_close_unref(bus);
  }
#endif
  for (const char *p : {"kscreen-doctor", "wl-copy", "notify-send"})
    if (enElPath(p)) v.programas.insert(p);
  return v;
}

}  // namespace entorno
