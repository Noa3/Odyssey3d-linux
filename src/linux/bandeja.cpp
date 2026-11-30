/* bandeja.cpp — ver bandeja.h. */
#include "bandeja.h"
#include "bususuario.h"
#include "idioma.h"
#include "marca.h"

#include <systemd/sd-bus.h>
#include <unistd.h>

#include <cstdint>
#include <cstring>
#include <string>

namespace {
const char *kRuta = "/StatusNotifierItem";
const char *kIface = "org.kde.StatusNotifierItem";
/* (v1.28) el menu del clic derecho. Va en el mismo bus y con el mismo objeto Bandeja que el icono */
const char *kRutaMenu = "/MenuBar";
const char *kIfaceMenu = "com.canonical.dbusmenu";
enum MenuId { kMenuRaiz = 0, kMenu3D = 1, kMenuVideos = 2, kMenuHub = 3, kMenuSep = 4, kMenuSalir = 5 };

int propiedad(sd_bus *, const char *, const char *, const char *prop, sd_bus_message *reply, void *, sd_bus_error *) {
  if (!std::strcmp(prop, "Category")) return sd_bus_message_append(reply, "s", "ApplicationStatus");
  if (!std::strcmp(prop, "Id")) return sd_bus_message_append(reply, "s", "odysseyvk");
  if (!std::strcmp(prop, "Title")) return sd_bus_message_append(reply, "s", marca::nombre(marca::equipoSin3D()));   /* (v1.18) */
  if (!std::strcmp(prop, "Status")) return sd_bus_message_append(reply, "s", "Active");
  if (!std::strcmp(prop, "IconName")) return sd_bus_message_append(reply, "s", "odysseyvk");
  if (!std::strcmp(prop, "ItemIsMenu")) return sd_bus_message_append(reply, "b", 0);
  if (!std::strcmp(prop, "WindowId")) return sd_bus_message_append(reply, "i", 0);
  if (!std::strcmp(prop, "Menu")) return sd_bus_message_append(reply, "o", kRutaMenu);
  if (!std::strcmp(prop, "ToolTip")) {
    /* (sa(iiay)ss): icono, sin imagen, titulo y texto */
    int r = sd_bus_message_open_container(reply, 'r', "sa(iiay)ss");
    if (r < 0) return r;
    sd_bus_message_append(reply, "s", "odysseyvk");
    sd_bus_message_open_container(reply, 'a', "(iiay)");
    sd_bus_message_close_container(reply);
    sd_bus_message_append(reply, "ss", marca::nombre(marca::equipoSin3D()),
                          idioma::tr("Clic: ajustes · clic central: juegos · clic derecho: menú"));
    return sd_bus_message_close_container(reply);
  }
  return -EINVAL;
}

int metodo(sd_bus_message *m, void *userdata, sd_bus_error *) {
  Bandeja *b = static_cast<Bandeja *>(userdata);
  const char *miembro = sd_bus_message_get_member(m);
  if (b && miembro) {
    if (!std::strcmp(miembro, "Activate")) b->picado("clic");
    else if (!std::strcmp(miembro, "SecondaryActivate")) b->picado("medio");
    else if (!std::strcmp(miembro, "ContextMenu")) b->picado("clic");
  }
  return sd_bus_reply_method_return(m, "");
}

const sd_bus_vtable kTabla[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("Category", "s", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Id", "s", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Title", "s", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Status", "s", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("IconName", "s", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("ItemIsMenu", "b", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("WindowId", "i", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Menu", "o", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("ToolTip", "(sa(iiay)ss)", propiedad, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_METHOD("Activate", "ii", "", metodo, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("SecondaryActivate", "ii", "", metodo, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("ContextMenu", "ii", "", metodo, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Scroll", "is", "", metodo, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};

/* ---- el menu del clic derecho (com.canonical.dbusmenu, v1.28) -------------------------------- */

std::string menuRotulo(int id) {
  const bool sin3D = marca::equipoSin3D();
  switch (id) {
    case kMenu3D: return marca::pon(idioma::tr("3D encendido o apagado"), sin3D);
    case kMenuVideos: return marca::pon(idioma::tr("Vídeos y YouTube en 3D"), sin3D);
    case kMenuHub: return marca::pon(idioma::tr("Abrir OdysseyVK"), sin3D);
    case kMenuSalir: return marca::pon(idioma::tr("Cerrar OdysseyVK"), sin3D);
    default: return std::string();
  }
}

int propTexto(sd_bus_message *m, const char *nombre, const std::string &valor) {
  int r = sd_bus_message_open_container(m, 'e', "sv");
  if (r < 0) return r;
  sd_bus_message_append(m, "s", nombre);
  sd_bus_message_open_container(m, 'v', "s");
  sd_bus_message_append(m, "s", valor.c_str());
  sd_bus_message_close_container(m);
  return sd_bus_message_close_container(m);
}

int propBool(sd_bus_message *m, const char *nombre, bool valor) {
  int r = sd_bus_message_open_container(m, 'e', "sv");
  if (r < 0) return r;
  sd_bus_message_append(m, "s", nombre);
  sd_bus_message_open_container(m, 'v', "b");
  sd_bus_message_append(m, "b", valor ? 1 : 0);
  sd_bus_message_close_container(m);
  return sd_bus_message_close_container(m);
}

int propEntero(sd_bus_message *m, const char *nombre, int32_t valor) {
  int r = sd_bus_message_open_container(m, 'e', "sv");
  if (r < 0) return r;
  sd_bus_message_append(m, "s", nombre);
  sd_bus_message_open_container(m, 'v', "i");
  sd_bus_message_append(m, "i", valor);
  sd_bus_message_close_container(m);
  return sd_bus_message_close_container(m);
}

int menuPropiedades(sd_bus_message *m, Bandeja *b, int id) {
  if (id == kMenuRaiz) return propTexto(m, "children-display", "submenu");
  if (id == kMenuSep) {
    int r = propTexto(m, "type", "separator");
    if (r < 0) return r;
    return propBool(m, "visible", true);
  }
  if (id == kMenu3D) {
    const int estado = b ? b->estado3DMenu() : -1;
    int r = propTexto(m, "label", menuRotulo(id));
    if (r < 0) return r;
    if ((r = propBool(m, "enabled", estado >= 0)) < 0) return r;
    if ((r = propBool(m, "visible", true)) < 0) return r;
    if ((r = propTexto(m, "toggle-type", "checkmark")) < 0) return r;
    return propEntero(m, "toggle-state", estado == 1 ? 1 : 0);
  }
  if (id == kMenuVideos) {
    const bool puesto = b && b->estadoVideosMenu();
    int r = propTexto(m, "label", menuRotulo(id));
    if (r < 0) return r;
    if ((r = propBool(m, "enabled", true)) < 0) return r;
    if ((r = propBool(m, "visible", true)) < 0) return r;
    if ((r = propTexto(m, "toggle-type", "checkmark")) < 0) return r;
    return propEntero(m, "toggle-state", puesto ? 1 : 0);
  }
  int r = propTexto(m, "label", menuRotulo(id));
  if (r < 0) return r;
  if ((r = propBool(m, "enabled", true)) < 0) return r;
  return propBool(m, "visible", true);
}

int menuItem(sd_bus_message *m, Bandeja *b, int id) {
  int r = sd_bus_message_open_container(m, 'r', "ia{sv}av");
  if (r < 0) return r;
  if ((r = sd_bus_message_append(m, "i", id)) < 0) return r;
  if ((r = sd_bus_message_open_container(m, 'a', "{sv}")) < 0) return r;
  if ((r = menuPropiedades(m, b, id)) < 0) return r;
  if ((r = sd_bus_message_close_container(m)) < 0) return r;
  if ((r = sd_bus_message_open_container(m, 'a', "v")) < 0) return r;
  if (id == kMenuRaiz)
    for (int hijo = kMenu3D; hijo <= kMenuSalir; ++hijo) {
      if ((r = sd_bus_message_open_container(m, 'v', "(ia{sv}av)")) < 0) return r;
      if ((r = menuItem(m, b, hijo)) < 0) return r;
      if ((r = sd_bus_message_close_container(m)) < 0) return r;
    }
  if ((r = sd_bus_message_close_container(m)) < 0) return r;
  return sd_bus_message_close_container(m);
}

int propiedadMenu(sd_bus *, const char *, const char *, const char *prop, sd_bus_message *reply, void *, sd_bus_error *) {
  if (!std::strcmp(prop, "Version")) return sd_bus_message_append(reply, "u", 3u);
  if (!std::strcmp(prop, "TextDirection")) return sd_bus_message_append(reply, "s", "ltr");
  if (!std::strcmp(prop, "Status")) return sd_bus_message_append(reply, "s", "normal");
  if (!std::strcmp(prop, "IconThemePath")) {
    int r = sd_bus_message_open_container(reply, 'a', "s");
    if (r < 0) return r;
    return sd_bus_message_close_container(reply);
  }
  return -EINVAL;
}

int menuRespuesta(sd_bus_message *m, sd_bus_message *reply) {
  return sd_bus_send(sd_bus_message_get_bus(m), reply, nullptr);
}

int metodoMenu(sd_bus_message *m, void *userdata, sd_bus_error *) {
  Bandeja *b = static_cast<Bandeja *>(userdata);
  const char *miembro = sd_bus_message_get_member(m);
  if (!miembro) return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "sin metodo");
  if (!std::strcmp(miembro, "Event") || !std::strcmp(miembro, "EventGroup")) {
    if (!std::strcmp(miembro, "Event")) {
      int32_t id = 0;
      const char *evento = nullptr;
      if (sd_bus_message_read(m, "is", &id, &evento) >= 0 && evento && !std::strcmp(evento, "clicked") && b) {
        const char *accion = id == kMenu3D ? "3d" : id == kMenuVideos ? "videos" : id == kMenuHub ? "hub"
                              : id == kMenuSalir ? "salir" : nullptr;
        if (accion) b->menuElegido(accion);
      }
      return sd_bus_reply_method_return(m, "");
    }
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    sd_bus_message_open_container(reply, 'a', "i");
    sd_bus_message_close_container(reply);
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  if (!std::strcmp(miembro, "AboutToShow")) {
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    sd_bus_message_append(reply, "b", 1);   /* que vuelva a pedir la disposicion: los dos interruptores cambian */
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  if (!std::strcmp(miembro, "AboutToShowGroup")) {
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    for (int k = 0; k < 2; k++) {
      sd_bus_message_open_container(reply, 'a', "i");
      sd_bus_message_close_container(reply);
    }
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  if (!std::strcmp(miembro, "GetLayout")) {
    int32_t padre = kMenuRaiz, profundidad = -1;
    sd_bus_message_read(m, "ii", &padre, &profundidad);
    if (padre < kMenuRaiz || padre > kMenuSalir) padre = kMenuRaiz;
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    if ((r = sd_bus_message_append(reply, "u", 3u)) < 0 ||
        (r = menuItem(reply, b, padre)) < 0) {
      sd_bus_message_unref(reply);
      return r;
    }
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  if (!std::strcmp(miembro, "GetGroupProperties")) {
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    if ((r = sd_bus_message_open_container(reply, 'a', "(ia{sv})")) < 0) {
      sd_bus_message_unref(reply);
      return r;
    }
    for (int id = kMenuRaiz; id <= kMenuSalir; ++id) {
      if ((r = sd_bus_message_open_container(reply, 'r', "ia{sv}")) < 0 ||
          (r = sd_bus_message_append(reply, "i", id)) < 0 ||
          (r = sd_bus_message_open_container(reply, 'a', "{sv}")) < 0 ||
          (r = menuPropiedades(reply, b, id)) < 0 ||
          (r = sd_bus_message_close_container(reply)) < 0 ||
          (r = sd_bus_message_close_container(reply)) < 0) {
        sd_bus_message_unref(reply);
        return r;
      }
    }
    if ((r = sd_bus_message_close_container(reply)) < 0) {
      sd_bus_message_unref(reply);
      return r;
    }
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  if (!std::strcmp(miembro, "GetProperty")) {
    int32_t id = 0;
    const char *nombre = nullptr;
    sd_bus_message_read(m, "is", &id, &nombre);
    if (!nombre) nombre = "";
    sd_bus_message *reply = nullptr;
    int r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0) return r;
    std::string tipo;
    if (nombre && (!std::strcmp(nombre, "label") || !std::strcmp(nombre, "type") || !std::strcmp(nombre, "toggle-type") ||
                   !std::strcmp(nombre, "children-display")))
      tipo = "s";
    else if (nombre && (!std::strcmp(nombre, "enabled") || !std::strcmp(nombre, "visible")))
      tipo = "b";
    else if (nombre && !std::strcmp(nombre, "toggle-state"))
      tipo = "i";
    if (tipo == "s") {
      std::string valor = !std::strcmp(nombre, "children-display") ? std::string("submenu")
                          : !std::strcmp(nombre, "type")         ? std::string("separator")
                          : !std::strcmp(nombre, "toggle-type")  ? std::string("checkmark")
                                                                 : menuRotulo(id);
      sd_bus_message_open_container(reply, 'v', "s");
      sd_bus_message_append(reply, "s", valor.c_str());
      sd_bus_message_close_container(reply);
    } else if (tipo == "b") {
      const bool valor = !std::strcmp(nombre, "enabled") ? (id != kMenu3D || (b && b->estado3DMenu() >= 0)) : true;
      sd_bus_message_open_container(reply, 'v', "b");
      sd_bus_message_append(reply, "b", valor ? 1 : 0);
      sd_bus_message_close_container(reply);
    } else if (tipo == "i") {
      const int valor = id == kMenu3D ? ((b && b->estado3DMenu() == 1) ? 1 : 0)
                        : id == kMenuVideos ? ((b && b->estadoVideosMenu()) ? 1 : 0) : 0;
      sd_bus_message_open_container(reply, 'v', "i");
      sd_bus_message_append(reply, "i", valor);
      sd_bus_message_close_container(reply);
    } else {
      sd_bus_message_open_container(reply, 'v', "s");
      sd_bus_message_append(reply, "s", "");
      sd_bus_message_close_container(reply);
    }
    r = menuRespuesta(m, reply);
    sd_bus_message_unref(reply);
    return r;
  }
  return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_UNKNOWN_METHOD, "metodo de menu desconocido");
}

const sd_bus_vtable kTablaMenu[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("Version", "u", propiedadMenu, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("TextDirection", "s", propiedadMenu, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Status", "s", propiedadMenu, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("IconThemePath", "as", propiedadMenu, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_METHOD("GetLayout", "iias", "u(ia{sv}av)", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("GetGroupProperties", "aias", "a(ia{sv})", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("GetProperty", "is", "v", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("Event", "isvu", "", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("EventGroup", "a(isvu)", "ai", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("AboutToShow", "i", "b", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("AboutToShowGroup", "ai", "aiai", metodoMenu, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};
}  // namespace

Bandeja::~Bandeja() { quitar(); }

bool Bandeja::poner(std::string *err) {
  if (bus_) return true;
  int r = abrirBusUsuario(&bus_);
  if (r < 0) {
    if (err) *err = std::string("sin bus de sesion: ") + std::strerror(-r);
    bus_ = nullptr;
    return false;
  }
  nombre_ = "org.kde.StatusNotifierItem-" + std::to_string((long)::getpid()) + "-1";
  r = sd_bus_add_object_vtable(bus_, &objeto_, kRuta, kIface, kTabla, this);
  if (r >= 0) r = sd_bus_add_object_vtable(bus_, &menuObjeto_, kRutaMenu, kIfaceMenu, kTablaMenu, this);
  if (r >= 0) r = sd_bus_request_name(bus_, nombre_.c_str(), 0);
  if (r >= 0) {
    sd_bus_error e = SD_BUS_ERROR_NULL;
    r = sd_bus_call_method(bus_, "org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher",
                           "RegisterStatusNotifierItem", &e, nullptr, "s", nombre_.c_str());
    if (r < 0 && err) *err = std::string("la bandeja no lo acepto: ") + (e.message ? e.message : std::strerror(-r));
    sd_bus_error_free(&e);
  } else if (err) {
    *err = std::string("no se pudo publicar el icono o su menu: ") + std::strerror(-r);
  }
  if (r < 0) {
    quitar();
    return false;
  }
  return true;
}

void Bandeja::quitar() {
  if (objeto_) objeto_ = sd_bus_slot_unref(objeto_);
  if (menuObjeto_) menuObjeto_ = sd_bus_slot_unref(menuObjeto_);
  if (bus_) {
    if (!nombre_.empty()) sd_bus_release_name(bus_, nombre_.c_str());
    bus_ = sd_bus_flush_close_unref(bus_);
  }
}

void Bandeja::atender() {
  if (!bus_) return;
  for (int i = 0; i < 16 && sd_bus_process(bus_, nullptr) > 0; i++) {
  }
}
