/* anticheat.cpp — (v1.18) ver anticheat.h */
#include "anticheat.h"

#include "../capa/anticheat.h"
#include "integraciones.h"
#include "util.h"

#include <sys/stat.h>

#include <cstdlib>
#include <map>
#include <mutex>

namespace anticheat {
namespace {

/* el valor de la primera clave "k" de un .acf o .vdf de texto: "k"  "valor" */
std::string valor(const std::string &t, const char *k, size_t desde = 0, size_t *sigue = nullptr) {
  const std::string c = std::string("\"") + k + "\"";
  const size_t p = t.find(c, desde);
  if (p == std::string::npos) return {};
  const size_t a = t.find('"', p + c.size()), b = a == std::string::npos ? a : t.find('"', a + 1);
  if (a == std::string::npos || b == std::string::npos) return {};
  if (sigue) *sigue = b + 1;
  return t.substr(a + 1, b - a - 1);
}
std::string sello(const std::string &ruta) {
  struct stat st{};
  if (::stat(ruta.c_str(), &st) != 0) return "-";
  return std::to_string((long long)st.st_mtime) + ":" + std::to_string((long long)st.st_size);
}
/* las bibliotecas de Steam: la suya y las de libraryfolders.vdf */
std::vector<std::string> bibliotecas() {
  std::vector<std::string> v;
  const std::string raiz = integ::raizSteam();
  if (raiz.empty()) return v;
  v.push_back(raiz);
  std::string vdf;
  if (readSmallFile(raiz + "/steamapps/libraryfolders.vdf", vdf)) {
    size_t p = 0;
    for (;;) {
      size_t sig = 0;
      const std::string r = valor(vdf, "path", p, &sig);
      if (r.empty()) break;
      v.push_back(r), p = sig;
    }
  }
  return v;
}
/* el appmanifest de un juego y la carpeta de steamapps donde esta */
bool manifiesto(const std::string &appid, std::string &ruta, std::string &steamapps) {
  for (const std::string &b : bibliotecas()) {
    const std::string r = b + "/steamapps/appmanifest_" + appid + ".acf";
    if (fileExists(r)) {
      ruta = r, steamapps = b + "/steamapps";
      return true;
    }
  }
  return false;
}
bool esAppid(const std::string &s) {
  if (s.empty() || s.size() > 10) return false;
  for (char c : s)
    if (c < '0' || c > '9') return false;
  return true;
}

std::mutex g_mx;
struct Visto {
  std::string sello, cual;
};
std::map<std::string, Visto> g_vistos;
struct Vac {
  std::string sello;
  std::set<uint32_t> con;
} g_vac;

}  // namespace

std::string carpetaDeJuego(const std::string &appid) {
  std::string ruta, steamapps, txt;
  if (!esAppid(appid) || !manifiesto(appid, ruta, steamapps) || !readSmallFile(ruta, txt)) return {};
  const std::string dir = valor(txt, "installdir");
  if (dir.empty() || dir.find('/') != std::string::npos || dir == "..") return {};
  return steamapps + "/common/" + dir;
}

std::string deJuego(const std::string &appid) {
  if (!esAppid(appid)) return {};
  /* para las pruebas del panel y de la linea sin montar un Steam de mentira: «730=VAC,1234=EasyAntiCheat» */
  if (const char *p = std::getenv("ODYSSEYVK_ANTICHEAT_PRUEBA")) {
    const std::string t = std::string(",") + p + ",";
    const size_t a = t.find("," + appid + "=");
    if (a == std::string::npos) return {};
    const size_t b = a + appid.size() + 2;
    return t.substr(b, t.find(',', b) - b);
  }
  std::string ruta, steamapps;
  if (!manifiesto(appid, ruta, steamapps)) return {};
  const std::string appinfo = integ::raizSteam() + "/appcache/appinfo.vdf";
  const std::string sAppinfo = sello(appinfo);
  const std::string s = sello(ruta) + "|" + sAppinfo;
  std::lock_guard<std::mutex> g(g_mx);
  if (const auto it = g_vistos.find(appid); it != g_vistos.end() && it->second.sello == s) return it->second.cual;
  std::string cual = enCarpeta(carpetaDeJuego(appid));
  if (cual.empty() || cual == "anticheat") {
    if (g_vac.sello != sAppinfo) g_vac.sello = sAppinfo, g_vac.con = vacDeAppinfo(appinfo);
    if (g_vac.con.count((uint32_t)std::strtoul(appid.c_str(), nullptr, 10))) cual = "VAC";
  }
  g_vistos[appid] = {s, cual};
  return cual;
}

}  // namespace anticheat
