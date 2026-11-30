/* apretado.h — (v1.18) ¿las dos imagenes de un video dividido vienen apretadas a la mitad de ancho, o a su tamano?
   Rodolfo, con «Край космоса (VR Версия) - Edge of Space (VR Edition)» a pantalla completa: «y este ovalado».

   Ese video mide 1280x664: dos imagenes de 640x664 SIN apretar (las de los visores de carton, donde cada ojo mira su
   mitad de la pantalla tal cual), y al estirar cada una al ancho entero la Tierra sale el doble de ancha. No tiene las
   franjas del «completo» de 32:9 (proporcion.h): llena el cuadro como cualquier medio SBS, asi que por la forma del
   cuadro no se distingue. Dos pistas, y una salida a mano:

   1. El titulo del video (el que publica el navegador por MPRIS). «Full SBS», «FSBS», «VR», «Cardboard»: sin
      apretar. «Half SBS», «HSBS»: apretado. Manda la primera que diga algo; VR180 y 360 no cuentan (son otra cosa).
   2. La propia imagen. Al apretar una imagen a la mitad de ancho sus cambios de izquierda a derecha quedan el doble
      de bruscos que los de arriba abajo. MEDIDO el 29-nov con 208 cuadros de 11 videos de YouTube, leidos como aqui
      (reducidos sin deformar y sin filtrar): el cociente entre unos y otros (en logaritmo) da de media -0,31 a +0,21
      en lo que no va apretado (este video: -0,37) y de +0,30 a +0,49 en tres medios SBS de verdad; cuadro a cuadro
      separa el 85 %. Pero no basta sola: un video con mucha linea horizontal da -0,31 sin apretar y -0,04 apretado,
      lo mismo que otro sin apretar. Por eso, sin titulo que lo diga, solo se da por «sin apretar» lo que queda muy
      por debajo de lo que daria un apretado (media menor que -0,2 con doce escenas), y con titulo la imagen solo sirve
      para desmentirlo (media claramente por encima de +0,235).
      Las muestras cuentan cuando la escena ha cambiado (o cada 5 s): diez cuadros de la misma toma son uno.
   3. A mano: picar otra vez en «Dividido» (vkview.cpp) pasa de automatico a «sin apretar» y a «apretado».
   Se prueba solo con tools/prueba_apretado.cpp */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace apretado {

/* lo que dice el titulo: +1 sin apretar · -1 apretado · 0 nada */
inline int pistaDelTitulo(const std::string &titulo) {
  std::string t = " ";
  for (unsigned char c : titulo) {
    if (c >= 0x80 || std::isalnum(c)) t.push_back((char)(c < 0x80 ? std::tolower(c) : c));
    else if (t.back() != ' ') t.push_back(' ');
  }
  if (t.back() != ' ') t.push_back(' ');
  auto hay = [&](const char *que) { return t.find(que) != std::string::npos; };
  if (hay(" half sbs ") || hay(" hsbs ") || hay(" h sbs ") || hay(" half side by side ") || hay(" halfsbs ")) return -1;
  if (hay(" full sbs ") || hay(" fsbs ") || hay(" f sbs ") || hay(" full side by side ") || hay(" fullsbs ")) return 1;
  if (hay(" vr180 ") || hay(" vr 180 ") || hay(" 360 ") || hay(" vr360 ") || hay(" 180 ")) return 0;
  if (hay(" vr ") || hay(" cardboard ") || hay(" vr box ") || hay(" vrbox ")) return 1;
  return 0;
}

struct Medida {
  bool vale = false;
  float lr = 0.0f;         /* log(cambios en horizontal / cambios en vertical) */
  float oblicuos = 0.5f;   /* de los cantos oblicuos, la parte mas horizontal que vertical */
  float firma[48] = {};    /* la escena, en 8 x 6 medias */
};

/* una medida sobre el trozo [x0,x1) x [y0,y1) de un RGBA de `ancho` puntos por fila, leido SIN deformar */
inline Medida medir(const uint8_t *rgba, int ancho, int x0, int x1, int y0, int y1) {
  Medida m;
  const int w = x1 - x0, h = y1 - y0;
  if (w < 48 || h < 48) return m;
  std::vector<float> l((size_t)w * h), s((size_t)w * h);
  for (int y = 0; y < h; y++) {
    const uint8_t *p = rgba + ((size_t)(y0 + y) * ancho + x0) * 4;
    for (int x = 0; x < w; x++, p += 4) l[(size_t)y * w + x] = 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
  }
  for (int by = 0; by < 6; by++)
    for (int bx = 0; bx < 8; bx++) {
      double suma = 0;
      int n = 0;
      for (int y = by * h / 6; y < (by + 1) * h / 6; y += 2)
        for (int x = bx * w / 8; x < (bx + 1) * w / 8; x += 2) suma += l[(size_t)y * w + x], n++;
      m.firma[by * 8 + bx] = n ? (float)(suma / n) : 0.0f;
    }
  /* un suavizado de 3x3: fuera el ruido de la compresion */
  for (int y = 1; y < h - 1; y++)
    for (int x = 1; x < w - 1; x++) {
      const float *c = &l[(size_t)y * w + x];
      s[(size_t)y * w + x] = (c[-w - 1] + c[-w] + c[-w + 1] + c[-1] + c[0] + c[1] + c[w - 1] + c[w] + c[w + 1]) / 9.0f;
    }
  double sx = 0, sy = 0;
  std::vector<int> cuenta(512, 0);
  std::vector<float> gxs, gys;
  gxs.reserve((size_t)w * h), gys.reserve((size_t)w * h);
  for (int y = 2; y < h - 2; y++)
    for (int x = 2; x < w - 2; x++) {
      const float gx = std::fabs(s[(size_t)y * w + x + 1] - s[(size_t)y * w + x - 1]);
      const float gy = std::fabs(s[(size_t)(y + 1) * w + x] - s[(size_t)(y - 1) * w + x]);
      sx += gx, sy += gy;
      gxs.push_back(gx), gys.push_back(gy);
      cuenta[std::min(511, (int)std::hypot(gx, gy))]++;
    }
  const size_t n = gxs.size();
  if (n < 1000) return m;
  /* una escena lisa u oscura no dice nada */
  if ((sx + sy) / (double)n < 1.6) return m;
  m.lr = (float)std::log(std::max(1e-6, sx) / std::max(1e-6, sy));
  /* los cantos: el 20 % de mas cambio (y al menos 6 niveles) */
  int umbral = 511;
  for (size_t ac = 0; umbral > 6; umbral--) {
    ac += (size_t)cuenta[(size_t)umbral];
    if (ac >= n / 5) break;
  }
  size_t ob = 0, hor = 0;
  for (size_t i = 0; i < n; i++) {
    if (std::hypot(gxs[i], gys[i]) < (float)umbral) continue;
    const float a = gxs[i] + 0.5f, b = gys[i] + 0.5f;
    if (a > 4.0f * b || b > 4.0f * a) continue;   /* ni horizontes ni postes: solo lo oblicuo */
    ob++;
    if (a > b) hor++;
  }
  m.oblicuos = ob > 200 ? (float)hor / (float)ob : 0.5f;
  m.vale = true;
  return m;
}

}  // namespace apretado

