/* prueba_fgauto.cpp — (v1.18) la eleccion del flujo y el modo rendimiento de la generacion de cuadros (src/fgauto.h),
   sin MAKO ni visor: la regla con medidas inventadas y lo apuntado en un fichero de mentira.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_fgauto.cpp -o /tmp/prueba_fgauto && /tmp/prueba_fgauto [CARPETA]
*/
#include "fgauto.h"

#include <cstdio>

using fgauto::Medida;
static int fallos = 0;
static void caso(const char *que, const std::vector<Medida> &m, double hz, int flujo, bool rend) {
  const int i = fgauto::elegir(m, hz);
  const bool bien = i >= 0 && m[(size_t)i].c.flujo == flujo && m[(size_t)i].c.rendimiento == rend;
  std::printf("%s %-78s -> %s\n", bien ? "bien " : "FALLA", que,
              i < 0 ? "ninguna" : (std::to_string(m[(size_t)i].c.flujo) + " %" + (m[(size_t)i].c.rendimiento ? " con rendimiento" : "")).c_str());
  if (!bien) fallos++;
}

int main(int argc, char **argv) {
  /* el juego con tope (o limitado por el procesador): todas sacan lo mismo -> la de mas calidad */
  caso("todas iguales (juego con tope): la de mas flujo", {{{100, false}, 120}, {{85, false}, 121}, {{75, false}, 120}, {{50, false}, 121}}, 165, 100, false);
  /* el flujo cuesta: 100 pierde un 12 %, 85 un 3 % -> 85 (no la mas rapida, la de mas calidad que no cuesta) */
  caso("100 pierde un 12 % y 85 un 3 %: 85", {{{100, false}, 106}, {{85, false}, 117}, {{75, false}, 119}, {{50, false}, 121}}, 165, 85, false);
  /* todas pasan de los Hz del monitor: lo que sobra no se ve -> 100 */
  caso("todas por encima de los Hz del monitor: 100", {{{100, false}, 170}, {{85, false}, 190}, {{75, false}, 205}, {{50, false}, 230}}, 165, 100, false);
  /* solo 75 y 50 llegan a los Hz: 75 */
  caso("solo 75 y 50 llegan a los Hz del monitor: 75", {{{100, false}, 140}, {{85, false}, 152}, {{75, false}, 163}, {{50, false}, 180}}, 165, 75, false);
  /* el modo rendimiento saca un 6 % mas: no compensa lo que pierde de calidad */
  caso("el modo rendimiento gana un 6 %: no se usa",
       {{{100, false}, 80}, {{85, false}, 88}, {{75, false}, 92}, {{50, false}, 100}, {{100, true}, 101}, {{75, true}, 104}, {{50, true}, 106}}, 165, 50, false);
  /* el modo rendimiento saca un 30 % mas: se usa, y con el flujo mas alto que baste */
  caso("el modo rendimiento gana un 30 %: se usa, con el flujo mas alto que baste",
       {{{100, false}, 70}, {{85, false}, 76}, {{75, false}, 80}, {{50, false}, 86}, {{100, true}, 108}, {{75, true}, 111}, {{50, true}, 112}}, 165, 100, true);
  /* sin saber los Hz: solo cuenta el 95 % de la mejor */
  caso("sin saber los Hz del monitor: el 95 % de la mejor", {{{100, false}, 150}, {{85, false}, 170}, {{75, false}, 176}, {{50, false}, 180}}, 0, 75, false);
  if (fgauto::elegir({}, 165) != -1 || fgauto::elegir({{{100, false}, 0.0}}, 165) != -1) std::printf("FALLA sin medidas tiene que dar -1\n"), fallos++;
  /* hacenFaltaMas */
  const bool a = fgauto::hacenFaltaMas({{{100, false}, 120}, {{50, false}, 140}}, 165), b = fgauto::hacenFaltaMas({{{100, false}, 120}, {{50, false}, 163}}, 165),
             c = fgauto::hacenFaltaMas({{{100, false}, 120}}, 0);
  std::printf("%s hacenFaltaMas: sin llegar a los Hz si (%d), llegando no (%d), sin saber los Hz no (%d)\n", a && !b && !c ? "bien " : "FALLA", a, b, c);
  if (!(a && !b && !c)) fallos++;
  /* la prueba, paso a paso, con un juego de mentira: sin modo rendimiento el flujo cuesta (100 → 96, 85 → 108, 75 → 112,
     50 → 116) y con el sale 150: con el monitor a 165 Hz hace falta la segunda tanda, y gana el modo rendimiento con flujo 100 */
  {
    auto juego = [](const fgauto::Candidato &c) { return c.rendimiento ? 150.0 + (100 - c.flujo) * 0.05 : (c.flujo == 100 ? 96.0 : c.flujo == 85 ? 108.0 : c.flujo == 75 ? 112.0 : 116.0); };
    for (double hz : {165.0, 110.0}) {
      fgauto::Prueba p;
      fgauto::Candidato puesto = p.empezar(0.0), fin;
      int cambios = 1;
      double t = 0.0;
      fgauto::Prueba::Que q = fgauto::Prueba::Esperar;
      for (; t < 120.0 && p.activa; t += 0.25) {
        fgauto::Candidato c;
        q = p.paso(t, juego(puesto), hz, &c);
        if (q == fgauto::Prueba::Poner) puesto = c, cambios++;
        if (q == fgauto::Prueba::Acabada) fin = c;
      }
      const bool bien = q == fgauto::Prueba::Acabada && (hz == 165.0 ? cambios == 7 && fin.flujo == 100 && fin.rendimiento : cambios == 4 && fin.flujo == 85 && !fin.rendimiento);
      std::printf("%s la prueba entera con el monitor a %.0f Hz: %d combinaciones en %.0f s -> %d %%%s\n", bien ? "bien " : "FALLA", hz, cambios, t, fin.flujo,
                  fin.rendimiento ? " con rendimiento" : "");
      if (!bien) fallos++;
    }
    /* sin ninguna medida (ni contador ni cuadros): SinMedida */
    fgauto::Prueba p;
    p.empezar(0.0);
    fgauto::Prueba::Que q = fgauto::Prueba::Esperar;
    for (double t = 0.0; t < 60.0 && p.activa; t += 0.25) q = p.paso(t, 0.0, 0.0, nullptr);
    std::printf("%s sin medidas acaba en SinMedida\n", q == fgauto::Prueba::SinMedida ? "bien " : "FALLA");
    if (q != fgauto::Prueba::SinMedida) fallos++;
  }
  /* lo apuntado */
  const std::string ruta = std::string(argc > 1 ? argv[1] : "/tmp") + "/prueba-fg-auto.conf";
  std::remove(ruta.c_str());
  fgauto::Candidato x;
  bool bien = !fgauto::leer(ruta, fgauto::clave("Juego Raro-Win64.exe", 1, 3), &x);
  bien = bien && fgauto::guardar(ruta, fgauto::clave("Juego Raro-Win64.exe", 1, 3), {85, false});
  bien = bien && fgauto::guardar(ruta, fgauto::clave("Juego Raro-Win64.exe", 0, 3), {50, true});
  bien = bien && fgauto::guardar(ruta, fgauto::clave("Juego Raro-Win64.exe", 1, 3), {75, false});   /* la misma, otra vez */
  bien = bien && fgauto::leer(ruta, fgauto::clave("Juego Raro-Win64.exe", 1, 3), &x) && x.flujo == 75 && !x.rendimiento;
  bien = bien && fgauto::leer(ruta, fgauto::clave("Juego Raro-Win64.exe", 0, 3), &x) && x.flujo == 50 && x.rendimiento;
  bien = bien && !fgauto::leer(ruta, fgauto::clave("Juego Raro-Win64.exe", 1, 4), &x) && fgauto::leerTodo(ruta).size() == 2;
  std::printf("%s lo apuntado: guardar, volver a guardar y leer (con espacios en el nombre)\n", bien ? "bien " : "FALLA");
  if (!bien) fallos++;
  std::remove(ruta.c_str());
  std::printf(fallos ? "%d FALLOS\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
