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
   Cada recorte vota por la rejilla mas gruesa en la que cabe, pero solo si la delata (ver kEscalon, abajo). La rejilla va centrada en la pantalla, que es donde la deja un reproductor que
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
                            /* menor que la pantalla: los que ya llegan a ella no se tocan; mayor: se reescala a ese tamano */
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
  /* (v1.23) y por encima de la pantalla, 6K (3240) y 8K (4320): Rodolfo, «tambien quiero poder hacer resoluciones
     superiores, 6k y 8k». Se reescala a ese tamano y la trama lo reduce a la pantalla */
  a.final = (fv == 1080 || fv == 1440 || fv == 2160 || fv == 3240 || fv == 4320) ? fv : 0;
  a.origen = (ov == 144 || ov == 360 || ov == 480 || ov == 720 || ov == 1080) ? ov : 0;
  if (!n.empty()) a.nitidez = (float)std::max(0.0, std::min(1.0, std::atof(n.c_str())));
  return a;
}

/* el paso minimo con el que se reescala (ver arriba) */
/* (v1.23) Rodolfo: «toda resolucion menor a un monitor se debe reescalar». Antes, 1,99: solo donde la recuperacion es
   exacta. Con menos de 2 pixeles por texel (un 1440p en 4K: 1,5; un 720p en el monitor de 2048: 1,6) el sombreador la
   aproxima. Por debajo de 1,4 casi cualquier imagen cabe en la rejilla y no se puede decir si viene estirada, ni habria
   nada que ganar (un 1080p en el de 2048: 1,07). MEDIDO con 1,2 (un 1800p en 4K): esa rejilla se llevaba votos de
   recortes de un 720p estirado y lo dejaba sin mayoria (3.00:5 1.20:4) */
constexpr double kPasoMinimo = 1.4;

/* las medidas corrientes de un video: las de 16:9 y las de 4:3 */
struct Medidas {
  int w, h;
};
inline const std::vector<Medidas> &medidasCorrientes() {
  /* (v1.23) y el 144p (Rodolfo: «el video actual esta a 144p y me leia 720»): a 15 pixeles por texel en 4K no estaba
     entre los posibles (se empezaba en 240p y se paraba en 12), y la mas gruesa en la que cabia era la de 720p, que
     esta contenida en la suya (15 = 5 x 3): su registro, «votan 3 · 3.00:3» */
  static const std::vector<Medidas> v = {{256, 144},  {426, 240},  {640, 360},  {854, 480},  {960, 540},   {1024, 576}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440},
                                         {192, 144},  {320, 240},  {480, 360},  {640, 480},  {768, 576},   {960, 720},  {1024, 768}, {1440, 1080}};
  return v;
}
/* el paso con que un reproductor ensena un video de esas medidas en una pantalla de w x h: lo ajusta entero, sin
   deformarlo (el mismo paso a lo ancho y a lo alto: un 854x480 en 3840x2160 va a 4,4965 y no a 4,5) */
inline double pasoDe(int w, int h, const Medidas &m) { return std::min((double)w / m.w, (double)h / m.h); }
/* los pasos posibles en una pantalla de `w` x `h`: los de las medidas corrientes, de 2 a kPasoMaximo pixeles por texel,
   del mas grueso al mas fino y sin repetir */
