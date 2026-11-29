/* prueba_anticheat.cpp — reconocer el anticheat de un juego (capa/anticheat.h): por los nombres de su carpeta y, VAC, por
   la cache de Steam (appinfo.vdf, aqui una de mentira en sus tres formatos). Sin Steam ni juegos: todo en una carpeta
   temporal que se borra al acabar.
   g++ -std=c++17 -O1 -Icapa tools/prueba_anticheat.cpp -o /tmp/anticheat && /tmp/anticheat   (la carpeta temporal, en $TMPDIR o /tmp) */
#include "anticheat.h"

#include <cstdio>
#include <cstdlib>
#include <unistd.h>

namespace fs = std::filesystem;

static int fallos = 0;
#define MIRA(c, que)                                           \
  do {                                                         \
    const bool bien_ = (c);                                    \
    if (!bien_) ++fallos;                                      \
    std::printf("%s  %s\n", bien_ ? "bien " : "MAL  ", que);   \
  } while (0)

static void toca(const fs::path &p) {
  fs::create_directories(p.parent_path());
  std::ofstream(p) << "x";
}

/* ---- una appinfo.vdf de mentira ---- */
static void u32(std::string &s, uint32_t v) { s.append((const char *)&v, 4); }
static void u64(std::string &s, uint64_t v) { s.append((const char *)&v, 8); }
struct Hace {
  bool conTabla;
  std::vector<std::string> tabla;
  void clave(std::string &s, const std::string &k) {
    if (!conTabla) {
      s += k, s.push_back('\0');
      return;
    }
    size_t i = 0;
    while (i < tabla.size() && tabla[i] != k) i++;
    if (i == tabla.size()) tabla.push_back(k);
    u32(s, (uint32_t)i);
  }
  /* appinfo { appid, common { name, category { category_N = 1 ... }, otro { category_8 = 1 } } } */
  std::string arbol(uint32_t appid, const std::vector<int> &categorias, bool trampa) {
    std::string s;
    s.push_back(0), clave(s, "appinfo");
    s.push_back(2), clave(s, "appid"), u32(s, appid);
    s.push_back(0), clave(s, "common");
    s.push_back(1), clave(s, "name"), s += "Un juego", s.push_back('\0');
    s.push_back(7), clave(s, "grande"), u64(s, 1234567890123ULL);
    s.push_back(0), clave(s, "category");
    for (int c : categorias) s.push_back(2), clave(s, "category_" + std::to_string(c)), u32(s, 1);
    s.push_back(8);
    if (trampa) {   /* la misma clave fuera de «category» no cuenta */
      s.push_back(0), clave(s, "otro");
      s.push_back(2), clave(s, "category_8"), u32(s, 1);
      s.push_back(8);
    }
    s.push_back(8);   /* common */
    s.push_back(8);   /* appinfo */
    s.push_back(8);   /* la raiz */
    return s;
  }
};
static std::string appinfo(uint32_t formato) {
  Hace h{formato == 0x07564429u, {}};
  const size_t cab = formato == 0x07564427u ? 40 : 60;
  std::string entradas;
  auto entrada = [&](uint32_t appid, const std::vector<int> &cats, bool trampa) {
    const std::string a = h.arbol(appid, cats, trampa);
    u32(entradas, appid), u32(entradas, (uint32_t)(cab + a.size()));
    entradas.append(cab, '\7');   /* fechas y huellas: bytes cualesquiera */
    entradas += a;
  };
  entrada(730, {1, 8, 27}, false);     /* con VAC */
  entrada(1002, {2, 22}, false);       /* sin */
  entrada(1003, {2}, true);            /* un category_8 que no esta en «category» */
  entrada(440, {8}, false);            /* con */
  u32(entradas, 0);
  std::string s;
  u32(s, formato), u32(s, 1);
  if (formato == 0x07564429u) {
    u64(s, 16 + entradas.size());
    s += entradas;
    u32(s, (uint32_t)h.tabla.size());
    for (const std::string &k : h.tabla) s += k, s.push_back('\0');
  } else {
    s += entradas;
  }
  return s;
}