struct DetectorApretado {
  int estado = 0;   /* 0 = sin decidir (se queda como siempre: apretado) · 1 = apretado · 2 = sin apretar */
  int pista = 0;    /* lo que dice el titulo */
  std::deque<float> lr, ob;
  float firma[48] = {};
  bool hayFirma = false;
  double ultima = -1.0;
  float media = 0.0f, oblicuos = 0.5f;   /* lo ultimo calculado, para el registro */

  static constexpr size_t kVentana = 24;
  static constexpr float kMedio = 0.235f;   /* a medio camino entre lo que da lo apretado (+0,47) y lo que no (0) */

  void olvidar() { *this = DetectorApretado{}; }

  /* el titulo ha cambiado (otro video): lo medido ya no vale. true si cambio el estado */
  bool titulo(const std::string &t) {
    const int antes = estado;
    lr.clear(), ob.clear(), hayFirma = false, ultima = -1.0;
    pista = apretado::pistaDelTitulo(t);
    estado = pista > 0 ? 2 : pista < 0 ? 1 : 0;
    return estado != antes;
  }

  /* una medida; true si cambio el estado */
  bool muestra(const apretado::Medida &m, double ahora) {
    if (!m.vale) return false;
    if (hayFirma) {
      double d = 0;
      for (int i = 0; i < 48; i++) d += std::fabs(m.firma[i] - firma[i]);
      d /= 48.0;
      /* la misma toma: no es una muestra nueva (salvo cada 5 s, por los videos de una sola escena) */
      if (ahora - ultima < 1.2 || (d < 6.0 && ahora - ultima < 5.0)) return false;
    }
    std::copy(m.firma, m.firma + 48, firma), hayFirma = true, ultima = ahora;
    lr.push_back(m.lr), ob.push_back(m.oblicuos);
    while (lr.size() > kVentana) lr.pop_front(), ob.pop_front();
    return decidir();
  }

  bool decidir() {
    const int antes = estado;
    const size_t n = lr.size();
    if (n > 0) {
      double s = 0, ss = 0, f = 0;
      for (size_t i = 0; i < n; i++) s += lr[i], ss += (double)lr[i] * lr[i], f += ob[i];
      const double m = s / n, desv = std::max(0.2, std::sqrt(std::max(0.0, ss / n - m * m))), se = desv / std::sqrt((double)n);
      media = (float)m, oblicuos = (float)(f / n);
      const bool claroApretado = n >= 8 && m - 2.5 * se > kMedio;
      const bool claroSin = n >= 12 && m < -0.2 && m + 3.0 * se < -0.02 && f / n < 0.5;
      if (pista < 0) estado = 1;
      else if (pista > 0) estado = claroApretado ? 1 : 2;
      else if (claroSin) estado = 2;
      else if (claroApretado) estado = 1;
    } else {
      estado = pista > 0 ? 2 : pista < 0 ? 1 : estado;
    }
    return estado != antes;
  }
};
