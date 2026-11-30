/* prueba_cadencia.cpp — (v1.18) src/cadencia.h sin visor ni video: llegadas de cuadros de mentira, cuantizadas al
   refresco del monitor (165 Hz) como las de verdad, con cuadros perdidos y cuadros de mas. Mira que 23,976, 24 y 25
   salen pelicula y 30, 50 y 60 no; que aguanta un 5 % de cuadros perdidos y un 5 % de mas; que tarda unos segundos
   en ponerse y en quitarse; y que sin cuadros no dice nada.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_cadencia.cpp -o /tmp/prueba_cadencia && /tmp/prueba_cadencia
*/
#include "cadencia.h"

#include <cstdio>
#include <random>

static int fallos = 0;
static void dice(bool bien, const char *que) {
  std::printf("%s %s\n", bien ? "bien" : "MAL ", que);
  if (!bien) fallos++;
}

/* `seg` segundos de un video a `fps`, visto por un monitor a `hz`: cada cuadro llega en el primer refresco despues de
   su hora. `pierde` y `demas`: la parte de cuadros que no llegan y de llegadas de mas (a cualquier hora) */
static void corre(Cadencia &c, double &t, double seg, double fps, double hz, double pierde, double demas, unsigned semilla,
                  double *cuandoCambio = nullptr) {
  std::mt19937 g(semilla);
  std::uniform_real_distribution<double> u(0.0, 1.0);
  const double fin = t + seg;
  double cuadroT = t, lazo = t;
  while (lazo < fin) {
    lazo += 1.0 / hz;                       /* una vuelta del visor */
    while (cuadroT <= lazo) {               /* los cuadros del video que tocaban antes de esta vuelta */
      if (u(g) >= pierde) c.cuadro(lazo);
      cuadroT += 1.0 / fps;
    }
    if (u(g) < demas * fps / hz) c.cuadro(lazo);
    if (c.mirar(lazo) && cuandoCambio) *cuandoCambio = lazo;
  }
  t = fin;
}

int main() {
  const struct {
    double fps;
    bool peli;
  } casos[] = {{23.976, true}, {24.0, true}, {25.0, true}, {29.97, false}, {30.0, false}, {50.0, false}, {59.94, false}, {60.0, false}, {12.0, false}};
  for (const auto &k : casos) {
    Cadencia c;
    double t = 100.0;
    corre(c, t, 12.0, k.fps, 164.98, 0.0, 0.0, 1);
    char que[96];
    std::snprintf(que, sizeof que, "%.3f cuadros por segundo: mide %.2f y %s", k.fps, c.fps, k.peli ? "es pelicula" : "no es pelicula");
    dice(c.pelicula == k.peli && std::fabs(c.fps - k.fps) < 0.15, que);
  }
  {
    Cadencia c;
    double t = 0.0;
    corre(c, t, 12.0, 23.976, 164.98, 0.05, 0.05, 7);
    std::printf("     con un 5 %% perdidos y un 5 %% de mas: mide %.2f, a su paso el %.0f %%\n", c.fps, 100.0 * c.alPaso);
    dice(c.pelicula && std::fabs(c.fps - 23.976) < 0.25, "23,976 con cuadros perdidos y de mas: sigue siendo pelicula");
  }
  {
    Cadencia c;
    double t = 0.0;
    corre(c, t, 12.0, 23.976, 119.88, 0.0, 0.0, 3);
    dice(c.pelicula, "en un monitor a 119,88 Hz tambien");
    corre(c, t, 12.0, 23.976, 59.94, 0.0, 0.0, 3);
    dice(c.pelicula, "y a 59,94 Hz");
  }
  {
    Cadencia c;
    double t = 0.0, cuando = -1.0;
    corre(c, t, 20.0, 24.0, 164.98, 0.0, 0.0, 5, &cuando);
    std::printf("     se pone a los %.1f s\n", cuando);
    dice(c.pelicula && cuando > 5.0 && cuando < 8.5, "tarda unos segundos en ponerse");
    const double t0 = t;
    cuando = -1.0;
    corre(c, t, 20.0, 60.0, 164.98, 0.0, 0.0, 5, &cuando);
    std::printf("     y se quita a los %.1f s de pasar a 60\n", cuando - t0);
    dice(!c.pelicula && cuando - t0 > 3.0 && cuando - t0 < 9.0, "y unos segundos en quitarse");
  }
  {
    Cadencia c;
    double t = 0.0;
    for (int k = 0; k < 200; k++) c.mirar(t += 0.1);
    dice(!c.pelicula && c.fps == 0.0, "sin cuadros no dice nada");
  }
  {
    /* (segunda vuelta) llegadas a saltos, como las de una captura: cada cuadro hasta 12 ms antes o despues de su hora */
    Cadencia c;
    std::mt19937 g(5);
    std::uniform_real_distribution<double> u(-1.0, 1.0);
    double peor = 0.0;
    bool siempre = true;
    for (int k = 0; k < 24 * 60; k++) {
      const double t = 1.0 + k / 23.976 + 0.012 * u(g);
      c.cuadro(t);
      c.mirar(t);
      if (k > 24 * 10) peor = std::max(peor, std::fabs(c.fps - 23.976)), siempre = siempre && c.pelicula;
    }
    std::printf("     23,976 con saltos de +-12 ms, un minuto: lo que mas se aparta la medida, %.2f\n", peor);
    dice(siempre && peor < 0.3, "con las llegadas a saltos sigue midiendo 23,976 y sigue siendo pelicula");
  }
  std::printf(fallos ? "%d fallos\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
