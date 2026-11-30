/* prueba_recuadro.cpp — (v1.18) el detector del recuadro del reproductor (src/recuadro.h) sin visor ni video: cuadros
   de mentira de 518 x 518 (un video dividido con paralaje, la barra del reproductor abajo de lado a lado, y una
   miniatura encima de ella). Mira que la miniatura se encuentra en la mitad izquierda, en la derecha y a caballo del
   centro; que sin miniatura no se encuentra nada (ni con la barra puesta, ni con un objeto de mucho paralaje); que
   tras limpiar() las dos mitades vuelven a casar ahi; y cuanto cuesta. Con cuadros crudos (RGBA de 518 x 518, la copia
   chica de una captura de verdad) como argumentos, dice que encuentra en cada uno.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_recuadro.cpp -o /tmp/prueba_recuadro && /tmp/prueba_recuadro
*/
#include "recuadro.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

static const int S = 518, M = S / 2;

static std::vector<float> textura(int ancho, int alto, unsigned semilla, int paso) {
  std::mt19937 g(semilla);
  std::uniform_real_distribution<float> u(40.0f, 220.0f);
  const int cw = ancho / paso + 2, ch = alto / paso + 2;
  std::vector<float> c((size_t)cw * ch), t((size_t)ancho * alto);
  for (float &v : c) v = u(g);
  for (int y = 0; y < alto; y++)
    for (int x = 0; x < ancho; x++) {
      const float fx = (float)x / paso, fy = (float)y / paso;
      const int x0 = (int)fx, y0 = (int)fy;
      const float ax = fx - x0, ay = fy - y0;
      t[(size_t)y * ancho + x] = c[(size_t)y0 * cw + x0] * (1 - ax) * (1 - ay) + c[(size_t)y0 * cw + x0 + 1] * ax * (1 - ay) +
                                 c[(size_t)(y0 + 1) * cw + x0] * (1 - ax) * ay + c[(size_t)(y0 + 1) * cw + x0 + 1] * ax * ay;
    }
  return t;
}
struct Cuadro {
  std::vector<uint8_t> px = std::vector<uint8_t>((size_t)S * S * 4, 255);
  void pon(int x, int y, float v) {
    if (x < 0 || y < 0 || x >= S || y >= S) return;
    const uint8_t b = (uint8_t)std::max(0.0f, std::min(255.0f, v));
    uint8_t *p = &px[((size_t)y * S + x) * 4];
    p[0] = p[1] = p[2] = b;
  }
  /* el video dividido: la misma textura en las dos mitades, la derecha corrida `paralaje` puntos */
  Cuadro(unsigned semilla, int paralaje = 3) {
    const std::vector<float> t = textura(M + 64, S, semilla, 14);
    for (int y = 0; y < S; y++)
      for (int x = 0; x < M; x++) pon(x, y, t[(size_t)y * (M + 64) + x + 32]), pon(x + M, y, t[(size_t)y * (M + 64) + x + 32 + paralaje]);
  }
  /* la barra del reproductor: de lado a lado de la ventana, distinta en cada mitad */
  Cuadro &barra(float desde) {
    const std::vector<float> t = textura(S, S, 777, 5);
    for (int y = (int)(desde * S); y < S; y++)
      for (int x = 0; x < S; x++) pon(x, y, (x * 7 + y * 3) % 23 < 4 ? 250.0f : 0.25f * t[(size_t)y * S + x]);
    return *this;
  }
  /* una miniatura (otra imagen) en la ventana, de x0 a x1 y de y0 a y1 (de 0 a 1) */
  Cuadro &miniatura(float x0, float y0, float x1, float y1, unsigned semilla = 99) {
    const std::vector<float> t = textura(S, S, semilla, 7);
    const int xa = (int)(x0 * S), xb = (int)(x1 * S), ya = (int)(y0 * S), yb = (int)(y1 * S);
    for (int y = ya; y < yb; y++)
      for (int x = xa; x < xb; x++) {
        const bool borde = x == xa || x == xb - 1 || y == ya || y == yb - 1;   /* el reborde claro de la miniatura */
        /* (segunda vuelta) la miniatura de un video dividido es ella misma un dividido: sus dos mitades, iguales */
        const int medio = (xb - xa) / 2, xt = xa + (x - xa) % std::max(1, medio);
        pon(x, y, borde ? 250.0f : 0.6f * t[(size_t)y * S + xt]);
      }
    return *this;
  }
};

static int fallos = 0;
static void dice(bool bien, const char *que) {
  std::printf("%s %s\n", bien ? "bien" : "MAL ", que);
  if (!bien) fallos++;
}
static bool cerca(const Recuadro &r, float x0, float y0, float x1, float y1, float tol = 0.02f) {
  return r.hay && std::fabs(r.x0 - x0) < tol && std::fabs(r.x1 - x1) < tol && std::fabs(r.y0 - y0) < tol && std::fabs(r.y1 - y1) < tol;
}

