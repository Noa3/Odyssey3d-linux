/* recuadro.h — (v1.18) el recuadro que el reproductor pinta sobre un video dividido al pasar por la barra de tiempos.
   Rodolfo: «la barra de reproduccion que juntaste para que parezca una barra individual, al momento en el que haces
   el desplazamiento entre los tiempos, el cuadro se ve mal, se ve como incorrecto».

   Al pasar el raton por la barra de tiempos (o al arrastrarla) YouTube ensena, encima de la barra y donde esta el
   raton, una miniatura del video con su hora. Esa miniatura cae en UNA de las dos mitades del cuadro y por encima de
   las filas de la barra (barra.h). MEDIDO el 29-nov con dos capturas del reproductor pasadas por el visor: con la
   miniatura en la mitad derecha, la franja de la barra se quedaba en el 10,9 % de abajo y la miniatura salia en la
   zona 3D, estirada al doble y en un solo ojo; con ella en la izquierda, el detector de la barra tomaba sus filas por
   barra (el 26 % de abajo en 2D) y de la miniatura solo se dibujaban los puntos claros, a trozos (los «mandos» de la
   franja son lo que brilla y destaca, y una miniatura es una foto).

   Arreglo: encontrar ese recuadro y decirselo a la trama (weave.frag, tun14). Alli se quita de las dos vistas (donde
   una mitad lo lleva encima se pone lo que ensena la otra) y se dibuja tal cual, en su sitio y para los dos ojos. Y
   antes de buscar las filas de la barra se borra del cuadro (limpiar), para que no pasen por barra.

   Como se encuentra, sobre la copia chica del cuadro entero (518 x 518), en su parte de abajo: por celdas de 6 x 6
   puntos, si las dos mitades casan ahi con algun corrimiento (hasta un 12 % del ancho de la mitad, como en barra.h);
   la miniatura es un cuadro del video, asi que se prueban todos los recuadros de su forma y de su tamano justo encima
   de la barra y se toma el mas lleno de celdas que no casan y mejor rodeado de video que si casa; la mitad que lo
   lleva es la que tiene canto en sus cuatro lados, y con esos cantos se afina. (Se probo antes por manchas de celdas
   y por parejas de cantos de pie: con video de verdad la mancha se juntaba con lo que el video saca de la pantalla, y
   la propia miniatura esta llena de cantos.)
   Se prueba solo con tools/prueba_recuadro.cpp */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

struct Recuadro {
  bool hay = false;
  float x0 = 0, y0 = 0, x1 = 0, y1 = 0;   /* en la ventana, de 0 a 1 (y desde arriba) */
};

struct DetectorRecuadro {
  Recuadro puesto;
  int faltas = 0;

  void olvidar() { *this = DetectorRecuadro{}; }

