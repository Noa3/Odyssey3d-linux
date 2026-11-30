#pragma once
/* reescala.h — (v1.18) el reescalado de los videos.
   Rodolfo: «en videos se puede mostrar una seccion de upscaling en lugar de integraciones?», «recordar la resolucion final
   de preferencia y ajustar cualquier video a ella», «the user might actually want to render the video on a larger one, as
   if it was a game», «or might not want the function at all turned on».

   Un video no se dibuja a la resolucion que uno quiera, como un juego: el reproductor ya lo estiro hasta llenar la
   ventana, y lo que el visor captura mide lo que la pantalla (un 1080p en el monitor 4K llega de 3840x2160, con cada
   texel del video hecho 2x2 pixeles por el filtro bilineal del navegador). Reescalarlo aqui es deshacer ese estirado y
   rehacerlo mejor: se recuperan los texeles del video (se puede, y exacto: lo que pinto el navegador es una funcion
   bilineal entre los centros de sus texeles), se suben a la pantalla con el EASU de FidelityFX FSR 1 (AMD, MIT), que
   sigue los cantos, y se enfoca con su RCAS. Va en la cadena de efectos, el primero (efectos::kReescalado), asi que vale
   en 3D y en ShaderHub, con los cuadros generados y con la vista previa de Efectos (a un lado de la raya sin el).

   Lo que hace falta saber es a cuantos pixeles sale cada texel del video (el paso `s`): 2 con un 1080p en 4K, 3 con un
   720p. No lo dice nadie (ni la captura ni MPRIS), asi que se mide en la imagen: de vez en cuando el visor trae unos
   recortes de la fuente pixel a pixel y aqui, para cada paso posible (los de los anchos y altos corrientes de video),
   se mira si el recorte CABE en «una imagen estirada en bilineal desde una rejilla de ese paso»: se ajusta por minimos
   cuadrados la rejilla al recorte y se mide lo que sobra. MEDIDO el 29-nov con un cuadro de juego de 3840x2160 reducido
   y vuelto a estirar: con la rejilla de verdad sobran 0,16 a 0,21 niveles de 255 (el redondeo a 8 bits); con la
   siguiente mas gruesa, de 0,8 a 0,9; y sin estirar (4K de verdad), 0,7 con la mas fina y 2,8 con la mas gruesa.
   Se queda el paso mas grueso que cabe. La rejilla va centrada en la pantalla, que es donde la deja un reproductor que
   centra un video de medidas pares.

   Solo se reescala con un paso de 2 o mas: ahi la recuperacion es exacta (cada celda entre cuatro centros de texel
   tiene dentro al menos 2x2 pixeles) y la mejora se ve. Con menos (un 1440p en 4K, un 720p en el monitor de 2048), o
   si no cabe ninguna rejilla (el video ya va a la resolucion de la pantalla, o el reproductor no estira en bilineal),
   se deja como llega, sin pasar por nada (ni la cadena de efectos se monta). Aqui, lo que no toca la tarjeta, para probarlo solo: tools/prueba_reescala.cpp */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace reescala {

/* ---- los ajustes (serve.conf): reescalado = si|no (sin la clave, si) · reescalado_final = pantalla|1080|1440|2160 ·
   reescalado_origen = auto|360|480|720|1080 · reescalado_nitidez = 0..1 ---- */
struct Ajustes {
  /* de fabrica, encendido (Rodolfo: «el por defecto, que los videos se reescalen automaticamente a la resolucion del
     monitor, con upscaler encendido, que haya boton de apagado pero que no sea por defecto asi»): solo `reescalado = no`
     lo apaga. Por eso lo que no se reescala se deja TAL CUAL, sin enfocar: sin tocar nada, nada cambia */
  bool puesto = true;
  int final = 0;            /* la resolucion a la que se lleva cualquier video (su alto); 0 = la de la pantalla */
  int origen = 0;           /* el alto del video; 0 = se mide solo */
  float nitidez = 0.5f;
  bool operator==(const Ajustes &o) const { return puesto == o.puesto && final == o.final && origen == o.origen && nitidez == o.nitidez; }
};
inline Ajustes deServeConf(const std::map<std::string, std::string> &sc) {
  Ajustes a;
  auto de = [&](const char *k) {
    const auto it = sc.find(k);
    return it == sc.end() ? std::string() : it->second;
  };
  a.puesto = de("reescalado") != "no";
  const std::string f = de("reescalado_final"), o = de("reescalado_origen"), n = de("reescalado_nitidez");
  const int fv = std::atoi(f.c_str()), ov = std::atoi(o.c_str());
  a.final = (fv == 1080 || fv == 1440 || fv == 2160) ? fv : 0;
  a.origen = (ov == 360 || ov == 480 || ov == 720 || ov == 1080) ? ov : 0;
  if (!n.empty()) a.nitidez = (float)std::max(0.0, std::min(1.0, std::atof(n.c_str())));
  return a;
}

/* el paso minimo con el que se reescala (ver arriba) */
constexpr double kPasoMinimo = 1.99;

/* las medidas corrientes de un video: las de 16:9 y las de 4:3 */
struct Medidas {
  int w, h;
};
inline const std::vector<Medidas> &medidasCorrientes() {
  static const std::vector<Medidas> v = {{426, 240},  {640, 360},  {854, 480},  {960, 540},   {1024, 576}, {1280, 720}, {1920, 1080}, {2560, 1440},
                                         {320, 240},  {480, 360},  {640, 480},  {768, 576},   {960, 720},  {1024, 768}, {1440, 1080}};
  return v;
}
/* el paso con que un reproductor ensena un video de esas medidas en una pantalla de w x h: lo ajusta entero, sin
   deformarlo (el mismo paso a lo ancho y a lo alto: un 854x480 en 3840x2160 va a 4,4965 y no a 4,5) */
inline double pasoDe(int w, int h, const Medidas &m) { return std::min((double)w / m.w, (double)h / m.h); }
/* los pasos posibles en una pantalla de `w` x `h`: los de las medidas corrientes, de 2 a 12 pixeles por texel, del mas
   grueso al mas fino y sin repetir */
inline std::vector<double> pasosPosibles(int w, int h) {
  std::vector<double> v;
  for (const Medidas &m : medidasCorrientes()) v.push_back(pasoDe(w, h, m));
  std::sort(v.begin(), v.end(), [](double a, double b) { return a > b; });
  std::vector<double> r;
  for (double s : v)
    if (s >= kPasoMinimo && s <= 12.0 && (r.empty() || r.back() / s > 1.0004)) r.push_back(s);
  return r;
}
/* el paso de un video de alto `alto` (elegido a mano): el de 16:9 de ese alto */
inline double pasoDeAlto(int w, int h, int alto) {
  for (const Medidas &m : medidasCorrientes())
    if (m.h == alto) return pasoDe(w, h, m);   /* los de 16:9 van primero */
  return 0.0;
}

/* ---- la medida ---- */
constexpr int kLado = 64;        /* cada recorte, de lado x lado pixeles de la fuente, sin escalar */
constexpr int kRecortes = 12;

/* un eje del operador bilineal: el pixel i (su centro en x0 + i + 0,5) sale de los texeles idx[i] e idx[i]+1 de una
   rejilla de paso `s` con un borde de texel en `c`; y su ajuste por minimos cuadrados (las ecuaciones normales son
   tridiagonales: se dejan factorizadas) */
struct Eje {
  int n = 0, m = 0;
  std::vector<int> idx;
  std::vector<float> f;
  std::vector<double> d, e, cp;   /* la diagonal, la de al lado, y lo de Thomas */
};
inline Eje eje(int x0, int n, double c, double s) {
  Eje a;
  a.n = n;
  a.idx.resize((size_t)n), a.f.resize((size_t)n);
  int kmin = 1 << 30, kmax = -(1 << 30);
  std::vector<int> k((size_t)n);
  for (int i = 0; i < n; i++) {
    const double u = (x0 + i + 0.5 - c) / s - 0.5;
    k[(size_t)i] = (int)std::floor(u);
    a.f[(size_t)i] = (float)(u - std::floor(u));
    kmin = std::min(kmin, k[(size_t)i]), kmax = std::max(kmax, k[(size_t)i]);
  }
  a.m = kmax + 2 - kmin;
  a.d.assign((size_t)a.m, 1e-6), a.e.assign((size_t)a.m, 0.0), a.cp.assign((size_t)a.m, 0.0);
  for (int i = 0; i < n; i++) {
    const int j = a.idx[(size_t)i] = k[(size_t)i] - kmin;
    const double w1 = a.f[(size_t)i], w0 = 1.0 - w1;
    a.d[(size_t)j] += w0 * w0, a.d[(size_t)j + 1] += w1 * w1, a.e[(size_t)j] += w0 * w1;
  }
  /* Thomas: la diagonal modificada en d, y cp = e / d' */
  for (int j = 0; j < a.m; j++) {
    if (j > 0) a.d[(size_t)j] -= a.e[(size_t)j - 1] * a.cp[(size_t)j - 1];
    a.cp[(size_t)j] = j + 1 < a.m ? a.e[(size_t)j] / a.d[(size_t)j] : 0.0;
  }
  return a;
}
/* t (m) = el ajuste de p (n, con salto `paso` entre uno y otro) */
inline void ajustar(const Eje &a, const double *p, int paso, double *t) {
  for (int j = 0; j < a.m; j++) t[j] = 0.0;
  for (int i = 0; i < a.n; i++) {
    const int j = a.idx[(size_t)i];
    const double v = p[(size_t)i * (size_t)paso], w1 = a.f[(size_t)i];
    t[j] += (1.0 - w1) * v, t[j + 1] += w1 * v;
  }
  for (int j = 0; j < a.m; j++) {
    if (j > 0) t[j] -= a.e[(size_t)j - 1] * t[j - 1];
    t[j] /= a.d[(size_t)j];
  }
  for (int j = a.m - 2; j >= 0; j--) t[j] -= a.cp[(size_t)j] * t[j + 1];
}

/* lo que le sobra a un recorte (gris de 0 a 255, lado x lado, su esquina en x0, y0) al ajustarle una rejilla de paso `s`
   centrada en cx, cy: la media de |recorte - lo que da la rejilla|, en niveles */
inline double sobra(const float *gris, int lado, int x0, int y0, double cx, double cy, double s) {
  const Eje ax = eje(x0, lado, cx, s), ay = eje(y0, lado, cy, s);
  const size_t n = (size_t)lado;
  std::vector<double> fila(n), u(n * (size_t)ax.m), col(n), t((size_t)ay.m * (size_t)ax.m), tj((size_t)ay.m);
  for (size_t r = 0; r < n; r++) {
    for (size_t i = 0; i < n; i++) fila[i] = gris[r * n + i];
    ajustar(ax, fila.data(), 1, &u[r * (size_t)ax.m]);
  }
  for (int j = 0; j < ax.m; j++) {
    for (size_t r = 0; r < n; r++) col[r] = u[r * (size_t)ax.m + (size_t)j];
    ajustar(ay, col.data(), 1, tj.data());
    for (int l = 0; l < ay.m; l++) t[(size_t)l * (size_t)ax.m + (size_t)j] = tj[(size_t)l];
  }
  double suma = 0.0;
  for (size_t r = 0; r < n; r++) {
    const int l = ay.idx[r];
    const double wy = ay.f[r];
    for (size_t i = 0; i < n; i++) {
      const int j = ax.idx[i];
      const double wx = ax.f[i];
      const double *a = &t[(size_t)l * (size_t)ax.m + (size_t)j], *b = a + ax.m;
      const double v = (a[0] * (1.0 - wx) + a[1] * wx) * (1.0 - wy) + (b[0] * (1.0 - wx) + b[1] * wx) * wy;
      suma += std::fabs(gris[r * n + i] - v);
    }
  }
  return suma / (double)(n * n);
}

/* el detalle de un recorte: lo que se aparta cada pixel, de media, del gris medio del recorte. Uno liso cabe en cualquier
   rejilla y no dice nada. (Primero se midio de un pixel al de al lado, y un video muy estirado, que de pixel a pixel
   cambia poco, se quedaba sin recortes: MEDIDO con un 360p y un 480p en 4K, 2 de 12) */
inline double detalle(const float *gris, int lado) {
  const size_t n = (size_t)lado * (size_t)lado;
  double m = 0.0, s = 0.0;
  for (size_t i = 0; i < n; i++) m += gris[i];
  m /= (double)n;
  for (size_t i = 0; i < n; i++) s += std::fabs(gris[i] - m);
  return s / (double)n;
}

constexpr double kCabe = 0.34;        /* lo que puede sobrar para decir que el recorte cabe en la rejilla (el redondeo da 0,2) */
constexpr double kDetalleMinimo = 4.0;
constexpr int kRecortesMinimos = 4;   /* con menos recortes con detalle no se dice nada */
constexpr double kMayoria = 0.6;         /* (unas letras o la interfaz del reproductor encima de algun recorte no lo cambian) */

/* donde van los recortes en una fuente de w x h: repartidos por el centro (lejos de las orillas: la barra del
   reproductor, los subtitulos y las franjas negras). `vuelta` los corre un poco de una medida a otra */
inline void sitios(int w, int h, int vuelta, int *x0, int *y0) {
  static const double fx[4] = {0.22, 0.41, 0.59, 0.78}, fy[3] = {0.30, 0.48, 0.66};
  const int dx = ((vuelta * 37) % 97) - 48, dy = ((vuelta * 53) % 61) - 30;
  for (int k = 0; k < kRecortes; k++) {
    const int x = (int)(w * fx[k % 4]) - kLado / 2 + dx, y = (int)(h * fy[k / 4]) - kLado / 2 + dy;
    x0[k] = std::max(0, std::min(w - kLado, x)), y0[k] = std::max(0, std::min(h - kLado, y));
  }
}

/* una medida: de los recortes (RGBA8, uno tras otro, kLado x kLado cada uno) de una fuente de w x h, el paso mas grueso
   en cuya rejilla caben los mas de ellos. 0 = ninguno (el video ya va a la resolucion de la pantalla, o no lo estiro un
   filtro bilineal); -1 = no se puede decir (poco detalle). En *dicho, por paso, cuantos caben */
inline double medir(const uint8_t *rgba, const int *x0, const int *y0, int w, int h, std::string *dicho = nullptr) {
  const std::vector<double> pasos = pasosPosibles(w, h);
  const size_t px = (size_t)kLado * kLado;
  std::vector<float> g(px);
  std::vector<int> caben(pasos.size(), 0);
  int conDetalle = 0;
  for (int k = 0; k < kRecortes; k++) {
    const uint8_t *p = rgba + (size_t)k * px * 4;
    /* la luma de BT.709, la de los videos de 720p para arriba: con la matriz del video, el gris es su plano de luma y
       el de color (a media resolucion) no cuenta */
    for (size_t i = 0; i < px; i++) g[i] = 0.2126f * p[i * 4] + 0.7152f * p[i * 4 + 1] + 0.0722f * p[i * 4 + 2];
    if (detalle(g.data(), kLado) < kDetalleMinimo) continue;
    conDetalle++;
    for (size_t c = 0; c < pasos.size(); c++)
      if (sobra(g.data(), kLado, x0[k], y0[k], w * 0.5, h * 0.5, pasos[c]) <= kCabe) caben[c]++;
  }
  if (dicho) {
    char t[64];
    std::snprintf(t, sizeof t, "%d recortes con detalle ·", conDetalle);
    *dicho = t;
    for (size_t c = 0; c < pasos.size(); c++) std::snprintf(t, sizeof t, " %.2f:%d", pasos[c], caben[c]), *dicho += t;
  }
  if (conDetalle < kRecortesMinimos) return -1.0;
  for (size_t c = 0; c < pasos.size(); c++)
    if (caben[c] >= (int)std::ceil(kMayoria * conDetalle)) return pasos[c];
  return 0.0;
}

/* de medida en medida: el paso que vale es el que mas veces salio en las ultimas (con empate, el mas fino); las que no
   dicen nada no cuentan. Mientras no hay ninguna, -1.
   Y si el video cambia de resolucion a medias (Rodolfo: «que detecte cambios de resolucion automaticamente tambien»: el
   reproductor baja o sube la calidad solo, o se pasa a otro video): con tres medidas seguidas iguales entre si y
   distintas de lo que valia, vale lo nuevo desde ya y lo de antes se olvida. `estable()` dice si la ultima coincide con
   lo que vale: mientras no, el visor mide cada segundo */
struct Historia {
  std::vector<double> ultimas;
  void nueva() { ultimas.clear(); }
  void apunta(double paso) {
    if (paso < 0.0) return;
    ultimas.push_back(paso);
    if (ultimas.size() > 9) ultimas.erase(ultimas.begin());
    const size_t n = ultimas.size();
    if (n > 3 && igual(ultimas[n - 1], ultimas[n - 2]) && igual(ultimas[n - 2], ultimas[n - 3]) && !igual(ultimas[n - 4], ultimas[n - 1]))
      ultimas.erase(ultimas.begin(), ultimas.end() - 3);
  }
  static bool igual(double a, double b) { return std::fabs(a - b) < 1e-6; }
  bool estable() const { return ultimas.size() >= 5 && igual(ultimas.back(), paso()); }
  double paso() const {
    if (ultimas.empty()) return -1.0;
    double mejor = -1.0;
    int veces = 0;
    for (double a : ultimas) {
      int n = 0;
      for (double b : ultimas) n += std::fabs(a - b) < 1e-6 ? 1 : 0;
      /* con empate, el mas fino: el 0 (sin estirar) es el mas fino de todos */
      if (n > veces || (n == veces && a < mejor)) mejor = a, veces = n;
    }
    return mejor;
  }
};

/* a que alto de video corresponde un paso, para decirlo («1080p») */
inline int altoDePaso(int w, int h, double paso) {
  if (!(paso > 0.0)) return 0;
  for (const Medidas &m : medidasCorrientes())
    if (std::fabs(pasoDe(w, h, m) / paso - 1.0) < 0.0004) return m.h;
  return (int)std::lround(std::min((double)h, w * 9.0 / 16.0) / paso);
}

}  // namespace reescala
