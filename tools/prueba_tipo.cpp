/* prueba_tipo.cpp — (v1.18) el detector del tipo de video (src/tipovideo.h) sin visor ni video: cuadros de mentira
   (una textura con detalle; el dividido, la misma en las dos mitades con unos puntos de paralaje; el normal, dos
   mitades que no tienen que ver) pasados como los pasaria el visor, seis por segundo, con el reloj a mano. Mira que:
     - un video dividido desde el principio se cambia con la primera ventana (3 s), como siempre;
     - si empieza normal (un anuncio, una entrada en 2D) y luego es dividido, se cambia solo;
     - una ventana dudosa suelta no cambia nada, y dos seguidas si;
     - un video normal de una hora no se cambia nunca, ni uno en negro;
     - arriba y abajo se distingue de lado a lado;
     - las bandas negras no engañan: un video normal en 4:3 (franjas a los lados) no sale «arriba y abajo», ni una
       pelicula con franjas arriba y abajo sale «lado a lado»; y un dividido con franjas sigue saliendo dividido;
     - despues de parar() (el usuario cambio el modo) no se mira mas.
   Y cuanto cuesta una muestra.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_tipo.cpp -o /tmp/prueba_tipo && /tmp/prueba_tipo
*/
#include "tipovideo.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

static const int S = 518;

/* una textura de ancho x alto con manchas grandes y detalle fino, de una semilla */
static std::vector<float> textura(int ancho, int alto, unsigned semilla) {
  std::mt19937 g(semilla);
  std::uniform_real_distribution<float> u(0.0f, 1.0f);
  std::vector<float> t((size_t)ancho * alto, 0.0f);
  for (int oct = 0; oct < 4; oct++) {
    const int paso = 64 >> (oct * 2 > 5 ? 5 : oct * 2);   /* 64, 16, 4, 2 */
    const int cw = ancho / paso + 2, ch = alto / paso + 2;
    std::vector<float> c((size_t)cw * ch);
    for (float &v : c) v = u(g);
    const float peso = oct == 0 ? 0.45f : oct == 1 ? 0.25f : oct == 2 ? 0.20f : 0.10f;
    for (int y = 0; y < alto; y++)
      for (int x = 0; x < ancho; x++) {
        const float fx = (float)x / paso, fy = (float)y / paso;
        const int x0 = (int)fx, y0 = (int)fy;
        const float ax = fx - x0, ay = fy - y0;
        const float v = c[(size_t)y0 * cw + x0] * (1 - ax) * (1 - ay) + c[(size_t)y0 * cw + x0 + 1] * ax * (1 - ay) +
                        c[(size_t)(y0 + 1) * cw + x0] * (1 - ax) * ay + c[(size_t)(y0 + 1) * cw + x0 + 1] * ax * ay;
        t[(size_t)y * ancho + x] += peso * v;
      }
  }
  return t;
}
static void pon(std::vector<uint8_t> &rgba, int x, int y, float v) {
  const uint8_t b = (uint8_t)std::max(0.0f, std::min(255.0f, v * 255.0f));
  uint8_t *p = &rgba[((size_t)y * S + x) * 4];
  p[0] = p[1] = p[2] = b, p[3] = 255;
}
/* tipo: 0 normal (dos mitades distintas) · 2 lado a lado · 4 arriba y abajo · -1 negro. `ruido`: cuanto de otra
   textura se mezcla en la segunda mitad (0 = la misma imagen corrida; con mas, una escena cada vez mas dificil) */