  /* el recuadro de este cuadro (RGBA de lado x lado, el cuadro entero como se ve en pantalla), sin memoria */
  static Recuadro buscar(const uint8_t *rgba, int lado, float aspecto = 16.0f / 9.0f) {
    Recuadro nada;
    if (lado < 64) return nada;
    const int mitad = lado / 2;
    const int C = 6;                                    /* la celda */
    const int yA = (int)(lado * 0.46f) / C * C, yB = (int)(lado * 0.97f) / C * C, H = yB - yA;
    const int filas = H / C, cols = mitad / C;
    if (filas < 8 || cols < 16) return nada;
    /* el gris de la zona (las dos mitades) */
    std::vector<float> g((size_t)H * lado);
    for (int y = yA; y < yB; y++) {
      const uint8_t *p = rgba + (size_t)y * lado * 4;
      float *d = &g[(size_t)(y - yA) * lado];
      for (int x = 0; x < lado; x++, p += 4) d[x] = 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
    }
    auto G = [&](int mit, int x, int y) { return g[(size_t)y * lado + (mit ? mitad : 0) + std::max(0, std::min(mitad - 1, x))]; };
    /* 1) por celda (con su vecindad de 12 x 12, leida un punto si y otro no), lo que queda de diferencia entre las dos
       mitades con el mejor corrimiento, en los dos sentidos y quedandose con el peor: el video de una mitad buscado
       sobre la miniatura de la otra a veces encuentra a que parecerse; la miniatura buscada en el video, no */
    const int S = (int)(mitad * 0.12f);
    std::vector<float> res((size_t)filas * cols);
    for (int cy = 0; cy < filas; cy++)
      for (int cx = 0; cx < cols; cx++) {
        float peor = 0.0f;
        for (int de = 0; de < 2; de++) {
          float mejor = 1e9f;
          for (int s = -S; s <= S; s += 3) {
            float suma = 0.0f;
            for (int y = -3; y < C + 3; y += 2) {
              const int yy = std::max(0, std::min(H - 1, cy * C + y));
              for (int x = -3; x < C + 3; x += 2) suma += std::fabs(G(de, cx * C + x, yy) - G(1 - de, cx * C + x + s, yy));
            }
            mejor = std::min(mejor, suma);
          }
          peor = std::max(peor, mejor);
        }
        res[(size_t)cy * cols + cx] = peor / 36.0f;
      }
    std::vector<float> orden(res);
    std::nth_element(orden.begin(), orden.begin() + orden.size() / 2, orden.end());
    const float umbral = std::max(14.0f, 2.2f * orden[orden.size() / 2]);
    /* la suma acumulada de las celdas que no casan, para contar las de cualquier rectangulo de un golpe */
    std::vector<int> ac((size_t)(filas + 1) * (cols + 1), 0);
    for (int cy = 0; cy < filas; cy++)
      for (int cx = 0; cx < cols; cx++)
        ac[(size_t)(cy + 1) * (cols + 1) + cx + 1] = (res[(size_t)cy * cols + cx] > umbral) + ac[(size_t)cy * (cols + 1) + cx + 1] +
                                                      ac[(size_t)(cy + 1) * (cols + 1) + cx] - ac[(size_t)cy * (cols + 1) + cx];
    auto cuenta = [&](int x0, int y0, int x1, int y1, int &tot) {   /* celdas [x0,x1) x [y0,y1), recortadas a la zona */
      x0 = std::max(0, x0), y0 = std::max(0, y0), x1 = std::min(cols, x1), y1 = std::min(filas, y1);
      tot = std::max(0, x1 - x0) * std::max(0, y1 - y0);
      if (tot == 0) return 0;
      return ac[(size_t)y1 * (cols + 1) + x1] - ac[(size_t)y0 * (cols + 1) + x1] - ac[(size_t)y1 * (cols + 1) + x0] + ac[(size_t)y0 * (cols + 1) + x0];
    };
    /* 2) la miniatura es un cuadro del video: en este cuadro aplastado a cuadrado, tan ancha como alta (si la ventana
       tiene la forma del video). Se prueban todos los cuadrados de su tamano justo encima de la barra, en la mitad de
       las celdas (el de a caballo del centro sale partido: un trozo pegado al borde de cada mitad, se mira aparte), y
       se toma el que mas se distingue de lo que lo rodea: lleno de celdas que no casan y rodeado de video que casa */
    const float deForma = (16.0f / 9.0f) / aspecto;     /* alto entre ancho, en celdas */
    struct Cand {
      int x0, y0, x1, y1;
      float nota;
    };
    Cand mejor{0, 0, 0, 0, 0.0f};
    for (int w = (int)(lado * 0.085f) / C; w <= (int)(lado * 0.21f) / C; w++) {
      const int h = std::max(3, (int)std::lround(w * deForma));
      for (int y0 = 0; y0 + h <= filas; y0++) {
        const float abajo = (float)(yA + (y0 + h) * C) / lado;
        if (abajo < 0.70f || abajo > 0.93f) continue;   /* justo encima de la barra, no en mitad de la pantalla */
        for (int x0 = -w + 3; x0 + 3 <= cols; x0++) {   /* tambien asomando por un borde de la mitad (a caballo) */
          int tot = 0, tr = 0;
          const int dentro = cuenta(x0, y0, x0 + w, y0 + h, tot);
          if (tot < 9 || dentro * 100 < tot * 72) continue;
          /* el anillo de dos celdas alrededor (lo que cae dentro de la zona) */
          int ta = 0;
          const int fuera = cuenta(x0 - 2, y0 - 2, x0 + w + 2, y0 + h + 2, ta) - dentro;
          tr = ta - tot;
          if (tr < 8) continue;
          const float nota = (float)dentro / tot - (float)fuera / tr;
          if (nota > mejor.nota) mejor = {x0, y0, x0 + w, y0 + h, nota};
        }
      }
    }
    if (mejor.nota < 0.42f) return nada;
    /* 3) que mitad lo lleva, y sus cantos de verdad. El recuadro tiene canto en sus cuatro lados y SOLO en su mitad:
       en la otra, ahi sigue el video. Cada canto se busca cerca del borde del candidato (que va por celdas, y que
       puede haberse comido un trozo de video que tampoco casaba) como el sitio donde mas canto hay en una mitad y
       menos en la otra. MEDIDO con dos capturas del reproductor: los de la miniatura dan 47-160 en su mitad y 9-25
       en la otra (arriba, 70 contra 52 en una: el video tenia ahi una raya); en los catorce falsos de 76 cuadros sin
       reproductor, arriba y abajo no pasaban de 34 o daban lo mismo en las dos mitades */
    auto filaDe = [&](int mit, int x, int ya, int yb) {   /* el canto de pie en la columna x, de media entre las filas */
      float s = 0.0f;
      for (int y = ya; y < yb; y++) s += std::fabs(G(mit, x - 2, y) - G(mit, x + 1, y));
      return s / (float)std::max(1, yb - ya);
    };
    auto colDe = [&](int mit, int y, int xa, int xb) {     /* el canto tumbado en la fila y, de media entre las columnas */
      float s = 0.0f;
      for (int x = xa; x < xb; x++) s += std::fabs(G(mit, x, y - 2) - G(mit, x, y + 1));
      return s / (float)std::max(1, xb - xa);
    };
    struct Canto {
      int donde;
      float suyo, otro;
    };
    /* de fuera hacia dentro, el primer sitio con canto claro en esta mitad y no en la otra (el de mas canto no vale:
       una miniatura de un video dividido trae sus dos imagenes, y por dentro tiene cantos mas marcados que su borde) */
    auto buscaV = [&](int mit, int desde, int hasta, int ya, int yb) {
      Canto c{desde, 0.0f, 0.0f};
      const int paso = hasta >= desde ? 1 : -1;
      for (int b = desde; b != hasta + paso; b += paso) {
        if (b < 2 || b > mitad - 3) continue;
        const float s = filaDe(mit, b, ya, yb), o = std::max(filaDe(1 - mit, b, ya, yb), std::max(filaDe(1 - mit, b - 2, ya, yb), filaDe(1 - mit, b + 2, ya, yb)));
        if (s >= 30.0f && s >= 1.8f * o) {
          /* y de ahi, el punto de mas canto de los tres siguientes: el borde cae a caballo de dos puntos */
          c = {b, s, o};
          for (int k = 1; k <= 3; k++) {
            const int q = b + k * paso;
            if (q < 2 || q > mitad - 3) break;
            const float s2 = filaDe(mit, q, ya, yb);
            if (s2 > c.suyo) c = {q, s2, o};
          }
          return c;
        }
      }
      return c;
    };
    auto buscaH = [&](int mit, int desde, int hasta, int xa, int xb, float veces) {
      Canto c{desde, 0.0f, 0.0f};
      const int paso = hasta >= desde ? 1 : -1;
      for (int b = desde; b != hasta + paso; b += paso) {
        if (b < 2 || b > H - 2) continue;
        const float s = colDe(mit, b, xa, xb), o = std::max(colDe(1 - mit, b, xa, xb), std::max(colDe(1 - mit, std::max(2, b - 2), xa, xb), colDe(1 - mit, std::min(H - 2, b + 2), xa, xb)));
        if (s >= 30.0f && s >= veces * o) {
          c = {b, s, o};
          for (int k = 1; k <= 3; k++) {
            const int q = b + k * paso;
            if (q < 2 || q > H - 2) break;
            const float s2 = colDe(mit, q, xa, xb);
            if (s2 > c.suyo) c = {q, s2, o};
          }
          return c;
        }
      }
      return c;
    };
    const bool porIzq = mejor.x0 <= 0, porDer = mejor.x1 >= cols;   /* asoma por un borde de la mitad: a caballo */
    const int px0 = std::max(0, mejor.x0) * C, px1 = std::min(cols, mejor.x1) * C, py0 = mejor.y0 * C, py1 = mejor.y1 * C;
    const int anchoEntero = (mejor.x1 - mejor.x0) * C;
    Recuadro r;
    float notaR = 0.0f;
    for (int mit = 0; mit < 2; mit++) {
      /* a caballo: el trozo que asoma por la derecha de la mitad es de la izquierda de la ventana, y al reves */
      if ((porDer && !porIzq && mit != 0) || (porIzq && !porDer && mit != 1)) continue;
      /* (el alto se mira en el tercio de en medio del ancho: el candidato puede traer un trozo de video a un lado) */
      const int xm0 = px0 + (px1 - px0) / 3, xm1 = px1 - (px1 - px0) / 3;
      const Canto aba = buscaH(mit, py1 + 10, py1 - 14, xm0, xm1, 2.0f), arr = buscaH(mit, py0 - 10, py0 + 14, xm0, xm1, 1.0f);
      if (aba.suyo < 30.0f || arr.suyo < 30.0f || aba.donde - arr.donde < 12) continue;
      const int ya = arr.donde + 3, yb = aba.donde - 3;
      Canto izq{0, 0.0f, 0.0f}, der{mitad, 0.0f, 0.0f};
      if (!porIzq) izq = buscaV(mit, px0 - 8, px0 + 26, ya, yb);
      if (!porDer) der = buscaV(mit, px1 + 8, px1 - 26, ya, yb);
      const bool izqBien = !porIzq && izq.suyo >= 30.0f, derBien = !porDer && der.suyo >= 30.0f;
      if (!izqBien && !derBien) continue;
      if (!(arr.suyo >= 1.3f * arr.otro) && !(izqBien && derBien)) continue;
      /* un lado sin canto claro (el video tenia ahi otro): se pone por el ancho que le toca a ese alto */
      const int alto = aba.donde - arr.donde;
      const int anchoForma = (int)std::lround(alto / deForma);
      int x0 = izq.donde, x1 = der.donde;
      if (porDer) x1 = x0 + std::max(anchoEntero, anchoForma);
      else if (porIzq) x0 = x1 - std::max(anchoEntero, anchoForma);
      else if (!izqBien) x0 = x1 - anchoForma;
      else if (!derBien) x1 = x0 + anchoForma;
      const float w = (float)(x1 - x0) / lado, h = (float)alto / lado, forma = w * aspecto / std::max(1e-4f, h);
      if (w < 0.07f || w > 0.30f || forma < 1.35f || forma > 2.6f) continue;
      const float nota = arr.suyo + aba.suyo + izq.suyo + der.suyo;
      if (nota <= notaR) continue;
      notaR = nota;
      const float des = mit ? (float)mitad : 0.0f;
      r.hay = true;
      r.x0 = (des + x0 - 2) / (float)lado, r.x1 = (des + x1 + 1) / (float)lado;
      r.y0 = (float)(yA + arr.donde - 2) / (float)lado, r.y1 = (float)(yA + aba.donde + 1) / (float)lado;
    }
    return r;
  }

