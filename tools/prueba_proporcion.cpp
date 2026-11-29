/* prueba_proporcion.cpp — (v1.18) el detector del video dividido «completo» (src/proporcion.h) sin visor ni video:
   cuadros de mentira de 518 x 518 (el cuadro entero de una ventana de 16:9 aplastado a cuadrado), cinco por segundo,
   con el reloj a mano. Mira que:
     - un dividido completo (la imagen en la mitad del alto, entre franjas negras) se reconoce a los 3 s y se agranda 2;
     - una pelicula ancha en completo (la imagen en el 37 % del alto) tambien, con el tope de 2;
     - el medio de siempre (la imagen en todo el alto) no se toca, ni el medio de una pelicula con franjas (74 % del alto);
     - un rotulo centrado sobre negro (la entrada de muchos videos) no pasa por franjas, ni una escena oscura por
       arriba y por abajo con el borde irregular, ni unas franjas desiguales;
     - lo que el reproductor pinta en el borde de fuera de las franjas (titulo, mandos) no estorba;
     - puesto el completo, se quita cuando las franjas se llenan de imagen, y no por un rato de mandos del reproductor.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_proporcion.cpp -o /tmp/prueba_proporcion && /tmp/prueba_proporcion
*/
#include "proporcion.h"

#include <cstdio>
#include <random>
#include <vector>

static const int S = 518;
static const float kAspecto = 16.0f / 9.0f;

struct Cuadro {
  std::vector<uint8_t> px = std::vector<uint8_t>((size_t)S * S * 4, 0);
  Cuadro() {
    for (size_t i = 3; i < px.size(); i += 4) px[i] = 255;
  }
  /* imagen (ruido claro) en las filas [y0, y1) y las columnas [x0, x1), en partes de 0 a 1 */
  Cuadro &imagen(float y0, float y1, unsigned semilla, float x0 = 0.0f, float x1 = 1.0f) {
    std::mt19937 g(semilla);
    for (int y = (int)(y0 * S); y < (int)(y1 * S); y++)
      for (int x = (int)(x0 * S); x < (int)(x1 * S); x++) {
        const uint8_t v = (uint8_t)(60 + g() % 160);
        uint8_t *p = &px[((size_t)y * S + x) * 4];
        p[0] = p[1] = p[2] = v;
      }
    return *this;
  }
};

/* `seg` segundos del cuadro que da `hace(k)`; devuelve si cambio alguna vez y deja el ultimo cambio en `cuando` */
template <class F> static bool corre(DetectorProporcion &d, double &t, double seg, F hace, double *cuando = nullptr) {
  bool cambio = false;
  unsigned k = 0;
  for (double fin = t + seg; t < fin; t += 0.2, k++) {
    const Cuadro c = hace(k);
    if (d.analizar(c.px.data(), S, kAspecto, t)) {
      cambio = true;
      if (cuando) *cuando = t;
    }
  }
  return cambio;
}

static int fallos = 0;
static void dice(bool bien, const char *que) {
  std::printf("%s %s\n", bien ? "bien" : "MAL ", que);
  if (!bien) fallos++;
}