int main(int argc, char **argv) {
  if (argc > 1) {   /* cuadros crudos de capturas de verdad */
    for (int k = 1; k < argc; k++) {
      FILE *f = std::fopen(argv[k], "rb");
      if (!f) continue;
      std::vector<uint8_t> px((size_t)S * S * 4);
      const size_t n = std::fread(px.data(), 1, px.size(), f);
      std::fclose(f);
      if (n != px.size()) continue;
      const Recuadro r = DetectorRecuadro::buscar(px.data(), S);
      std::printf("%s: %s %.3f..%.3f x %.3f..%.3f\n", argv[k], r.hay ? "hay" : "no hay", r.x0, r.x1, r.y0, r.y1);
    }
    return 0;
  }
  {
    Cuadro c(1);
    c.barra(0.90f).miniatura(0.24f, 0.75f, 0.365f, 0.875f);
    const Recuadro r = DetectorRecuadro::buscar(c.px.data(), S);
    std::printf("     en la izquierda: %s %.3f..%.3f x %.3f..%.3f\n", r.hay ? "hay" : "no hay", r.x0, r.x1, r.y0, r.y1);
    dice(cerca(r, 0.24f, 0.75f, 0.365f, 0.875f), "la miniatura en la mitad izquierda: se encuentra, en su sitio");
    /* tras limpiar, las dos mitades casan ahi: no se vuelve a encontrar */
    std::vector<uint8_t> limpio = c.px;
    DetectorRecuadro::limpiar(limpio, S, r);
    dice(!DetectorRecuadro::buscar(limpio.data(), S).hay, "tras limpiar(), ahi las dos mitades vuelven a casar");
  }
  {
    Cuadro c(2);
    c.barra(0.90f).miniatura(0.71f, 0.75f, 0.835f, 0.875f);
    const Recuadro r = DetectorRecuadro::buscar(c.px.data(), S);
    std::printf("     en la derecha:   %s %.3f..%.3f x %.3f..%.3f\n", r.hay ? "hay" : "no hay", r.x0, r.x1, r.y0, r.y1);
    dice(cerca(r, 0.71f, 0.75f, 0.835f, 0.875f), "la miniatura en la mitad derecha: se encuentra, en su sitio");
  }
  {
    Cuadro c(3);
    c.barra(0.90f).miniatura(0.44f, 0.75f, 0.565f, 0.875f);
    const Recuadro r = DetectorRecuadro::buscar(c.px.data(), S);
    std::printf("     a caballo:       %s %.3f..%.3f x %.3f..%.3f\n", r.hay ? "hay" : "no hay", r.x0, r.x1, r.y0, r.y1);
    dice(cerca(r, 0.44f, 0.75f, 0.565f, 0.875f, 0.025f), "la miniatura a caballo del centro: sus dos trozos, juntos");
  }
  {
    Cuadro c(4);
    c.barra(0.90f);
    dice(!DetectorRecuadro::buscar(c.px.data(), S).hay, "con la barra sola no hay recuadro");
  }
  {
    Cuadro c(5);
    dice(!DetectorRecuadro::buscar(c.px.data(), S).hay, "con el video solo no hay recuadro");
  }
  {
    /* un objeto con mucho paralaje (25 puntos de 259: un 10 % de la mitad) delante del fondo: esta en las DOS mitades */
    Cuadro c(6);
    const std::vector<float> t = textura(S, S, 55, 6);
    for (int y = (int)(0.60f * S); y < (int)(0.80f * S); y++)
      for (int x = 60; x < 110; x++) c.pon(x, y, t[(size_t)y * S + x]), c.pon(x + M + 25, y, t[(size_t)y * S + x]);
    dice(!DetectorRecuadro::buscar(c.px.data(), S).hay, "un objeto con mucho paralaje no pasa por recuadro");
  }
  {
    /* con memoria: aparece a la primera y aguanta tres faltas (se mueve con el raton y alguna se escapa); a la cuarta, fuera */
    DetectorRecuadro d;
    Cuadro con(7), sin(7);
    con.barra(0.90f).miniatura(0.24f, 0.75f, 0.365f, 0.875f), sin.barra(0.90f);
    const bool a = d.analizar(con.px.data(), S).hay;
    bool b = true;
    for (int k = 0; k < 3; k++) b = b && d.analizar(sin.px.data(), S).hay;
    const bool c2 = d.analizar(sin.px.data(), S).hay;
    dice(a && b && !c2, "aparece a la primera, aguanta tres faltas y se quita a la cuarta");
  }
  {
    Cuadro c(8);
    c.barra(0.90f).miniatura(0.24f, 0.75f, 0.365f, 0.875f);
    const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < 30; k++) DetectorRecuadro::buscar(c.px.data(), S);
    std::printf("     una busqueda: %.2f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 30.0);
  }
  std::printf(fallos ? "%d fallos\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