  /* un analisis con memoria: aparece en cuanto se ve y se quita tras dos analisis sin verlo */
  Recuadro analizar(const uint8_t *rgba, int lado) {
    const Recuadro r = buscar(rgba, lado);
    if (r.hay) {
      puesto = r, faltas = 0;
    } else if (puesto.hay && ++faltas >= 2) {
      puesto = Recuadro{}, faltas = 0;
    }
    return puesto;
  }

  /* el cuadro sin el recuadro: donde lo lleva una mitad se copia lo de la otra (para buscar despues las filas de la barra) */
  static void limpiar(std::vector<uint8_t> &rgba, int lado, const Recuadro &r) {
    if (!r.hay) return;
    const int mitad = lado / 2;
    const int x0 = std::max(0, (int)(r.x0 * lado)), x1 = std::min(lado, (int)std::ceil(r.x1 * lado));
    const int y0 = std::max(0, (int)(r.y0 * lado)), y1 = std::min(lado, (int)std::ceil(r.y1 * lado));
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) {
        const int o = x < mitad ? x + mitad : x - mitad;
        if (o < 0 || o >= lado) continue;
        for (int c = 0; c < 4; c++) rgba[((size_t)y * lado + x) * 4 + c] = rgba[((size_t)y * lado + o) * 4 + c];
      }
  }
};
