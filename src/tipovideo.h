/* tipovideo.h — el tipo de video (normal, dividido lado a lado o arriba y abajo), mirando la imagen.
   Lo usa el visor con `--detectar` (vkview.cpp); aqui aparte, sin Vulkan, para probarlo solo: tools/prueba_tipo.cpp

   En un video dividido las dos mitades son casi la misma imagen, corrida unos puntos en horizontal (el
   paralaje); en uno normal no se parecen. Se miran dos cosas, sobre el cuadro chico que ya se lee para
   la red (reducido a la mitad): el parecido de la imagen y el del detalle (la imagen menos su version
   borrosa), con la mitad derecha corrida hasta 6 puntos. Con la imagen sola, un paisaje (cielo arriba y
   suelo abajo en las dos mitades) parecia dividido; con el detalle solo, una pelicula oscura se acercaba
   a un 3D de detalle suave. MEDIDO 26-nov con tres videos 3D lado a lado y tres normales de YouTube
   (ventanas de 3 s, 5 muestras por segundo): los 3D dan imagen 0,77-0,99 y detalle 0,27-0,83; los
   normales, imagen hasta 0,86 con detalle hasta 0,03 (paisaje) o detalle hasta 0,21 con imagen hasta
   0,50 (pelicula). Regla: dividido si imagen > 0,65 Y detalle > 0,12 (18 de 18 ventanas en los 3D, 0
   de 18 en los normales). Arriba y abajo, igual con las mitades de arriba y de abajo (sin ejemplos
   medidos todavia). Una ventana se decide con 3 s que tengan imagen (no negro); como mucho a los 8 s.

   (v1.18) Ya no se mira una sola vez. Rodolfo: «Analiza a fondo porque no se activa siempre en videos sbs 3d, en
   ocasiones falla». Antes se decidia con la primera ventana y no se volvia a mirar: si esos 3 s caian en un anuncio, en
   la entrada del video (un rotulo en 2D a todo lo ancho) o en una escena dificil, el video se quedaba en «normal»
   hasta el final. MEDIDO el 29-nov con cuatro videos divididos de YouTube y uno normal (la misma regla, ventanas de
   3 s repartidas por el video, y trece de sus cuadros por este mismo detector dentro del visor):
     - un anuncio de antes del video: imagen 0,06 · detalle 0,02;
     - la entrada en 2D de una compilacion (sus primeros 4,5 s): imagen -0,17 · detalle 0,07; desde ahi, 0,98 · 0,76;
     - escenas divididas que la regla no ve (mucha textura fina con mucho relieve, cosas que salen de la pantalla):
       3 de 36 ventanas en una compilacion y 8 de 61 en otra, sueltas, con imagen 0,35-0,82 y detalle 0,06-0,26; en un
       trailer y en un anime, ninguna de 29 y de 47;
     - el video normal (paisajes): ninguna de 71 ventanas, con imagen hasta 0,81 y detalle hasta 0,09: los umbrales no
       se pueden bajar, las escenas dificiles y los paisajes se pisan.
   Ahora: la primera ventana decide como antes (si sale dividido, se cambia a los 3 s). Si sale normal, se sigue
   mirando, mas despacio (dos muestras por segundo) y con mas cuidado, porque son muchas ventanas a lo largo de una
   pelicula: se cambia con una ventana clara (imagen > 0,80 Y detalle > 0,25: lejos de todo lo normal medido) o con
   dos ventanas seguidas que pasen la regla. Y se deja de mirar en cuanto el modo lo cambia otro (el usuario, con la
   pastilla o una tecla): lo que el elige no se le discute.
   Como ahora se mira todo el video, lo que antes era un riesgo de 3 s lo es de horas: por eso las bandas negras se
   quitan de la comparacion (ver medir()). Sobre 73 cuadros sueltos de cuatro videos divididos y 105 de siete normales
   (paisajes, animacion, entrevista, trailer con franjas, video musical en 4:3, juego a pantalla partida), la regla da
   61 de 73 y 1 de 105: el que queda es un juego a pantalla partida arriba y abajo (0,66 · 0,42), que cuadro a cuadro
   no se distingue de un dividido. Se probo tambien comparar por trozos (cada uno con su corrimiento): recuperaba
   siete de los divididos dificiles, pero ese mismo juego a pantalla partida pasaba tambien de lado a lado (sus dos
   jugadores llevan el mismo rotulo en el mismo sitio). No se puso */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

struct DetectorTipo {
  bool activo = false, decidido = false;
  bool vigilando = false;   /* (v1.18) la primera ventana salio normal: se sigue mirando */
  int previo = 0;           /* (v1.18) lo que dijo la ventana anterior mientras se vigila (0, 2 o 4) */
  int ventanas = 0;         /* (v1.18) las ventanas cerradas */
  double desde = -1.0, ultima = -1.0;
  std::vector<float> lumLR, detLR, lumTB, detTB;

  static constexpr double kVentana = 3.0, kTope = 8.0;   /* una ventana: 3 s con imagen; como mucho 8 s */
  static constexpr double kCadaVigilando = 0.45;         /* vigilando: una muestra cada medio segundo (con holgura) */
  static constexpr size_t kMinimas = 5;                  /* muestras con imagen para cerrar una ventana a los 3 s */

