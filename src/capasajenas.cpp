/* capasajenas.cpp — ver capasajenas.h */
#include "capasajenas.h"

#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <signal.h>

#include "util.h"

namespace ajenas {
namespace {

double ahora() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
}

/* el arranque de un proceso (el campo 22 de /proc/<pid>/stat), como lo cuenta vkDaedalus (prefix_holder.hpp) */
bool arranque(long pid, uint64_t &ticks) {
  std::string st;
  if (!readSmallFile("/proc/" + std::to_string(pid) + "/stat", st)) return false;
  const size_t p = st.rfind(')');
  if (p == std::string::npos) return false;
  const char *s = st.c_str() + p + 1;
  for (int campo = 3; campo <= 22; campo++) {
    while (*s == ' ') s++;
    if (!*s) return false;
    if (campo == 22) {
      char *fin = nullptr;
      ticks = std::strtoull(s, &fin, 10);
      return fin != s;
    }
    while (*s && *s != ' ') s++;
  }
  return false;
}

/* el menu de vkDaedalus abierto en algun juego (ver capasajenas.h) */
bool menuAbierto() {
  const char *rt = std::getenv("ODYSSEYVK_AJENAS_DIR");   /* para las pruebas: otra carpeta que $XDG_RUNTIME_DIR */
  if (!rt || !*rt) rt = std::getenv("XDG_RUNTIME_DIR");
  if (!rt || !*rt) return false;
  DIR *d = ::opendir(rt);
  if (!d) return false;
  bool abierto = false;
  while (dirent *e = ::readdir(d)) {
    if (std::strncmp(e->d_name, "vkdaedalus-input-", 17) != 0) continue;
    const std::string r = std::string(rt) + "/" + e->d_name;
    const int fd = ::open(r.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) continue;
    uint64_t quien = 0;
    const bool leido = ::pread(fd, &quien, sizeof quien, 0) == (ssize_t)sizeof quien;
    ::close(fd);
    if (!leido || quien == 0) continue;
    const long pid = (long)(int32_t)(quien & 0xFFFFFFFFu);
    uint64_t t = 0;
    if (pid > 0 && arranque(pid, t) && ((t << 32) | (quien & 0xFFFFFFFFu)) == quien) {
      abierto = true;
      break;
    }
  }
  ::closedir(d);
  return abierto;
}

/* `clave = valor` de un fichero de ajustes (el ultimo que haya) */
std::string valorConf(const std::string &txt, const std::string &clave) {
  std::string v;
  size_t i = 0;
  while (i < txt.size()) {
    const size_t f = std::min(txt.find('\n', i), txt.size());
    std::string l = strTrim(txt.substr(i, f - i));
    i = f + 1;
    const size_t ig = l.find('=');
    if (l.empty() || l[0] == '#' || ig == std::string::npos) continue;
    if (strTrim(l.substr(0, ig)) == clave) v = strTrim(l.substr(ig + 1));
  }
  return v;
}

/* lo de MANGOHUD_CONFIG («fps,position=top-right,no_display»): la clave y su valor ("" si va sola) */
std::map<std::string, std::string> opcionesMango(const std::string &s) {
  std::map<std::string, std::string> o;
  size_t i = 0;
  while (i <= s.size()) {
    const size_t f = std::min(s.find(',', i), s.size());
    const std::string t = strTrim(s.substr(i, f - i));
    i = f + 1;
    if (t.empty()) continue;
    const size_t ig = t.find('=');
    o[strTrim(t.substr(0, ig))] = ig == std::string::npos ? "" : strTrim(t.substr(ig + 1));
  }
  return o;
}

/* la esquina de un HUD de ancho `w` y alto `h` (de 0 a 1) segun su `position` de MangoHud */
Zona esquina(const std::string &pos, float w, float h) {
  const bool der = pos.find("right") != std::string::npos, centroX = pos.find("center") != std::string::npos;
  const bool abajo = pos.find("bottom") != std::string::npos, medio = pos.find("middle") != std::string::npos;
  const float x0 = der ? 1.0f - w : (centroX ? 0.5f - w * 0.5f : 0.0f);
  const float y0 = abajo ? 1.0f - h : (medio ? 0.5f - h * 0.5f : 0.0f);
  return {x0, y0, x0 + w, y0 + h};
}

struct Lento {
  pid_t pid = -1;
  double cuando = -1e9;
  bool mango = false, vkd = false, hudVkd = false, fpsVkd = false, mako = false;
  std::string exe, fgHost;
  std::string posMango = "top-left";
};

/* (v1.26) EL JUEGO DE DENTRO DE GAMESCOPE. Rodolfo: «activar el framegen en raji no mostro los frames generados, cualquier
   modo debe mostrarlos si se activa framegen, solo debe mostrarse el del juego si se desactiva». Raji va dentro de
   gamescope: la ventana del 3D es la de gamescope, y todo lo de aqui se miraba en ESE proceso. Su registro lo decia:
   «[fg] gamescope · MAKO no cargado en el juego · su perfil: generacion apagada» (el perfil de MAKO de un ejecutable
   llamado «gamescope», que no existe), asi que el menu del cuadrito cambiaba ese perfil y el cuadrito no sabia que el
   juego generaba. Con la ventana de gamescope se busca el juego entre sus descendientes: el de mas memoria que no sea
   de los suyos (su Xwayland), ni del lanzador de Steam, ni de los de Wine. Se vuelve a buscar mientras el juego arranca
   (primero pasa su lanzador) y despues se deja quieto mientras siga vivo */
bool esGamescope(pid_t pid) {
  std::string comm;
  return pid > 0 && readSmallFile("/proc/" + std::to_string((long)pid) + "/comm", comm) && strTrim(comm).rfind("gamescope", 0) == 0;
}
pid_t juegoDentroDe(pid_t gs) {
  struct Proc {
    pid_t padre = 0;
    long rss = 0;
    std::string comm;
  };
  std::map<pid_t, Proc> ps;
  DIR *d = ::opendir("/proc");
  if (!d) return 0;
  while (dirent *e = ::readdir(d)) {
    if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
    std::string st;
    if (!readSmallFile(std::string("/proc/") + e->d_name + "/stat", st)) continue;
    const size_t a = st.find('('), b = st.rfind(')');
    if (a == std::string::npos || b == std::string::npos || b < a) continue;
    Proc p;
    p.comm = st.substr(a + 1, b - a - 1);
    /* tras el nombre: estado, padre y, veinte campos despues, las paginas en memoria (el 24 de /proc/PID/stat) */
    char estado = 0;
    long padre = 0, salto = 0, rss = 0;
    const char *resto = st.c_str() + b + 1;
    if (std::sscanf(resto, " %c %ld", &estado, &padre) != 2) continue;
    int campo = 2;
    for (const char *q = resto; *q; q++) {
      if (*q != ' ') continue;
      campo++;
      if (campo == 24) {
        rss = std::atol(q + 1);
        break;
      }
    }
    (void)salto;
    p.padre = (pid_t)padre, p.rss = rss;
    ps[(pid_t)std::atol(e->d_name)] = p;
  }
  ::closedir(d);
  static const char *kNoSon[] = {"Xwayland",      "gamescope",   "wineserver",   "explorer.exe", "services.exe", "winedevice.exe", "plugplay.exe",
                                 "svchost.exe",   "rpcss.exe",   "xalia.exe",    "steam.exe",    "tabtip.exe",   "conhost.exe",    "start.exe",
                                 "mako-fg-host",  "reaper",      "pv-",          "pressure-vess", "bwrap",       "steam-launch-",  "python",
                                 "proton",        "odysseyvk",   "env",          "sh",           "bash",         "srt-",           "gameoverlayui"};
  pid_t mejor = 0;
  long mas = 0;
  for (const auto &[pid, p] : ps) {
    if (pid == gs) continue;
    bool dentro = false;
    pid_t q = p.padre;
    for (int k = 0; k < 40 && q > 1; k++) {
      if (q == gs) {
        dentro = true;
        break;
      }
      const auto it = ps.find(q);
      if (it == ps.end()) break;
      q = it->second.padre;
    }
    if (!dentro) continue;
    bool suyo = false;
    for (const char *n : kNoSon) {
      const size_t ln = std::strlen(n);
      /* los cortos (env, sh, bash), enteros; los demas, por su principio (el nombre llega cortado a 15 letras) */
      if (ln <= 4 ? p.comm == n : p.comm.compare(0, ln, n) == 0) suyo = true;
    }
    if (suyo || p.rss <= mas) continue;
    mas = p.rss, mejor = pid;
  }
  return mejor;
}
pid_t juegoDe(pid_t ventana) {
  static pid_t deQuien = 0, juego = 0;
  static double hallado = -1e9, mirado = -1e9;
  if (!esGamescope(ventana)) return ventana;
  const double t = ahora();
  const bool vivo = juego > 0 && ::kill(juego, 0) == 0;
  /* el primer minuto y medio se vuelve a buscar cada 6 s (el lanzador da paso al juego); despues, solo si se fue */
  if (ventana != deQuien || !vivo || (t - hallado < 90.0 && t - mirado >= 6.0)) {
    const pid_t nuevo = juegoDentroDe(ventana);
    if (ventana != deQuien || !vivo) hallado = t;
    deQuien = ventana, mirado = t;
    if (nuevo > 0) juego = nuevo;
    else if (!vivo) juego = 0;
  }
  return juego > 0 ? juego : ventana;
}

void mirarJuego(pid_t ventana, Lento &l) {
  l = Lento{};
  l.pid = ventana;
  if (ventana <= 0) return;
  const pid_t pid = juegoDe(ventana);   /* (v1.26) el de dentro de gamescope, si la ventana es de gamescope */
  const std::string base = "/proc/" + std::to_string((long)pid);
  /* sus bibliotecas: la de MangoHud y la de vkDaedalus (libvkdaedalus.so; su gancho de entrada es otra) */
  std::ifstream maps(base + "/maps");
  std::string linea;
  while (std::getline(maps, linea)) {
    if (!l.mango && linea.find("libMangoHud") != std::string::npos) l.mango = true;
    if (!l.vkd && linea.find("/libvkdaedalus.so") != std::string::npos) l.vkd = true;
    if (!l.mako && linea.find("/libmako-render.so") != std::string::npos) l.mako = true;   /* (v1.18) */
  }
  /* (v1.18) su ejecutable, el que nombra su perfil de MAKO: el primero de su linea de ordenes, sin la carpeta (en Wine
     es una ruta de Windows: «S:\steamapps\...\Raji-Win64-Shipping.exe») */
  {
    std::string cmd;
    if (readSmallFile(base + "/cmdline", cmd) && !cmd.empty()) {
      std::string a0 = cmd.substr(0, cmd.find('\0'));
      const size_t s = a0.find_last_of("/\\");
      l.exe = s == std::string::npos ? a0 : a0.substr(s + 1);
    }
    /* (v1.26) la ventana es de gamescope y su juego aun no ha salido: no hay ejecutable (no «gamescope») */
    if (pid == ventana && esGamescope(ventana)) l.exe.clear();
  }
  /* su entorno: MANGOHUD_CONFIG y el fichero de MangoHud que use */
  std::string env;
  {
    std::ifstream f(base + "/environ", std::ios::binary);
    env.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  }
  std::map<std::string, std::string> vars;
  for (size_t i = 0; i < env.size();) {
    const size_t f = std::min(env.find('\0', i), env.size());
    const std::string kv = env.substr(i, f - i);
    i = f + 1;
    const size_t ig = kv.find('=');
    if (ig != std::string::npos) vars[kv.substr(0, ig)] = kv.substr(ig + 1);
  }
  if (vars.count("MAKO_FG_HOST")) l.fgHost = vars["MAKO_FG_HOST"];   /* (v1.18) */
  if (l.mango) {
    std::map<std::string, std::string> op;
    if (vars.count("MANGOHUD_CONFIG")) op = opcionesMango(vars["MANGOHUD_CONFIG"]);
    std::string fichero = vars.count("MANGOHUD_CONFIGFILE") ? vars["MANGOHUD_CONFIGFILE"] : std::string();
    if (fichero.empty()) {
      const char *xc = std::getenv("XDG_CONFIG_HOME");
      const char *home = std::getenv("HOME");
      fichero = (xc && *xc ? std::string(xc) : std::string(home ? home : "") + "/.config") + "/MangoHud/MangoHud.conf";
    }
    std::string txt;
    if (readSmallFile(fichero, txt)) {
      if (!op.count("position") && !valorConf(txt, "position").empty()) op["position"] = valorConf(txt, "position");
      if (!op.count("no_display") && txt.find("\nno_display") != std::string::npos) op["no_display"] = "";
    }
    if (op.count("no_display")) l.mango = false;   /* cargado pero escondido */
    if (op.count("position") && !op["position"].empty()) l.posMango = op["position"];
  }
  if (l.vkd) {
    const char *xc = std::getenv("XDG_CONFIG_HOME");
    const char *home = std::getenv("HOME");
    const std::string conf = (xc && *xc ? std::string(xc) : std::string(home ? home : "") + "/.config") + "/vkdaedalus/settings.conf";
    std::string txt;
    if (readSmallFile(conf, txt)) {
      l.hudVkd = strLower(valorConf(txt, "hud")) == "true";
      const std::string items = "," + valorConf(txt, "hudItems") + ",";
      l.fpsVkd = l.hudVkd && items.find(",fps,") != std::string::npos;
    }
  }
}

}  // namespace

pid_t juegoDeLaVentana(pid_t ventana) { return ventana > 0 ? juegoDe(ventana) : ventana; }

Estado mirar(pid_t pid) {
  static Lento l;
  const double t = ahora();
  if (pid != l.pid || t - l.cuando > 3.0) {
    mirarJuego(pid, l);
    l.cuando = t;
  }
  Estado e;
  e.menuVkd = menuAbierto();
  e.mangohud = l.mango;
  e.hudVkd = l.hudVkd;
  e.fpsVkd = l.fpsVkd;
  e.mako = l.mako, e.exe = l.exe, e.fgHost = l.fgHost;
  if (e.menuVkd) {
    e.planas.push_back({0.0f, 0.0f, 1.0f, 1.0f});
    return e;
  }
  /* MEDIDO a ojo, con holgura: MangoHud de fabrica (FPS, tiempos, CPU, GPU) mide unos 400 x 300 en 1080p; el HUD
     de vkDaedalus, de uno a tres renglones arriba a la izquierda */
  if (e.mangohud) e.planas.push_back(esquina(l.posMango, 0.22f, 0.30f));
  if (e.hudVkd) e.planas.push_back({0.0f, 0.0f, 0.20f, 0.12f});
  return e;
}

}  // namespace ajenas