constexpr double kPasoMaximo = 20.5;   /* un 144p de 4:3 en 4K va a 20; mas grueso que eso no cabe en un recorte de 64 */
inline std::vector<double> pasosPosibles(int w, int h) {
  std::vector<double> v;
  for (const Medidas &m : medidasCorrientes()) v.push_back(pasoDe(w, h, m));
  std::sort(v.begin(), v.end(), [](double a, double b) { return a > b; });
  std::vector<double> r;
  for (double s : v)
    if (s >= kPasoMinimo && s <= kPasoMaximo && (r.empty() || r.back() / s > 1.0004)) r.push_back(s);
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
/* (29-nov, con el primer video de verdad) Un recorte solo cuenta si DELATA la rejilla: con la siguiente mas gruesa le tiene
   que sobrar al menos el doble, y mas de kEscalon. El registro de Rodolfo con el reescalado recien instalado: «medida 1:
   8 recortes con detalle · 9.00:5 6.00:4 4.50:4 … 2.00:8», y el paso saltando de 240p a 1080p, a 720p y a 480p cada pocos
   segundos («la pantalla da parpadeos mientras se ve un video, no parece hacer reescalado»). Lo suave de un video (un
   fondo desenfocado, una cara) cabe en CUALQUIER rejilla, y la regla de «la mas gruesa en la que cabe la mayoria» se
   quedaba con una gruesa al azar. MEDIDO despues con cuadros de video de verdad (tools/prueba_reescala.cpp): en un recorte
   suave sobra 0,35 · 0,32 · 0,28 · … · 0,18 de la rejilla mas gruesa a la mas fina, sin escalon; en uno con detalle de un
   720p estirado, 2,15 · 0,17 · 1,56 (el escalon en su rejilla, y la de despues vuelve a no caber) */
constexpr double kEscalon = 0.55;
constexpr double kMayoria = 0.7;      /* de los que votan, los que tienen que coincidir */
constexpr double kNitido = 1.0;       /* un recorte nitido: con la rejilla mas gruesa le sobra mas de esto */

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

/* los votos de una medida: por paso, cuantos recortes lo delatan; y los recortes nitidos que no caben en ninguna rejilla */
struct Votos {
  std::vector<std::pair<double, int>> porPaso;
  int sinRejilla = 0, nitidos = 0, conDetalle = 0;
  int total() const {
    int n = 0;
    for (const auto &v : porPaso) n += v.second;
    return n;
  }
};

/* una medida: de los recortes (RGBA8, uno tras otro, kLado x kLado cada uno) de una fuente de w x h, los votos. Cada recorte
   vota por la rejilla mas gruesa en la que cabe, y solo si hay escalon (ver kEscalon). En *dicho, lo mismo en texto */
inline Votos votar(const uint8_t *rgba, const int *x0, const int *y0, int w, int h, std::string *dicho = nullptr) {
  const std::vector<double> pasos = pasosPosibles(w, h);
  const size_t px = (size_t)kLado * kLado, np = pasos.size();
  std::vector<float> g(px);
  std::vector<int> votos(np, 0);
  std::vector<double> r(np);
  int conDetalle = 0, nitidos = 0, nitidosSinRejilla = 0, votan = 0;
  for (int k = 0; k < kRecortes && np > 0; k++) {
    const uint8_t *p = rgba + (size_t)k * px * 4;
    /* la luma de BT.709, la de los videos de 720p para arriba: con la matriz del video, el gris es su plano de luma y
       el de color (a media resolucion) no cuenta */
    for (size_t i = 0; i < px; i++) g[i] = 0.2126f * p[i * 4] + 0.7152f * p[i * 4 + 1] + 0.0722f * p[i * 4 + 2];
    if (detalle(g.data(), kLado) < kDetalleMinimo) continue;
    conDetalle++;
    for (size_t c = 0; c < np; c++) r[c] = sobra(g.data(), kLado, x0[k], y0[k], w * 0.5, h * 0.5, pasos[c]);
    const bool nitido = r[0] >= kNitido;
    nitidos += nitido ? 1 : 0;
    /* la mas gruesa en la que cabe */
    size_t c = 0;
    while (c < np && r[c] > kCabe) c++;
    if (c == np) {
      nitidosSinRejilla += nitido ? 1 : 0;
      continue;
    }
    /* dos casi iguales (854 y 853,33 de ancho): la que mejor ajusta */
    while (c + 1 < np && pasos[c] / pasos[c + 1] < 1.005 && r[c + 1] < r[c]) c++;
    /* el escalon: la de antes (la mas gruesa que no sea casi la misma) no cabe ni de lejos */
    size_t a = c;
    while (a > 0 && pasos[a - 1] / pasos[c] < 1.005) a--;
    /* (v1.23) si es la mas gruesa de todas, se compara con una al doble de paso (que no es de ningun video): antes un
       recorte asi no votaba, y la mas gruesa de la lista no podia salir nunca */
    const double antes = a > 0 ? r[a - 1] : sobra(g.data(), kLado, x0[k], y0[k], w * 0.5, h * 0.5, 2.0 * pasos[c]);
    if (antes < kEscalon || antes < 2.0 * std::max(r[c], 0.15)) continue;
    votos[c]++, votan++;
  }
  if (dicho) {
    char t[96];
    std::snprintf(t, sizeof t, "%d con detalle, %d nitidos (%d sin rejilla), votan %d ·", conDetalle, nitidos, nitidosSinRejilla, votan);
    *dicho = t;
    for (size_t c = 0; c < np; c++)
      if (votos[c]) std::snprintf(t, sizeof t, " %.2f:%d", pasos[c], votos[c]), *dicho += t;
  }
  Votos v;
  v.sinRejilla = nitidosSinRejilla, v.nitidos = nitidos, v.conDetalle = conDetalle;
  for (size_t c = 0; c < np; c++)
    if (votos[c]) v.porPaso.push_back({pasos[c], votos[c]});
  return v;
}

/* De medida en medida (v1.23, segunda vuelta). Rodolfo: «cambios de resolucion no son detectados hasta que se reabre el
   video». Su registro: con un video de verdad votan 0, 1 o 2 recortes por medida («votan 1 · 3.00:1»), y la regla de
   antes pedia en CADA medida dos votos y mayoria: casi todas se tiraban (un 720p tardo 65 s en salir) y un cambio a medias
   no llegaba a juntar tres medidas buenas seguidas. Ahora los votos se SUMAN: vale el paso que lleve kVotosParaValer o mas
   y kMayoria de los votos de las ultimas kMedidas medidas. Y un cambio se nota antes: si en las dos ultimas los votos (los
   mismos kVotosParaValer y la misma mayoria) son de otro paso, vale ese desde ya y lo anterior se olvida. Sin estirar (0):
   los recortes nitidos que no caben en ninguna rejilla pasan de esa cuenta y doblan a los votos */
constexpr int kMedidas = 6, kVotosParaValer = 3;
struct Historia {
  std::vector<Votos> ultimas;
  double vale = -1.0;
  void nueva() { ultimas.clear(), vale = -1.0; }
  /* el paso que sale de sumar las ultimas `n` medidas: -1 si no llega */
  double recuento(size_t n) const {
    std::vector<std::pair<double, int>> suma;
    int votos = 0, sinRejilla = 0;
    for (size_t k = ultimas.size() > n ? ultimas.size() - n : 0; k < ultimas.size(); k++) {
      sinRejilla += ultimas[k].sinRejilla;
      for (const auto &v : ultimas[k].porPaso) {
        votos += v.second;
        bool puesto = false;
        for (auto &q : suma)
          if (std::fabs(q.first / v.first - 1.0) < 0.005) q.second += v.second, puesto = true;   /* dos casi iguales: la misma */
        if (!puesto) suma.push_back(v);
      }
    }
    if (sinRejilla >= kVotosParaValer + 1 && sinRejilla >= 2 * votos) return 0.0;
    if (votos < kVotosParaValer) return -1.0;
    const auto mejor = std::max_element(suma.begin(), suma.end(), [](const auto &a, const auto &b) { return a.second < b.second; });
    return mejor->second >= (int)std::ceil(kMayoria * votos) ? mejor->first : -1.0;
  }
  void apunta(const Votos &v) {
    ultimas.push_back(v);
    if (ultimas.size() > (size_t)kMedidas) ultimas.erase(ultimas.begin());
    /* lo reciente manda si dice otra cosa: el video cambio */
    const double reciente = recuento(2);
    if (reciente >= 0.0 && vale >= 0.0 && std::fabs(reciente - vale) > 1e-6) {
      ultimas.erase(ultimas.begin(), ultimas.end() - (long)std::min<size_t>(2, ultimas.size()));
      vale = reciente;
      return;
    }
    const double todo = recuento((size_t)kMedidas);
    if (todo >= 0.0) vale = todo;
  }
  double paso() const { return vale; }
  /* la ultima medida no contradice lo que vale (sin votos para otro paso, o con mas para el suyo): mientras no, o
     mientras no vale ninguno, el visor mide cada segundo */
  bool estable() const {
    if (vale < 0.0 || ultimas.empty()) return false;
    const Votos &u = ultimas.back();
    int suyos = 0, otros = 0;
    for (const auto &v : u.porPaso) (vale > 0.0 && std::fabs(v.first / vale - 1.0) < 0.005 ? suyos : otros) += v.second;
    if (vale == 0.0) return otros == 0;
    return otros <= suyos && !(u.sinRejilla >= 3 && suyos == 0);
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
