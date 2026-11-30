/* prueba_paso.cpp — (v1.18) src/paso.h sin visor ni video: una pelicula de 23,976 cuadros por segundo cuyos cuadros
   llegan a saltos (cada uno hasta `temblor` ms antes o despues de su hora, y alguno muy tarde), vista por un visor que da
   vueltas cada 1,5 ms. Compara lo que dura en pantalla cada cuadro enseñandolo al llegar (como siempre) y a paso fijo:
   la desviacion de esas duraciones y la peor. Mira que a paso fijo las duraciones salen parejas, que no se pierde ni se
   repite ningun cuadro con saltos de menos de medio cuadro, que el retraso medio es de medio cuadro, que el reloj
   sigue a un video que va un 0,1 % mas rapido o mas lento de lo dicho, y que con un cuadro muy tarde no se descoloca.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_paso.cpp -o /tmp/prueba_paso && /tmp/prueba_paso
*/
#include "paso.h"

#include <cstdio>
#include <random>
#include <vector>

static int fallos = 0;
static void dice(bool bien, const char *que) {
  std::printf("%s %s\n", bien ? "bien" : "MAL ", que);
  if (!bien) fallos++;
}
struct Medida {
  double desvLlegada = 0, desvPaso = 0, peorPaso = 0, retraso = 0;
  int perdidos = 0, mostrados = 0, cuadros = 0;
};
/* `seg` segundos de video a `fpsReal`, dicho al reloj como `fpsDicho`; cada cuadro llega con hasta ±temblor s de error
   y uno de cada `tardones` llega `tarde` s despues */
static Medida corre(double seg, double fpsReal, double fpsDicho, double temblor, int tardones, double tarde, unsigned semilla) {
  std::mt19937 g(semilla);
  std::uniform_real_distribution<double> u(-1.0, 1.0);
  std::vector<double> llegadas;
  for (int k = 0; k / fpsReal < seg; k++) llegadas.push_back(1.0 + k / fpsReal + temblor * u(g) + ((tardones > 0 && k % tardones == tardones - 1) ? tarde : 0.0));
  for (size_t k = 1; k < llegadas.size(); k++) llegadas[k] = std::max(llegadas[k], llegadas[k - 1] + 0.002);   /* en orden */
  PasoFijo p;
  p.poner(1.0, fpsDicho);
  std::vector<double> mostrado;
  std::vector<int> cual;
  size_t sig = 0;
  int ultimoLlegado = -1;
  for (double t = 1.0; t < 1.0 + seg + 0.2; t += 0.0015) {
    while (sig < llegadas.size() && llegadas[sig] <= t) p.llegada(t), ultimoLlegado = (int)sig, sig++;
    if (p.toca(t) && ultimoLlegado >= 0) mostrado.push_back(t), cual.push_back(ultimoLlegado);
  }
  Medida m;
  m.cuadros = (int)llegadas.size(), m.mostrados = (int)mostrado.size();
  auto desv = [](const std::vector<double> &v, size_t desde, double *peor) {
    double s = 0, ss = 0;
    int n = 0;
    std::vector<double> d;
    for (size_t k = desde + 1; k < v.size(); k++) d.push_back(v[k] - v[k - 1]);
    for (double x : d) s += x, ss += x * x, n++;
    const double med = n ? s / n : 0;
    if (peor) {
      *peor = 0;
      for (double x : d) *peor = std::max(*peor, std::fabs(x - med));
    }
    return n ? std::sqrt(std::max(0.0, ss / n - med * med)) : 0.0;
  };
  const size_t salto = 72;   /* los tres primeros segundos, mientras el reloj se coloca, no cuentan */
  m.desvLlegada = desv(llegadas, salto, nullptr);
  m.desvPaso = desv(mostrado, std::min(mostrado.size() ? mostrado.size() - 1 : 0, salto), &m.peorPaso);
  double r = 0;
  int n = 0;
  for (size_t k = salto; k < mostrado.size(); k++) r += mostrado[k] - llegadas[(size_t)cual[k]], n++;
  m.retraso = n ? r / n : 0;
  for (size_t k = 1; k < cual.size(); k++) m.perdidos += cual[k] - cual[k - 1] - 1;
  return m;
}