int main() {
  {
    DetectorProporcion d;
    double t = 0.0, cuando = -1.0;
    corre(d, t, 10.0, [](unsigned k) { return Cuadro().imagen(0.25f, 0.75f, k); }, &cuando);
    std::printf("     completo de 32:9: a los %.1f s, se agranda %.2f\n", cuando, d.cuanto);
    dice(d.completo && cuando >= 2.6 && cuando <= 3.4 && d.cuanto > 1.95f && d.cuanto <= 2.0f, "un dividido completo se reconoce a los 3 s y se agranda 2");
    /* los mandos del reproductor un rato, en el borde de fuera de las franjas: no se quita */
    const bool c2 = corre(d, t, 8.0, [](unsigned k) { return Cuadro().imagen(0.25f, 0.75f, k).imagen(0.90f, 0.97f, k + 9, 0.02f, 0.98f).imagen(0.02f, 0.06f, k + 5, 0.02f, 0.4f); });
    dice(d.completo && !c2, "los mandos del reproductor en el borde de las franjas no lo quitan");
    /* otro video, que llena el cuadro: se quita */
    cuando = -1.0;
    const double t0 = t;
    corre(d, t, 6.0, [](unsigned k) { return Cuadro().imagen(0.0f, 1.0f, k); }, &cuando);
    std::printf("     las franjas se llenan: se quita a los %.1f s\n", cuando - t0);
    dice(!d.completo && d.cuanto == 0.0f && cuando - t0 > 1.4 && cuando - t0 < 2.2, "cuando las franjas se llenan de imagen, se quita");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    corre(d, t, 10.0, [](unsigned k) { return Cuadro().imagen(0.315f, 0.685f, k); });
    std::printf("     completo de pelicula ancha: se agranda %.2f\n", d.cuanto);
    dice(d.completo && d.cuanto == 2.0f, "una pelicula ancha en completo: tambien, con el tope de 2");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    dice(!corre(d, t, 30.0, [](unsigned k) { return Cuadro().imagen(0.0f, 1.0f, k); }) && !d.completo, "el medio de siempre (imagen en todo el alto): no se toca");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    dice(!corre(d, t, 30.0, [](unsigned k) { return Cuadro().imagen(0.13f, 0.87f, k); }) && !d.completo, "el medio de una pelicula con franjas (74 % del alto): no se toca");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    /* dos rotulos, uno en cada mitad, sobre negro */
    dice(!corre(d, t, 30.0, [](unsigned k) { return Cuadro().imagen(0.32f, 0.68f, k, 0.19f, 0.31f).imagen(0.32f, 0.68f, k, 0.69f, 0.81f); }) && !d.completo,
         "un rotulo centrado sobre negro: no pasa por franjas");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    /* una escena oscura por arriba y por abajo, con el borde irregular (media fila encendida en la zona de paso) */
    dice(!corre(d, t, 30.0, [](unsigned k) { return Cuadro().imagen(0.30f, 0.70f, k).imagen(0.18f, 0.30f, k + 3, 0.0f, 0.3f).imagen(0.70f, 0.82f, k + 4, 0.6f, 1.0f); }) && !d.completo,
         "una escena oscura con el borde irregular: no pasa por franjas");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    dice(!corre(d, t, 30.0, [](unsigned k) { return Cuadro().imagen(0.10f, 0.60f, k); }) && !d.completo, "unas franjas desiguales (la imagen descentrada): no");
  }
  {
    DetectorProporcion d;
    double t = 0.0;
    /* el titulo y los mandos puestos desde el principio, y luego se van */
    corre(d, t, 4.0, [](unsigned k) { return Cuadro().imagen(0.25f, 0.75f, k).imagen(0.90f, 0.97f, k + 9, 0.02f, 0.98f).imagen(0.02f, 0.06f, k + 5, 0.02f, 0.4f); });
    dice(d.completo, "con el titulo y los mandos del reproductor puestos desde el principio: se reconoce igual");
  }
  {
    DetectorProporcion d;
    double t = 0.0, cuando = -1.0;
    /* empieza con un rotulo sobre negro (4 s) y luego llega la imagen entre franjas */
    corre(d, t, 4.0, [](unsigned k) { return Cuadro().imagen(0.40f, 0.60f, k, 0.19f, 0.31f).imagen(0.40f, 0.60f, k, 0.69f, 0.81f); });
    const bool antes = d.completo;
    corre(d, t, 8.0, [](unsigned k) { return Cuadro().imagen(0.25f, 0.75f, k); }, &cuando);
    dice(!antes && d.completo && cuando > 6.5 && cuando < 7.6, "tras un rotulo de entrada, se reconoce a los 3 s de llegar la imagen");
  }
  std::printf(fallos ? "%d fallos\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}