/* las franjas negras de un cuadro: `lados` puntos a cada lado y `arribaAbajo` arriba y abajo */
static std::vector<uint8_t> conFranjas(std::vector<uint8_t> rgba, int lados, int arribaAbajo) {
  for (int y = 0; y < S; y++)
    for (int x = 0; x < S; x++)
      if (x < lados || x >= S - lados || y < arribaAbajo || y >= S - arribaAbajo) {
        uint8_t *p = &rgba[((size_t)y * S + x) * 4];
        p[0] = p[1] = p[2] = 0;
      }
  return rgba;
}
static std::vector<uint8_t> cuadro(int tipo, unsigned semilla, float ruido = 0.0f) {
  std::vector<uint8_t> rgba((size_t)S * S * 4, 0);
  for (size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;
  if (tipo < 0) return rgba;
  const int m = S / 2;
  if (tipo == 4) {
    const std::vector<float> a = textura(S + 16, m, semilla), b = textura(S + 16, m, semilla + 7919);
    for (int y = 0; y < m; y++)
      for (int x = 0; x < S; x++) {
        pon(rgba, x, y, a[(size_t)y * (S + 16) + x + 8]);
        pon(rgba, x, y + m, (1 - ruido) * a[(size_t)y * (S + 16) + x + 12] + ruido * b[(size_t)y * (S + 16) + x]);
      }
    return rgba;
  }
  const std::vector<float> a = textura(m + 16, S, semilla), b = textura(m + 16, S, semilla + 7919);
  for (int y = 0; y < S; y++)
    for (int x = 0; x < m; x++) {
      pon(rgba, x, y, a[(size_t)y * (m + 16) + x + 8]);
      pon(rgba, x + m, y, tipo == 2 ? (1 - ruido) * a[(size_t)y * (m + 16) + x + 12] + ruido * b[(size_t)y * (m + 16) + x]
                                     : b[(size_t)y * (m + 16) + x]);
    }
  return rgba;
}

/* pasa `tramos` (tipo, segundos, ruido) a seis cuadros por segundo; devuelve el tipo al que se cambio (0 = a ninguno) y
   en `cuando` el segundo */
struct Tramo { int tipo; double seg; float ruido; };
static int corre(DetectorTipo &d, const std::vector<Tramo> &tramos, double &cuando, double t0 = 0.0) {
  double t = t0;
  unsigned k = 1;
  d.activo = true;
  for (const Tramo &tr : tramos) {
    /* tres cuadros distintos por tramo, por turnos: basta para que la ventana no sea un solo cuadro */
    std::vector<std::vector<uint8_t>> cs;
    for (int j = 0; j < 3; j++) cs.push_back(cuadro(tr.tipo, 1000 * (unsigned)(&tr - &tramos[0]) + 17 * (unsigned)j + 3, tr.ruido));
    for (double fin = t + tr.seg; t < fin; t += 1.0 / 6.0, k++) {
      int tipo = 0;
      if (d.muestra(cs[k % 3].data(), S, t, tipo)) {
        cuando = t;
        return tipo;
      }
    }
  }
  cuando = t;
  return 0;
}

static int fallos = 0;
static void mira(bool bien, const char *que) {
  std::printf("%s %s\n", bien ? "bien" : "MAL ", que);
  if (!bien) fallos++;
}

int main() {
  std::freopen("/dev/null", "w", stdout);   /* lo que dice el detector no hace falta aqui */
  FILE *sal = stderr;
  auto dice = [&](bool bien, const char *que) {
    std::fprintf(sal, "%s %s\n", bien ? "bien" : "MAL ", que);
    if (!bien) fallos++;
  };
  (void)mira;
  /* lo que miden los cuadros de mentira */
  {
    float a, b, c, e;
    const std::vector<uint8_t> s = cuadro(2, 5), n = cuadro(0, 5), tb = cuadro(4, 5), du = cuadro(2, 5, 0.45f);
    DetectorTipo::medir(s.data(), S, a, b, c, e);
    std::fprintf(sal, "     dividido: imagen %.2f detalle %.2f\n", a, b);
    dice(DetectorTipo::regla(a, b, c, e) == 2 && DetectorTipo::clara(2, a, b, c, e), "un cuadro dividido pasa la regla, y claro");
    DetectorTipo::medir(n.data(), S, a, b, c, e);
    std::fprintf(sal, "     normal:   imagen %.2f detalle %.2f\n", a, b);
    dice(DetectorTipo::regla(a, b, c, e) == 0, "un cuadro normal no la pasa");
    DetectorTipo::medir(tb.data(), S, a, b, c, e);
    dice(DetectorTipo::regla(a, b, c, e) == 4, "arriba y abajo se distingue de lado a lado");
    DetectorTipo::medir(du.data(), S, a, b, c, e);
    std::fprintf(sal, "     dudoso:   imagen %.2f detalle %.2f\n", a, b);
    dice(DetectorTipo::regla(a, b, c, e) == 2 && !DetectorTipo::clara(2, a, b, c, e), "el cuadro dudoso pasa la regla sin ser claro");
    float z;
    dice(!DetectorTipo::medir(cuadro(-1, 0).data(), S, z, z, z, z), "un cuadro negro no cuenta");
    DetectorTipo::medir(conFranjas(n, 66, 0).data(), S, a, b, c, e);
    std::fprintf(sal, "     normal en 4:3: arriba y abajo imagen %.2f detalle %.2f\n", c, e);
    dice(DetectorTipo::regla(a, b, c, e) == 0, "un video normal en 4:3 (franjas a los lados) no sale arriba y abajo");
    DetectorTipo::medir(conFranjas(n, 0, 66).data(), S, a, b, c, e);
    std::fprintf(sal, "     normal con franjas arriba y abajo: lado a lado imagen %.2f detalle %.2f\n", a, b);
    dice(DetectorTipo::regla(a, b, c, e) == 0, "una pelicula con franjas arriba y abajo no sale lado a lado");
    DetectorTipo::medir(conFranjas(s, 0, 66).data(), S, a, b, c, e);
    dice(DetectorTipo::regla(a, b, c, e) == 2, "un dividido con franjas arriba y abajo sigue saliendo dividido");
  }
  double cuando = 0.0;
  {
    DetectorTipo d;
    const int t = corre(d, {{2, 20.0, 0.0f}}, cuando);
    dice(t == 2 && cuando < 3.6, "dividido desde el principio: se cambia con la primera ventana");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{0, 12.0, 0.0f}, {2, 20.0, 0.0f}}, cuando);
    std::fprintf(sal, "     normal 12 s y luego dividido: cambia a los %.1f s\n", cuando);
    dice(t == 2 && cuando > 12.0 && cuando < 12.0 + 7.5, "empieza normal y luego es dividido: se cambia solo");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{-1, 5.0, 0.0f}, {0, 6.0, 0.0f}, {4, 20.0, 0.0f}}, cuando);
    dice(t == 4, "negro, normal y luego arriba y abajo: se cambia a arriba y abajo");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{0, 9.0, 0.0f}, {2, 3.0, 0.45f}, {0, 30.0, 0.0f}}, cuando);
    dice(t == 0, "una ventana dudosa suelta entre lo normal: no se cambia");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{0, 9.0, 0.0f}, {2, 14.0, 0.45f}}, cuando);
    std::fprintf(sal, "     normal 9 s y luego dudoso: cambia a los %.1f s\n", cuando);
    dice(t == 2 && cuando > 9.0 + 5.0, "dos ventanas dudosas seguidas: se cambia, y no con la primera");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{0, 3600.0, 0.0f}}, cuando);
    std::fprintf(sal, "     una hora de normal: %d ventanas\n", d.ventanas);
    dice(t == 0 && d.vigilando && d.ventanas > 900, "una hora de video normal: no se cambia y se sigue mirando");
  }
  {
    DetectorTipo d;
    const int t = corre(d, {{-1, 120.0, 0.0f}}, cuando);
    dice(t == 0, "dos minutos en negro: no se cambia");
  }
  {
    DetectorTipo d;
    double c2 = 0.0;
    corre(d, {{0, 6.0, 0.0f}}, c2);
    d.parar();
    const int t = corre(d, {{2, 30.0, 0.0f}}, cuando, 6.0);
    dice(t == 0, "tras parar() (el modo lo cambio el usuario) no se mira mas");
  }
  /* lo que cuesta una muestra */
  {
    const std::vector<uint8_t> s = cuadro(2, 9);
    float a, b, c, e;
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < 40; k++) DetectorTipo::medir(s.data(), S, a, b, c, e);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 40.0;
    std::fprintf(sal, "     una muestra: %.2f ms\n", ms);
  }
  std::fprintf(sal, fallos ? "%d fallos\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