int main() {
  using namespace anticheat;
  auto es = [](const char *nombre, const char *cual) {
    const char *a = deNombre(nombre);
    return cual ? (a && std::string(a) == cual) : a == nullptr;
  };
  MIRA(es("EasyAntiCheat", "EasyAntiCheat") && es("easyanticheat_x64.so", "EasyAntiCheat") && es("EasyAntiCheat_EOS_Setup.exe", "EasyAntiCheat") &&
           es("start_protected_game.exe", "EasyAntiCheat"),
       "EasyAntiCheat: su carpeta, su biblioteca, su instalador y su lanzador");
  MIRA(es("BattlEye", "BattlEye") && es("BEService_x64.exe", "BattlEye") && es("BEClient_x64.dll", "BattlEye"), "BattlEye: su carpeta y sus archivos");
  MIRA(es("EAAntiCheat.GameServiceLauncher.exe", "EA AntiCheat") && es("GameGuard.des", "nProtect GameGuard") && es("x3.xem", "XIGNCODE3") &&
           es("PnkBstrA.exe", "PunkBuster") && es("AntiCheatExpert", "Anti-Cheat Expert") && es("mhyprot2.sys", "mhyprot"),
       "los demas conocidos: EA, GameGuard, XIGNCODE3, PunkBuster, ACE, mhyprot");
  MIRA(es("MiJuegoAntiCheat.dll", "anticheat") && es("anti-cheat.cfg", "anticheat"), "un nombre que lo dice sin ser de los conocidos: «anticheat»");
  MIRA(es("Cyberpunk2077.exe", nullptr) && es("bin", nullptr) && es("battle.pak", nullptr) && es("beta.dll", nullptr) && es("gameguide.pdf", nullptr) &&
           es("denuvo.dll", nullptr) && es("steam_api64.dll", nullptr),
       "lo que no lo es: el ejecutable, battle.pak, beta.dll, gameguide.pdf, la proteccion de copia");

  const char *dondeTmp = std::getenv("TMPDIR");
  std::string plantilla = std::string(dondeTmp && dondeTmp[0] ? dondeTmp : "/tmp") + "/odysseyvk-prueba-anticheat-XXXXXX";
  const char *tmp = mkdtemp(plantilla.data());
  if (!tmp) {
    std::printf("no se pudo crear la carpeta temporal\n");
    return 1;
  }
  const fs::path base = tmp;
  toca(base / "limpio/bin/x64/Juego.exe"), toca(base / "limpio/archive/pc/content/basegame.archive");
  MIRA(enCarpeta((base / "limpio").string()).empty(), "un juego sin nada: vacio");
  toca(base / "eac/Juego.exe"), toca(base / "eac/EasyAntiCheat/Settings.json");
  MIRA(enCarpeta((base / "eac").string()) == "EasyAntiCheat", "con la carpeta EasyAntiCheat arriba");
  toca(base / "be/Game/Binaries/Win64/BattlEye/BEClient_x64.dll");
  MIRA(enCarpeta((base / "be").string()) == "BattlEye", "BattlEye a cuatro carpetas de hondo, junto al ejecutable");
  toca(base / "hondo/a/b/c/d/e/EasyAntiCheat/x");
  MIRA(enCarpeta((base / "hondo").string()).empty(), "a seis de hondo ya no se mira");
  toca(base / "dos/mi_anticheat.cfg"), toca(base / "dos/z/BattlEye/x");
  MIRA(enCarpeta((base / "dos").string()) == "BattlEye", "con un nombre generico y uno conocido, gana el conocido");
  toca(base / "generico/Tools/AntiCheatHelper.dll");
  MIRA(enCarpeta((base / "generico").string()) == "anticheat", "solo el generico: «anticheat»");
  MIRA(enCarpeta((base / "no-esta").string()).empty() && enCarpeta("").empty(), "una carpeta que no esta, o ninguna: vacio");

  for (uint32_t formato : {0x07564427u, 0x07564428u, 0x07564429u}) {
    const fs::path f = base / ("appinfo-" + std::to_string(formato & 0xff) + ".vdf");
    std::ofstream(f, std::ios::binary) << appinfo(formato);
    bool leida = false;
    const std::set<uint32_t> con = vacDeAppinfo(f.string(), &leida);
    char que[96];
    std::snprintf(que, sizeof que, "appinfo.vdf en el formato 0x%08x: 730 y 440 con VAC, los otros dos no", formato);
    MIRA(leida && con == std::set<uint32_t>({440, 730}), que);
  }
  {
    const std::string entera = appinfo(0x07564429u);
    const fs::path f = base / "cortada.vdf";
    std::ofstream(f, std::ios::binary) << entera.substr(0, entera.size() / 2);
    bool leida = true;
    MIRA(vacDeAppinfo(f.string(), &leida).empty() && !leida, "cortada por la mitad: no se lee y no dice nada");
    std::ofstream(base / "otra.vdf", std::ios::binary) << "esto no es una appinfo de Steam";
    leida = true;
    MIRA(vacDeAppinfo((base / "otra.vdf").string(), &leida).empty() && !leida, "otro archivo cualquiera: no se lee");
    leida = true;
    MIRA(vacDeAppinfo((base / "no-esta.vdf").string(), &leida).empty() && !leida, "sin archivo: no se lee");
  }
  std::error_code ec;
  fs::remove_all(base, ec);
  std::printf("%s\n", fallos ? "HAY FALLOS" : "todo bien");
  return fallos ? 1 : 0;
}
