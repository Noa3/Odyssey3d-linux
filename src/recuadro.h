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

  /* el recuadro de este cuadro (RGBA de lado x lado, el cuadro entero como se ve en pantalla), sin memoria.
     (v1.18, segunda vuelta) Rodolfo, con la primera ya instalada: «sigue esto medio roto». MEDIDO el 29-nov con cinco
     capturas del reproductor a su escala (2560 x 1440 puntos de CSS): el buscador de antes (lo que no casa entre las
     dos mitades) acertaba 2 de 5, y en una se pasaba un 3,5 % por la izquierda. Un video con mucha separacion entre sus
     dos imagenes («Edge of Space») no casa en media pantalla, con miniatura o sin ella, asi que por ahi no se puede.
     Ahora se busca lo que la miniatura tiene de suyo:
       - un MARCO: cuatro cantos rectos y cerrados (de pie a izquierda y derecha, tumbados arriba y abajo), cada uno
         con canto en el 82 % de su largo, del tamano y la forma de una miniatura y con su pie entre el 84 y el 93,5 %
         del alto (justo encima de la barra de tiempos);
       - que NO este tambien en la otra mitad (un marco del propio video sale en las dos, corrido lo que separa el video);
       - y que por dentro sea un video dividido en pequeno: su mitad izquierda se parece a la derecha.
     MEDIDO: las cinco capturas nuevas y las dos de antes, en su sitio al +-0,5 %; en 76 cuadros de video dividido sin
     rotulo, ninguno (con el marco solo salian 12; los quitan el sitio y la otra mitad) */
  static Recuadro buscar(const uint8_t *rgba, int lado, float aspecto = 16.0f / 9.0f) {
    Recuadro nada;
    if (lado < 64) return nada;
    const int S = lado, M = lado / 2;
    const int ya = (int)(S * 0.55f), yb = (int)(S * 0.97f), H = yb - ya;
    const float T = 14.0f, kCubre = 0.82f;
    std::vector<float> g((size_t)H * S);
    for (int y = 0; y < H; y++) {
      const uint8_t *p = rgba + (size_t)(y + ya) * S * 4;
      float *d = &g[(size_t)y * S];
      for (int x = 0; x < S; x++, p += 4) d[x] = 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
    }
    /* donde hay canto de pie (o en la columna de al lado: la copia chica lo deja a un punto) y donde tumbado */
    std::vector<uint8_t> bv((size_t)H * S, 0), bh((size_t)H * S, 0);
    for (int y = 0; y < H; y++)
      for (int x = 1; x < S - 1; x++)
        if (std::fabs(g[(size_t)y * S + x + 1] - g[(size_t)y * S + x - 1]) > T)
          bv[(size_t)y * S + x - 1] = bv[(size_t)y * S + x] = bv[(size_t)y * S + x + 1] = 1;
    for (int y = 1; y < H - 1; y++)
      for (int x = 0; x < S; x++)
        if (std::fabs(g[(size_t)(y + 1) * S + x] - g[(size_t)(y - 1) * S + x]) > T)
          bh[(size_t)(y - 1) * S + x] = bh[(size_t)y * S + x] = bh[(size_t)(y + 1) * S + x] = 1;
    /* sumas: cv[y][x] = cantos de pie de la columna x hasta la fila y; ch[y][x] = tumbados de la fila y hasta la columna x */
    std::vector<int> cv((size_t)(H + 1) * S, 0), ch((size_t)H * (S + 1), 0);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < S; x++) {
        cv[(size_t)(y + 1) * S + x] = cv[(size_t)y * S + x] + bv[(size_t)y * S + x];
        ch[(size_t)y * (S + 1) + x + 1] = ch[(size_t)y * (S + 1) + x] + bh[(size_t)y * S + x];
      }
    auto dePie = [&](int x, int y0, int y1) { return (float)(cv[(size_t)y1 * S + x] - cv[(size_t)y0 * S + x]) / (float)(y1 - y0); };
    auto tumbado = [&](int y, int x0, int x1) { return (float)(ch[(size_t)y * (S + 1) + x1] - ch[(size_t)y * (S + 1) + x0]) / (float)(x1 - x0); };
    float mejor = 0.0f;
    int mx0 = 0, my0 = 0, mx1 = 0, my1 = 0;
    std::vector<int> cs;
    for (int h = (int)(S * 0.055f); h < (int)(S * 0.15f); h++)
      for (int y0 = 2; y0 + h < H - 2; y0++) {
        const int y1 = y0 + h;
        if (y1 + ya < (int)(0.84f * S) || y1 + ya > (int)(0.935f * S)) continue;
        /* las columnas con canto de pie a todo lo alto; las seguidas son una */
        cs.clear();
        int desde = -1, ultima = -10, suma = 0, n = 0;
        for (int x = 1; x < S - 1; x++) {
          if (dePie(x, y0, y1) < kCubre) continue;
          if (x - ultima > 2) {
            if (n > 0) cs.push_back(suma / n);
            desde = x, suma = 0, n = 0;
          }
          suma += x, n++, ultima = x;
        }
        (void)desde;
        if (n > 0) cs.push_back(suma / n);
        for (size_t i = 0; i < cs.size(); i++)
          for (size_t j = i + 1; j < cs.size(); j++) {
            const int x0 = cs[i], x1 = cs[j], w = x1 - x0;
            if (w < (int)(0.06f * S)) continue;
            if (w > (int)(0.21f * S)) break;
            const float forma = (float)w / (float)h * aspecto;
            if (forma < 1.3f || forma > 2.7f) continue;
            const float arriba = tumbado(y0, x0, x1), abajo = tumbado(y1, x0, x1);
            if (arriba < kCubre || abajo < kCubre) continue;
            const float nota = std::min(std::min(dePie(x0, y0, y1), dePie(x1, y0, y1)), std::min(arriba, abajo)) + 0.001f * (float)w;
            if (nota > mejor) mejor = nota, mx0 = x0, my0 = y0, mx1 = x1, my1 = y1;
          }
      }
    if (mejor <= 0.0f) return nada;
    /* ¿el mismo marco en la otra mitad? Entonces es imagen del video */
    {
      float otra = 0.0f;
      const int corre = std::max(2, (int)(M * 0.12f));
      for (int d : {M, -M})
        for (int sft = -corre; sft <= corre; sft++) {
          const int xa = mx0 + d + sft, xb = mx1 + d + sft;
          if (xa < 1 || xb >= S - 1) continue;
          otra = std::max(otra, std::min(std::min(dePie(xa, my0, my1), dePie(xb, my0, my1)), std::min(tumbado(my0, xa, xb), tumbado(my1, xa, xb))));
        }
      if (otra >= 0.6f) return nada;
    }
    /* por dentro, un dividido en pequeno: la mitad izquierda se parece a la derecha (si hay imagen que comparar) */
    {
      const int ix0 = mx0 + 2, ix1 = mx1 - 1, iy0 = my0 + 2, iy1 = my1 - 1, an = ix1 - ix0, al = iy1 - iy0, w = an / 2;
      if (w >= 8 && al >= 8) {
        double s1 = 0, s2 = 0;
        for (int y = iy0; y < iy1; y++)
          for (int x = ix0; x < ix1; x++) s1 += g[(size_t)y * S + x], s2 += (double)g[(size_t)y * S + x] * g[(size_t)y * S + x];
        const double nn = (double)an * al, desv = std::sqrt(std::max(0.0, s2 / nn - (s1 / nn) * (s1 / nn)));
        if (desv >= 6.0) {
          double mejorC = -1.0;
          for (int sft = -3; sft <= 3; sft++) {
            const int d0 = an - w + sft;
            if (d0 < 0 || d0 + w > an) continue;
            double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
            for (int y = iy0; y < iy1; y++)
              for (int x = 0; x < w; x++) {
                const double a = g[(size_t)y * S + ix0 + x], b = g[(size_t)y * S + ix0 + d0 + x];
                sa += a, sb += b, saa += a * a, sbb += b * b, sab += a * b;
              }
            const double k = (double)w * al, va = saa - sa * sa / k, vb = sbb - sb * sb / k;
            if (va > 1e-3 && vb > 1e-3) mejorC = std::max(mejorC, (sab - sa * sb / k) / std::sqrt(va * vb));
          }
          if (mejorC < 0.35) return nada;
        }
      }
    }
    Recuadro r;
    r.hay = true;
    r.x0 = (float)mx0 / (float)S, r.x1 = (float)(mx1 + 1) / (float)S;
    r.y0 = (float)(my0 + ya) / (float)S, r.y1 = (float)(my1 + ya + 1) / (float)S;
    return r;
  }

  /* un analisis con memoria: aparece en cuanto se ve y se quita tras cuatro analisis sin verlo (v1.18, segunda vuelta:
     eran dos, y en el registro de Rodolfo salia y se iba varias veces por segundo) */
  Recuadro analizar(const uint8_t *rgba, int lado) {
    const Recuadro r = buscar(rgba, lado);
    if (r.hay) {
      puesto = r, faltas = 0;
    } else if (puesto.hay && ++faltas >= 4) {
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
