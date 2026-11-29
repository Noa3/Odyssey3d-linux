/* anticheat.h — (v1.18) saber si un juego lleva anticheat, para no meter nada nuestro dentro de el.
   Rodolfo: «los juegos con dlss que tienen anticheat deberían usar una alternativa para la profundidad y que no se
   detecte».

   La capa de Vulkan (odysseyvk_capa.cpp) lee el bufer de profundidad DENTRO del proceso del juego, que es justo lo que
   hace una trampa de ver a traves de las paredes: a un anticheat le da igual para que se use. Asi que en un juego con
   anticheat la capa no entra: su linea de Steam sale sin ODYSSEYVK=1 (integraciones.cpp: `efectivo`), y si aun asi la
   cargan (una linea escrita a mano, la variable puesta para todo el escritorio) se queda inerte: no engancha nada, no pide
   extensiones y no abre memoria compartida. La profundidad del 3D y de los efectos sale entonces de la red, sobre la
   imagen que el visor captura de la pantalla: todo fuera del juego. Aqui no se esconde nada de nadie; no queda nada
   nuestro dentro del juego que encontrar.

   Como se sabe, sin internet:
     - por sus archivos: EasyAntiCheat, BattlEye y los demas dejan su carpeta o su lanzador en la del juego;
     - VAC no deja archivos: lo dice la cache de Steam (appcache/appinfo.vdf), que guarda las categorias de la tienda de
       cada juego; la 8 es «Valve Anti-Cheat». MEDIDO el 28-nov en la de Rodolfo (11 MB, formato 0x07564429): 3820
       aplicaciones, 112 con la categoria 8 (Counter-Strike 2, Team Fortress 2, Dota 2...); de sus 12 juegos instalados,
       ninguno con archivos de anticheat.
   Solo cabeceras y la biblioteca de C++: lo usan la capa (dentro del juego) y el programa (src/anticheat.cpp). */