int main() {
  {
    const Medida m = corre(60.0, 23.976, 23.976, 0.012, 0, 0.0, 1);
    std::printf("     saltos de ±12 ms: al llegar, las duraciones bailan %.1f ms; a paso fijo, %.2f ms (la peor, %.1f) · retraso medio %.1f ms · %d de %d\n",
                1000 * m.desvLlegada, 1000 * m.desvPaso, 1000 * m.peorPaso, 1000 * m.retraso, m.mostrados, m.cuadros);
    dice(m.desvPaso < 0.0025 && m.desvLlegada > 0.008, "con saltos de ±12 ms, a paso fijo las duraciones salen parejas");
    dice(m.perdidos == 0 && m.mostrados >= m.cuadros - 2, "y no se pierde ningun cuadro");
    dice(m.retraso > 0.012 && m.retraso < 0.030, "el retraso medio es de medio cuadro");
  }
  {
    const Medida m = corre(60.0, 23.976, 23.976, 0.0, 0, 0.0, 2);
    dice(m.desvPaso < 0.0016 && m.perdidos == 0, "con llegadas perfectas, igual de parejo y sin perder nada");
  }
  {
    const Medida a = corre(120.0, 23.976 * 1.001, 23.976, 0.008, 0, 0.0, 3), b = corre(120.0, 23.976 * 0.999, 23.976, 0.008, 0, 0.0, 4);
    std::printf("     un 0,1 %% mas rapido: %.2f ms y %d perdidos · mas lento: %.2f ms y %d perdidos\n", 1000 * a.desvPaso, a.perdidos, 1000 * b.desvPaso, b.perdidos);
    dice(a.desvPaso < 0.003 && b.desvPaso < 0.003 && a.perdidos == 0 && b.perdidos == 0, "el reloj sigue a un video un 0,1 % mas rapido o mas lento de lo dicho");
  }
  {
    const Medida a = corre(60.0, 24.0, 23.976, 0.008, 0, 0.0, 5), b = corre(60.0, 25.0, 24.6, 0.008, 0, 0.0, 6);
    dice(a.perdidos <= 1 && b.perdidos <= 1 && a.desvPaso < 0.004 && b.desvPaso < 0.004, "y a 24 dicho como 23,976, y a 25 dicho como 24,6 (hasta un 2 %)");
  }
  {
    /* uno de cada 48 cuadros llega 60 ms tarde (un cuadro y medio) */
    const Medida m = corre(60.0, 23.976, 23.976, 0.006, 48, 0.060, 7);
    std::printf("     con un cuadro de cada 48 llegando 60 ms tarde: %.2f ms de baile, %d perdidos de %d\n", 1000 * m.desvPaso, m.perdidos, m.cuadros);
    dice(m.perdidos <= m.cuadros / 48 + 1 && m.desvPaso < 0.008, "un cuadro muy tarde cuesta ese cuadro, y el reloj no se descoloca");
  }
  {
    PasoFijo p;   /* sin poner: deja pasar cada cuadro en cuanto llega */
    const bool z = p.toca(0.9);
    p.llegada(1.0);
    const bool a = p.toca(1.0), b = p.toca(1.001);
    p.llegada(1.002);
    const bool c = p.toca(1.002);
    dice(!z && a && !b && c, "quitado, cada cuadro pasa en cuanto llega");
  }
  {
    /* una pausa de dos segundos: al volver, el primer cuadro espera su medio cuadro y los demas salen a paso */
    PasoFijo p;
    p.poner(0.0, 23.976);
    std::vector<double> mostrado;
    const double T = 1.0 / 23.976;
    std::vector<double> lleg;
    for (int k = 0; k < 48; k++) lleg.push_back(0.01 + k * T);
    for (int k = 0; k < 72; k++) lleg.push_back(4.0 + k * T);
    size_t sig = 0;
    for (double t = 0.0; t < 7.2; t += 0.0015) {
      while (sig < lleg.size() && lleg[sig] <= t) p.llegada(t), sig++;
      if (p.toca(t)) mostrado.push_back(t);
    }
    double peor = 0;
    int tras = 0;
    for (size_t k = 1; k < mostrado.size(); k++)
      if (mostrado[k - 1] > 4.0) peor = std::max(peor, std::fabs(mostrado[k] - mostrado[k - 1] - T)), tras++;
    std::printf("     tras una pausa de 2 s: %d cuadros, la duracion que mas se aparta, %.2f ms\n", tras, 1000 * peor);
    dice(tras >= 68 && peor < 0.004, "tras una pausa vuelve a paso desde el primer cuadro");
  }
  {
    using paso::refrescosPorCuadro;
    dice(refrescosPorCuadro(23.976, 119.88) == 5 && refrescosPorCuadro(24.0, 119.88) == 5 && refrescosPorCuadro(23.9, 120.0) == 5,
         "a 119,88 Hz una pelicula son cinco refrescos por cuadro (medida como 23,9, 23,976 o 24)");
    dice(refrescosPorCuadro(23.976, 164.98) == 0 && refrescosPorCuadro(24.1, 165.0) == 0 && refrescosPorCuadro(23.976, 59.94) == 0 && refrescosPorCuadro(25.0, 119.88) == 0,
         "a 165 Hz (6,88), a 59,94 (2,5) y a 25 con 119,88 no hay numero entero");
    dice(refrescosPorCuadro(25.0, 100.0) == 4 && refrescosPorCuadro(23.976, 143.86) == 6 && refrescosPorCuadro(24.0, 48.0) == 2, "25 a 100 Hz, 24 a 144 y a 48: enteros");
    const std::vector<std::pair<int, std::string>> modos = {{18, "3840x2160@60.00"}, {19, "3840x2160@164.98"}, {20, "3840x2160@119.88"}, {21, "3840x2160@59.94"}, {7, "1920x1080@119.88"}};
    double hz = 0;
    dice(paso::modoParaPelicula(modos, "3840x2160@164.98", 23.98, &hz) == 20 && std::fabs(hz - 119.88) < 0.01, "de los modos del Odyssey, para una pelicula sale el de 119,88 Hz a su resolucion");
    dice(paso::modoParaPelicula(modos, "3840x2160@164.98", 25.0) == -1 && paso::modoParaPelicula(modos, "2048x1536@60.00", 24.0) == -1, "para 25 cuadros, o en otra resolucion, ninguno");
  }
  {
    /* anclado: el visor da una vuelta por refresco (119,88 Hz, con +-1 ms de baile) y el video va a 23,976 con su reloj
       50 partes por millon mas rapido; cada cuadro llega hasta 6 ms antes o despues */
    std::mt19937 g(11);
    std::uniform_real_distribution<double> u(-1.0, 1.0);
    const double P = 1.0 / 119.88, fps = 23.976 * 1.00005;
    std::vector<double> lleg;
    for (int k = 0; k / fps < 300.0; k++) lleg.push_back(0.5 + k / fps + 0.006 * u(g));
    for (size_t k = 1; k < lleg.size(); k++) lleg[k] = std::max(lleg[k], lleg[k - 1] + 0.002);
    PasoFijo p;
    p.poner(0.0, 23.98, 119.88);
    std::vector<long> vuelta;
    std::vector<int> cual;
    size_t sig = 0;
    int ultimo = -1;
    for (long v = 0; v * P < 301.0; v++) {
      const double t = v * P + 0.001 * u(g);
      while (sig < lleg.size() && lleg[sig] <= t) p.llegada(t), ultimo = (int)sig, sig++;
      if (p.toca(t) && ultimo >= 0) vuelta.push_back(v), cual.push_back(ultimo);
    }
    int de5 = 0, otros = 0, perdidos = 0;
    for (size_t k = 60; k < vuelta.size(); k++) {
      if (vuelta[k] - vuelta[k - 1] == 5) de5++;
      else otros++;
      perdidos += cual[k] - cual[k - 1] - 1;
    }
    std::printf("     anclado a 119,88 Hz, 5 minutos: %d cuadros de cinco refrescos y %d de otra duracion · %d perdidos · %d resbalones\n", de5, otros, perdidos, p.resbalones);
    dice(p.anclado() && otros <= 6 && perdidos <= 3 && de5 > 7000, "anclado, cada cuadro dura cinco refrescos justos (salvo algun resbalon para seguir al video)");
  }
  std::printf(fallos ? "%d fallos\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
