/* bandeja.h — el icono de OdysseyVK en la bandeja del sistema (v1.03).

   Es un StatusNotifierItem (el protocolo de las bandejas de KDE y de casi todos los escritorios) por
   D-Bus de sesion: lo pone el servicio mientras corre. Un clic abre el panel de ajustes; el clic de
   en medio abre el panel en la pestana Juegos; el clic derecho abre un menu (com.canonical.dbusmenu)
   con el 3D de la ventana actual, los videos automaticos, el panel y cerrar el servicio (v1.28). */
#pragma once
#include <functional>
#include <string>

struct sd_bus;
struct sd_bus_slot;

class Bandeja {
 public:
  Bandeja() = default;
  ~Bandeja();
  Bandeja(const Bandeja &) = delete;
  Bandeja &operator=(const Bandeja &) = delete;
  /* registra el icono; false si no hay bus o no hay bandeja que lo acoja (se puede reintentar) */
  bool poner(std::string *err = nullptr);
  void quitar();
  bool puesta() const { return bus_ != nullptr; }
  /* lo que pasa al picar: `clic` (izquierdo) y `medio` */
  void alPicar(std::function<void(const std::string &)> fn) { alPicar_ = std::move(fn); }
  /* (v1.28) el menu del clic derecho: `3d` (alternar la ventana actual), `videos` (videos y
     YouTube automaticos), `hub` (abrir el panel) y `salir` (cerrar el servicio) */
  void alMenu(std::function<void(const std::string &)> fn) { alMenu_ = std::move(fn); }
  /* el estado que el menu pinta al abrirse: -1 = no hay visor abierto, 0 = 3D apagado, 1 = 3D
     puesto; y si los videos automaticos estan encendidos */
  void alEstado3D(std::function<int()> fn) { estado3D_ = std::move(fn); }
  void alEstadoVideos(std::function<bool()> fn) { estadoVideos_ = std::move(fn); }
  int estado3DMenu() const { return estado3D_ ? estado3D_() : -1; }
  bool estadoVideosMenu() const { return estadoVideos_ ? estadoVideos_() : false; }
  /* para el bucle del servicio: atender lo que llegue sin bloquear */
  void atender();
  void picado(const std::string &como) { if (alPicar_) alPicar_(como); }
  void menuElegido(const std::string &como) { if (alMenu_) alMenu_(como); }

 private:
  sd_bus *bus_ = nullptr;
  sd_bus_slot *objeto_ = nullptr;
  sd_bus_slot *menuObjeto_ = nullptr;   /* (v1.28) el objeto com.canonical.dbusmenu */
  std::string nombre_;
  std::function<void(const std::string &)> alPicar_;
  std::function<void(const std::string &)> alMenu_;
  std::function<int()> estado3D_;
  std::function<bool()> estadoVideos_;
};
