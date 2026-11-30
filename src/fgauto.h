#pragma once
/* fgauto.h — (v1.18) el flujo y el modo rendimiento de la generacion de cuadros de MAKO, probados solos.
   Rodolfo: «en el de mako solo pregunte la cifra de multiplicacion, el resto de los valores se prueban solos y se
   almacenan en un perfil automaticamente en el fondo» y «que si se considere la calidad al definir el valor de flujo».

   Lo que se elige en el menu del cuadrito de los FPS es el multiplicador. Con el, el visor prueba en el juego que corre,
   una tras otra, las combinaciones de `flow_scale` y `performance_mode` (cada una vale en marcha: MAKO vuelve a leer su
   conf.toml), mide los cuadros que salen de MAKO con cada una (el contador de la capa: reales + generados) y se queda con
   la de MAS CALIDAD que no cueste cuadros: no con la mas rapida. La elegida queda en el perfil de MAKO del juego (lo que
   usa MAKO) y apuntada en ~/.config/odysseyvk/fg-auto.conf, para no volver a probar la proxima vez que se elija ese
   multiplicador en ese juego (un clic en el multiplicador ya elegido la prueba de nuevo).

   El orden de calidad: sin modo rendimiento antes que con el (es otro modelo, mas ligero y peor), y dentro de cada uno, mas
   flujo antes que menos (el flujo es la resolucion a la que se calcula el movimiento).
   La regla (elegir): `mejor` = lo mas que saco alguna; basta con el 95 % de eso, o con el 97 % de los Hz del monitor si
   es menos (lo que pase de ahi no se ve). De las que no usan el modo rendimiento, la de mas flujo que baste. El modo
   rendimiento solo si saca mas de un 10 % sobre la mejor sin el: si no, la de mas flujo que quede a un 5 % de la mejor
   sin el. Y solo se llega a probar el modo rendimiento si sin el no se llego a los Hz del monitor (hacenFaltaMas).
   Aqui, lo que no toca ni MAKO ni el visor, para probarlo solo: tools/prueba_fgauto.cpp */
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace fgauto {

struct Candidato {
  int flujo = 85;            /* % */
  bool rendimiento = false;
};
struct Medida {
  Candidato c;
  double salida = 0.0;       /* cuadros por segundo que salen de MAKO (reales + generados) */
};

/* las dos tandas, cada una de mas a menos calidad */
inline std::vector<Candidato> primeros() { return {{100, false}, {85, false}, {75, false}, {50, false}}; }
inline std::vector<Candidato> segundos() { return {{100, true}, {75, true}, {50, true}}; }

/* lo que hay que asentar una combinacion antes de medirla, y cuantas lecturas (una por segundo) se promedian */
constexpr double kAsiento = 1.8;
constexpr int kLecturas = 3;

/* tras la primera tanda: hace falta probar tambien el modo rendimiento (ninguna llego a los Hz del monitor) */
inline bool hacenFaltaMas(const std::vector<Medida> &m, double hz) {
  if (!(hz > 0.0)) return false;   /* sin saber los Hz no hay a que llegar: la calidad manda */
  for (const Medida &x : m)
    if (x.salida >= 0.97 * hz) return false;
  return true;
}

/* la elegida (su indice en `m`), o -1 si no hay medidas que valgan */
inline int elegir(const std::vector<Medida> &m, double hz) {
  double mejor = 0.0, mejorSin = 0.0, mejorCon = 0.0;
  for (const Medida &x : m) {
    mejor = std::max(mejor, x.salida);
    (x.c.rendimiento ? mejorCon : mejorSin) = std::max(x.c.rendimiento ? mejorCon : mejorSin, x.salida);
  }
  if (!(mejor > 1.0)) return -1;
  const bool usaRendimiento = mejorCon > 1.10 * mejorSin;
  const double referencia = usaRendimiento ? mejor : mejorSin;
  double basta = 0.95 * referencia;
  if (hz > 0.0) basta = std::min(basta, 0.97 * hz);
  /* en orden de calidad: sin el modo rendimiento y de mas a menos flujo; luego con el */
  int elegida = -1;
  auto mejorQue = [&](int a, int b) {   /* a es de mas calidad que b */
    if (b < 0) return true;
    if (m[(size_t)a].c.rendimiento != m[(size_t)b].c.rendimiento) return !m[(size_t)a].c.rendimiento;
    return m[(size_t)a].c.flujo > m[(size_t)b].c.flujo;
  };
  for (int i = 0; i < (int)m.size(); i++) {
    if (m[(size_t)i].c.rendimiento && !usaRendimiento) continue;
    if (m[(size_t)i].salida < basta) continue;
    if (mejorQue(i, elegida)) elegida = i;
  }
  return elegida;
}

/* ---- la prueba, paso a paso (el visor la lleva en su bucle; aqui sin MAKO, para tools/prueba_fgauto.cpp) ----
   empezar() dice la primera combinacion que hay que poner; paso() se llama a cada vuelta con lo que sale ahora de MAKO y
   dice si hay que esperar, poner la siguiente (`c`) o si acabo (`c` = la elegida). SinMedida: acabo sin poder medir */
struct Prueba {
  enum Que { Esperar, Poner, Acabada, SinMedida };
  bool activa = false;
  std::vector<Candidato> cola;
  size_t i = 0;
  std::vector<Medida> hechas;
  bool segunda = false;
  double tPuesto = 0.0, tLectura = 0.0, suma = 0.0;
  int n = 0;

  Candidato empezar(double now) {
    *this = Prueba{};
    activa = true, cola = primeros(), tPuesto = now;
    return cola[0];
  }
  Que paso(double now, double salida, double hz, Candidato *c) {
    if (!activa) return Esperar;
    if (now - tPuesto < kAsiento || now - tLectura < 1.0) return Esperar;
    tLectura = now, suma += salida, n++;
    if (n < kLecturas) return Esperar;
    hechas.push_back({cola[i], suma / (double)n});
    i++, suma = 0.0, n = 0;
    if (i >= cola.size() && !segunda && hacenFaltaMas(hechas, hz)) {
      segunda = true;
      for (const Candidato &x : segundos()) cola.push_back(x);
    }
    if (i < cola.size()) {
      tPuesto = now;
      if (c) *c = cola[i];
      return Poner;
    }
    activa = false;
    const int e = elegir(hechas, hz);
    if (e < 0) return SinMedida;
    if (c) *c = hechas[(size_t)e].c;
    return Acabada;
  }
};

/* ---- lo apuntado: una linea «exe|modelo|xN = flujo rendimiento» por combinacion ya probada ---- */
inline std::string clave(const std::string &exe, int modelo, int multiplicador) {
  return exe + "|" + (modelo == 0 ? "lsfg" : "mako-fg") + "|x" + std::to_string(multiplicador);
}
inline std::map<std::string, Candidato> leerTodo(const std::string &ruta) {
  std::map<std::string, Candidato> r;
  std::ifstream f(ruta);
  std::string l;
  while (std::getline(f, l)) {
    if (l.empty() || l[0] == '#') continue;
    const size_t ig = l.rfind(" = ");
    if (ig == std::string::npos) continue;
    int flujo = 0, rend = 0;
    if (std::sscanf(l.c_str() + ig + 3, "%d %d", &flujo, &rend) != 2 || flujo < 25 || flujo > 100) continue;
    r[l.substr(0, ig)] = {flujo, rend != 0};
  }
  return r;
}
inline bool leer(const std::string &ruta, const std::string &k, Candidato *c) {
  const std::map<std::string, Candidato> t = leerTodo(ruta);
  const auto it = t.find(k);
  if (it == t.end()) return false;
  if (c) *c = it->second;
  return true;
}
inline bool guardar(const std::string &ruta, const std::string &k, const Candidato &c) {
  std::map<std::string, Candidato> t = leerTodo(ruta);
  t[k] = c;
  const std::string tmp = ruta + ".nuevo";
  {
    std::ofstream o(tmp, std::ios::trunc);
    if (!o) return false;
    o << "# OdysseyVK: el flujo y el modo rendimiento de la generacion de cuadros que el visor probo solo, por juego,\n"
         "# modelo y multiplicador (exe|modelo|xN = flujo% rendimiento). Borrar una linea la vuelve a probar\n";
    for (const auto &[kk, v] : t) o << kk << " = " << v.flujo << " " << (v.rendimiento ? 1 : 0) << "\n";
    if (!o) return false;
  }
  return std::rename(tmp.c_str(), ruta.c_str()) == 0;
}

}  // namespace fgauto