#pragma once

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace anticheat {

/* el anticheat que delata el nombre de un archivo o una carpeta del juego, o nullptr. «anticheat» a secas es el de un
   nombre que lo dice sin ser de los conocidos */
inline const char *deNombre(const std::string &nombre) {
  std::string n = nombre;
  for (char &c : n) c = (char)std::tolower((unsigned char)c);
  auto empieza = [&](const char *p) { return n.rfind(p, 0) == 0; };
  auto acaba = [&](const char *p) { return n.size() >= std::strlen(p) && n.compare(n.size() - std::strlen(p), std::string::npos, p) == 0; };
  if (empieza("easyanticheat") || n == "start_protected_game.exe") return "EasyAntiCheat";
  if (n == "battleye" || empieza("beservice") || empieza("beclient") || empieza("bedaisy")) return "BattlEye";
  if (empieza("eaanticheat")) return "EA AntiCheat";
  if (empieza("gameguard") || n == "nprotect" || empieza("npggnt")) return "nProtect GameGuard";
  if (empieza("xigncode") || empieza("xhunter") || acaba(".xem")) return "XIGNCODE3";
  if (empieza("pnkbstr") || n == "punkbuster") return "PunkBuster";
  if (empieza("anticheatexpert") || empieza("ace-base")) return "Anti-Cheat Expert";
  if (empieza("denuvo-anti-cheat") || empieza("denuvo anti-cheat")) return "Denuvo Anti-Cheat";
  if (empieza("mhyprot") || empieza("hoyokprotect")) return "mhyprot";
  if (empieza("blackcipher")) return "Nexon Game Security";
  if (n == "equ8") return "EQU8";
  if (n.find("anticheat") != std::string::npos || n.find("anti-cheat") != std::string::npos || n.find("anti_cheat") != std::string::npos)
    return "anticheat";
  return nullptr;
}

/* mira la carpeta de un juego (hasta `niveles` carpetas hacia dentro y `tope` nombres: los anticheat van arriba, junto al
   ejecutable): el nombre del primero conocido; si solo hay un nombre que lo dice, «anticheat»; vacio si nada. No sigue
   enlaces ni abre ningun archivo: solo lee nombres */
inline std::string enCarpeta(const std::string &dir, int niveles = 4, long tope = 30000) {
  std::error_code ec;
  if (dir.empty() || !std::filesystem::is_directory(dir, ec)) return {};
  std::string generico;
  long vistos = 0;
  for (std::filesystem::recursive_directory_iterator it(dir, std::filesystem::directory_options::skip_permission_denied, ec), fin;
       !ec && it != fin; it.increment(ec)) {
    if (++vistos > tope) break;
    if (it.depth() + 1 >= niveles && it->is_directory(ec)) it.disable_recursion_pending();
    const char *a = deNombre(it->path().filename().string());
    if (!a) continue;
    if (std::strcmp(a, "anticheat") != 0) return a;
    generico = a;
  }
  return generico;
}

/* ---- VAC: la categoria 8 de la tienda, en la cache de Steam (appinfo.vdf, binario) ----
   La cabecera: un numero que dice el formato (0x07564427, 28 o 29) y el universo; desde el 29, donde empieza la tabla de
   cadenas (las claves van como su indice en ella; antes, como texto). Despues, una entrada por aplicacion: appid, tamano
   y, tras 40 bytes de sus fechas y huellas (60 desde el 28), su arbol de claves y valores:
     0 = un objeto (hasta un 8) · 1 = texto · 2 = entero de 32 · 3 = real · 4 y 6 = 4 bytes · 5 = texto ancho · 7 y 10 =
     entero de 64 · 8 u 11 = fin del objeto
   Lo que se busca es una clave «category_8» dentro de un objeto «category» (appinfo → common → category). */
namespace interno {
struct Lector {
  const std::vector<unsigned char> &b;
  size_t i, fin;
  const std::vector<std::string> *tabla;   /* nullptr: las claves van como texto */
  bool mal = false;
  uint32_t u32() {
    if (i + 4 > fin) { mal = true; return 0; }
    uint32_t v;
    std::memcpy(&v, b.data() + i, 4);
    i += 4;
    return v;
  }
  std::string texto() {
    size_t f = i;
    while (f < fin && b[f]) f++;
    if (f >= fin) { mal = true; return {}; }
    std::string s((const char *)b.data() + i, f - i);
    i = f + 1;
    return s;
  }
  std::string clave() {
    if (!tabla) return texto();
    const uint32_t k = u32();
    if (k >= tabla->size()) { mal = true; return {}; }
    return (*tabla)[k];
  }
  /* un objeto entero; cierto si dentro (a cualquier hondura) hay category → category_8 */
  bool objeto(const std::string &padre, int hondura) {
    bool hay = false;
    while (!mal && i < fin) {
      const unsigned char t = b[i++];
      if (t == 8 || t == 11) return hay;
      const std::string k = clave();
      if (mal) break;
      if (padre == "category" && k == "category_8") hay = true;
      switch (t) {
        case 0:
          if (hondura > 32) { mal = true; break; }
          if (objeto(k, hondura + 1)) hay = true;
          break;
        case 1: texto(); break;
        case 5:   /* texto ancho: de dos en dos hasta dos ceros */
          while (i + 2 <= fin && (b[i] || b[i + 1])) i += 2;
          if (i + 2 > fin) mal = true;
          else i += 2;
          break;
        case 2: case 3: case 4: case 6: u32(); break;
        case 7: case 10: u32(), u32(); break;
        default: mal = true;
      }
    }
    mal = true;   /* se acabo sin su fin */
    return hay;
  }
};
}  // namespace interno

/* los appid que llevan VAC segun esa appinfo.vdf; con *leida, si se pudo leer (otro formato, cortada: falso y vacio) */
inline std::set<uint32_t> vacDeAppinfo(const std::string &ruta, bool *leida = nullptr) {
  std::set<uint32_t> con;
  if (leida) *leida = false;
  std::ifstream f(ruta, std::ios::binary);
  if (!f) return con;
  const std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (b.size() < 16) return con;
  uint32_t formato;
  std::memcpy(&formato, b.data(), 4);
  if (formato != 0x07564427u && formato != 0x07564428u && formato != 0x07564429u) return con;
  size_t pos = 8, finEntradas = b.size();
  std::vector<std::string> tabla;
  if (formato == 0x07564429u) {
    uint64_t donde;
    std::memcpy(&donde, b.data() + 8, 8);
    if (donde < 16 || donde + 4 > b.size()) return con;
    pos = 16, finEntradas = (size_t)donde;
    uint32_t n;
    std::memcpy(&n, b.data() + donde, 4);
    size_t p = (size_t)donde + 4;
    if (n > 4u * 1000 * 1000) return con;
    tabla.reserve(n);
    for (uint32_t k = 0; k < n; k++) {
      size_t q = p;
      while (q < b.size() && b[q]) q++;
      if (q >= b.size()) return con;
      tabla.emplace_back((const char *)b.data() + p, q - p);
      p = q + 1;
    }
  }
  const size_t cabecera = formato == 0x07564427u ? 40 : 60;
  while (pos + 8 <= finEntradas) {
    uint32_t appid, tam;
    std::memcpy(&appid, b.data() + pos, 4);
    if (appid == 0) break;
    std::memcpy(&tam, b.data() + pos + 4, 4);
    pos += 8;
    if (tam < cabecera || pos + tam > finEntradas) return {};
    interno::Lector l{b, pos + cabecera, pos + tam, formato == 0x07564429u ? &tabla : nullptr};
    /* la raiz es un objeto sin su cabecera: claves y valores hasta su fin */
    const bool hay = l.objeto(std::string(), 0);
    if (l.mal) return {};
    if (hay) con.insert(appid);
    pos += tam;
  }
  if (leida) *leida = true;
  return con;
}

}  // namespace anticheat