  static float ncc(const std::vector<float> &a, const std::vector<float> &b, int w, int ax, int bx, int ay, int by, int ancho,
                   int alto) {
    double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
    const int n = ancho * alto;
    for (int y = 0; y < alto; y++)
      for (int x = 0; x < ancho; x++) {
        const double va = a[(size_t)(ay + y) * w + ax + x], vb = b[(size_t)(by + y) * w + bx + x];
        sa += va, sb += vb, saa += va * va, sbb += vb * vb, sab += va * vb;
      }
    const double ca = saa - sa * sa / n, cb = sbb - sb * sb / n, cab = sab - sa * sb / n;
    return (ca > 1e-9 && cb > 1e-9) ? (float)(cab / std::sqrt(ca * cb)) : 0.0f;
  }
  /* el mejor parecido entre dos rectangulos de `img` (ancho `w`) del mismo tamano, con el segundo corrido
     en horizontal hasta `d` */
  static float mejor(const std::vector<float> &img, int w, int ax, int ay, int bx, int by, int ancho, int alto, int d) {
    float m = -1.0f;
    for (int dx = -d; dx <= d; dx++) {
      const int a0 = dx >= 0 ? ax + dx : ax, b0 = dx >= 0 ? bx : bx - dx, an = ancho - std::abs(dx);
      m = std::max(m, ncc(img, img, w, a0, b0, ay, by, an, alto));
    }
    return m;
  }
  /* lo que mide un cuadro (RGBA de sz x sz): el parecido de imagen y de detalle, lado a lado y arriba y abajo.
     false = casi sin imagen (negro, un fundido): no cuenta */
  static bool medir(const uint8_t *rgba, int sz, float &iLR, float &dLR, float &iTB, float &dTB) {
    const int n = sz / 2;
    std::vector<float> g((size_t)n * n), b((size_t)n * n), t((size_t)n * n), h((size_t)n * n);
    for (int y = 0; y < n; y++)
      for (int x = 0; x < n; x++) {
        float s = 0.0f;
        for (int k = 0; k < 4; k++) {
          const uint8_t *p = rgba + ((size_t)(2 * y + (k >> 1)) * sz + (size_t)(2 * x + (k & 1))) * 4;
          s += 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
        }
        g[(size_t)y * n + x] = s / (4.0f * 255.0f);
      }
    /* el borroso: [1 4 6 4 1] / 16 en las dos direcciones, dos veces */
    auto pasa = [&](const std::vector<float> &de, std::vector<float> &a, bool horizontal) {
      static const float k[5] = {1 / 16.f, 4 / 16.f, 6 / 16.f, 4 / 16.f, 1 / 16.f};
      for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
          float s = 0.0f;
          for (int j = -2; j <= 2; j++) {
            const int xx = horizontal ? std::max(0, std::min(n - 1, x + j)) : x, yy = horizontal ? y : std::max(0, std::min(n - 1, y + j));
            s += k[j + 2] * de[(size_t)yy * n + xx];
          }
          a[(size_t)y * n + x] = s;
        }
    };
    pasa(g, t, true), pasa(t, b, false), pasa(b, t, true), pasa(t, b, false);
    for (size_t i = 0; i < h.size(); i++) h[i] = g[i] - b[i];
    /* con poca imagen (negro, un fundido) la muestra no cuenta */
    auto desv = [&](int x0, int ancho) {
      double s = 0, ss = 0;
      for (int y = 0; y < n; y++)
        for (int x = x0; x < x0 + ancho; x++) s += g[(size_t)y * n + x], ss += (double)g[(size_t)y * n + x] * g[(size_t)y * n + x];
      const double m = s / (ancho * n);
      return std::sqrt(std::max(0.0, ss / (ancho * n) - m * m));
    };
    const int mitad = n / 2;
    if (std::min(desv(0, mitad), desv(mitad, mitad)) <= 0.03) return false;
    /* (v1.18) las bandas negras, fuera de la comparacion. Una pelicula con franjas arriba y abajo tiene en las dos
       mitades de lado a lado el mismo canto de franja, y un 4:3 con franjas a los lados lo tiene en las dos mitades de
       arriba y abajo: ese canto casa solo, con cualquier corrimiento. MEDIDO el 29-nov con cuadros sueltos de videos
       normales: un video musical en 4:3 daba arriba y abajo imagen 0,66 · detalle 0,66 (pasaba la regla: se habria
       puesto en «arriba y abajo»), y sin sus franjas 0,37 · 0,04; un trailer con franjas, lado a lado 0,63 · 0,46.
       Para lado a lado se quitan solo las filas negras de arriba y de abajo (las comparten las dos mitades); para
       arriba y abajo, solo las columnas de los lados. Las otras no: en un dividido cada mitad lleva las suyas */
    auto negra = [&](int k, bool fila) {
      double s = 0;
      float mx = 0.0f;
      for (int j = 0; j < n; j++) {
        const float v = fila ? g[(size_t)k * n + j] : g[(size_t)j * n + k];
        s += v, mx = std::max(mx, v);
      }
      return s / n < 0.035 && mx < 0.10f;
    };
    auto banda = [&](bool fila, int &de, int &hasta) {
      de = 0, hasta = n;
      while (de < n * 2 / 5 && negra(de, fila)) de++;
      while (hasta > n * 3 / 5 && negra(hasta - 1, fila)) hasta--;
      if (de > 0) de += 3;          /* el borroso mezcla la franja con la imagen en sus tres puntos de al lado */
      if (hasta < n) hasta -= 3;
    };
    int y0, y1, x0, x1;
    banda(true, y0, y1), banda(false, x0, x1);
    iLR = mejor(g, n, 0, y0, mitad, y0, mitad, y1 - y0, 6);
    dLR = mejor(h, n, 0, y0, mitad, y0, mitad, y1 - y0, 6);
    iTB = mejor(g, n, x0, 0, x0, mitad, x1 - x0, mitad, 6);
    dTB = mejor(h, n, x0, 0, x0, mitad, x1 - x0, mitad, 6);
    return true;
  }
  /* la regla: 0 normal · 2 lado a lado · 4 arriba y abajo */
  static int regla(float iLR, float dLR, float iTB, float dTB) {
    return (iLR > 0.65f && dLR > 0.12f) ? 2 : ((iTB > 0.65f && dTB > 0.12f) ? 4 : 0);
  }
  /* una ventana clara: lejos de todo lo normal medido (imagen hasta 0,86 con detalle hasta 0,09; detalle hasta 0,35
     con imagen hasta 0,50) */
  static bool clara(int tipo, float iLR, float dLR, float iTB, float dTB) {
    return tipo == 2 ? (iLR > 0.80f && dLR > 0.25f) : (tipo == 4 && iTB > 0.80f && dTB > 0.25f);
  }
  /* (v1.18) el modo lo cambio otro (el usuario): no se mira mas */
  void parar() { decidido = true; }

  /* una muestra; true si hay que cambiar a `tipo` (2 lado a lado, 4 arriba y abajo). Despues de un true no se mira mas */
  bool muestra(const uint8_t *rgba, int sz, double ahora, int &tipo) {
    if (!activo || decidido) return false;
    if (vigilando && ultima >= 0.0 && ahora - ultima < kCadaVigilando) return false;
    ultima = ahora;
    if (desde < 0.0) desde = ahora;
    float iLR0 = 0, dLR0 = 0, iTB0 = 0, dTB0 = 0;
    if (medir(rgba, sz, iLR0, dLR0, iTB0, dTB0)) lumLR.push_back(iLR0), detLR.push_back(dLR0), lumTB.push_back(iTB0), detTB.push_back(dTB0);
    const bool bastan = ahora - desde >= kVentana && lumLR.size() >= kMinimas;
    if (!bastan && ahora - desde < kTope) return false;
    /* la ventana se cierra */
    auto mediana = [](std::vector<float> v) {
      if (v.empty()) return 0.0f;
      std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
      return v[v.size() / 2];
    };
    const float iLR = mediana(lumLR), dLR = mediana(detLR), iTB = mediana(lumTB), dTB = mediana(detTB);
    const size_t muestras = lumLR.size();
    const double dura = ahora - desde;
    const int v = regla(iLR, dLR, iTB, dTB);
    lumLR.clear(), detLR.clear(), lumTB.clear(), detTB.clear();
    desde = -1.0;
    ventanas++;
    auto nombre = [](int t) { return t == 2 ? "video dividido lado a lado" : t == 4 ? "video dividido arriba y abajo" : "video normal"; };
    if (!vigilando) {
      /* la primera ventana: como siempre */
      std::printf("[tipo] %s en %.1f s (%zu muestras con imagen): lado a lado imagen %.2f detalle %.2f · arriba/abajo imagen %.2f "
                  "detalle %.2f%s\n",
                  nombre(v), dura, muestras, iLR, dLR, iTB, dTB, v == 0 ? " · se sigue mirando por si cambia" : "");
      std::fflush(stdout);
      if (v != 0) {
        decidido = true, tipo = v;
        return true;
      }
      vigilando = true, previo = 0;
      return false;
    }
    /* vigilando. Una ventana casi sin imagen ni cuenta ni rompe la racha */
    if (muestras < 3) return false;
    const bool ya = v != 0 && (clara(v, iLR, dLR, iTB, dTB) || v == previo);
    if (v != 0 || previo != 0) {   /* solo se dice cuando algo se mueve: una pelicula normal no llena el registro */
      std::printf("[tipo] ventana %d (%.1f s, %zu muestras): %s · lado a lado imagen %.2f detalle %.2f · arriba/abajo imagen %.2f detalle "
                  "%.2f · %s\n",
                  ventanas, dura, muestras, nombre(v), iLR, dLR, iTB, dTB,
                  ya ? "se cambia" : v != 0 ? "se confirma con la siguiente" : "no se confirmo");
      std::fflush(stdout);
    }
    if (ya) {
      decidido = true, tipo = v;
      return true;
    }
    previo = v;
    return false;
  }
};
