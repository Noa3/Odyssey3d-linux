/* proporcion.h — (v1.18) la proporcion de un video dividido lado a lado: medio o completo.
   Rodolfo: «algunos videos, al momento en el que se convierten, el lado a lado se muestra simetrico. Por ejemplo, en un
   circulo se ve completamente redondo, pero despues de la conversion el circulo parece ovalado».

   Hay dos maneras de guardar un video lado a lado. En el «medio» (el de casi todo YouTube) las dos imagenes van
   aplastadas a la mitad de ancho dentro de un cuadro de 16:9, y al estirar cada mitad al ancho de la pantalla vuelven
   a su forma: es lo que hace la trama desde siempre. En el «completo» cada imagen va a su tamano (dos de 1920x1080
   hacen un video de 3840x1080, de 32:9): a pantalla completa ese video sale con franjas negras arriba y abajo, y al
   estirar cada mitad al ancho entero la imagen queda el doble de ancha de lo que es. MEDIDO el 29-nov con un cuadro de
   prueba (un circulo en cada mitad) por el visor: en el completo el circulo sale de 1202 x 601 puntos; en el medio, de
   1202 x 1201.

   Arreglo: reconocer el completo por sus franjas y agrandar cada vista hasta que llene la pantalla a su proporcion
   (weave.frag, tun11.w = cuanto; lo de las filas de la barra del reproductor no se agranda: sigue donde se pica).
   Las franjas se buscan con cuidado, porque una escena oscura o un rotulo sobre negro no lo son:
     - por fila se lleva la mayor «cobertura» vista (la parte de sus puntos que no son negros), con un olvido lento:
       una franja de verdad no se enciende nunca, y la imagen acaba llenando todas sus filas;
     - la imagen se busca desde el centro hacia fuera: filas con mas de la mitad de sus puntos vistos encendidos. Un
       rotulo centrado sobre negro (la entrada de muchos videos) no llega;
     - por fuera de la imagen tiene que haber negro de verdad (la mitad de la franja pegada a la imagen: mas afuera
       pinta el reproductor su titulo y sus mandos, y eso no cuenta), parecido arriba y abajo;
     - la cuenta: el ancho de la ventana entre el alto de la imagen. Un 16:9 partido en dos da 3,56; una pelicula
       ancha partida en dos, 4,78; el medio da de 1,78 a 2,76 (lo mismo que cualquier pelicula). Completo desde 2,9;
     - y todo eso, igual durante 3 s.
   Puesto el completo, se quita cuando en esa mitad interior de las franjas aparece imagen durante 1,5 s (otro video,
   o no eran franjas). Solo lado a lado: de arriba y abajo no hay ejemplos.
   Se prueba solo con tools/prueba_proporcion.cpp */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

struct DetectorProporcion {
  bool completo = false;
  float cuanto = 0.0f;         /* lo que va al sombreador: 0 = medio (nada); si no, cuanto se agranda en vertical (hasta 2) */
  std::vector<float> visto;    /* por fila, la mayor cobertura vista */
  int seguidas = 0;
  float altoPropuesto = 0.0f;  /* la parte del alto que ocupa la imagen, segun el ultimo analisis */
  int filaDe = 0, filaHasta = 0;
  double dentroDesde = -1.0;

  static constexpr float kNegro = 0.07f;      /* un punto encendido: por encima de esto (0..1) */
  static constexpr float kOlvido = 0.997f;    /* a cinco analisis por segundo, la mitad en ~46 s */
  static constexpr float kCompleto = 2.9f;
  static constexpr int kSeguidas = 15;        /* 3 s a cinco analisis por segundo */

  void olvidar() { *this = DetectorProporcion{}; }

  /* (v1.18) la parte del alto que ocupa la imagen segun lo visto hasta ahora (1 si no hay franjas iguales arriba y
     abajo), y sus filas. Para los divididos sin apretar que no llegan a «completo» (apretado.h) */
  float altoImagen(int lado, int *de = nullptr, int *hasta = nullptr) const {
    if (de) *de = 0;
    if (hasta) *hasta = lado;
    if (lado < 16 || visto.size() != (size_t)lado) return 1.0f;
    const int medio = lado / 2;
    if (visto[(size_t)medio] < 0.5f) return 1.0f;
    int a = medio, b = medio + 1;
    while (a > 0 && visto[(size_t)a - 1] >= 0.5f) a--;
    while (b < lado && visto[(size_t)b] >= 0.5f) b++;
    const int arriba = a, abajo = lado - b;
    if (arriba < 4 || abajo < 4 || std::abs(arriba - abajo) > std::max(3, lado / 50) || b - a < lado / 4) return 1.0f;
    if (de) *de = a;
    if (hasta) *hasta = b;
    return (float)(b - a) / (float)lado;
  }

  /* un analisis sobre el cuadro entero (RGBA de lado x lado; `aspecto`, el ancho entre el alto de la ventana).
     true si cambio lo que hay que poner (`cuanto`) */
  bool analizar(const uint8_t *rgba, int lado, float aspecto, double ahora) {
    if (lado < 16) return false;
    std::vector<float> c((size_t)lado);
    for (int y = 0; y < lado; y++) {
      int n = 0;
      const uint8_t *p = rgba + (size_t)y * lado * 4;
      for (int x = 0; x < lado; x++, p += 4)
        if (0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2] > kNegro * 255.0f) n++;
      c[(size_t)y] = (float)n / (float)lado;
    }
    if (visto.size() != (size_t)lado) visto.assign((size_t)lado, 0.0f);
    for (int y = 0; y < lado; y++) visto[(size_t)y] = std::max(visto[(size_t)y] * kOlvido, c[(size_t)y]);
    if (completo) {
      /* se quita si la mitad interior de las franjas se llena de imagen */
      const int arriba = filaDe, abajo = lado - filaHasta;
      const int za = std::max(2, arriba / 2), zb = std::max(2, abajo / 2);
      double s = 0;
      int n = 0;
      for (int y = std::max(0, filaDe - za); y < filaDe - 2; y++) s += c[(size_t)y], n++;
      for (int y = filaHasta + 2; y < std::min(lado, filaHasta + zb); y++) s += c[(size_t)y], n++;
      if (n > 0 && s / n >= 0.3) {
        if (dentroDesde < 0.0) dentroDesde = ahora;
        if (ahora - dentroDesde > 1.5) {
          olvidar();
          return true;
        }
      } else {
        dentroDesde = -1.0;
      }
      return false;
    }
    /* la imagen, desde el centro hacia fuera */
    const int medio = lado / 2;
    auto nada = [&] {
      seguidas = 0;
      return false;
    };
    if (visto[(size_t)medio] < 0.5f) return nada();
    int a = medio, b = medio + 1;
    while (a > 0 && visto[(size_t)a - 1] >= 0.5f) a--;
    while (b < lado && visto[(size_t)b] >= 0.5f) b++;
    const int arriba = a, abajo = lado - b;
    if (arriba < 4 || abajo < 4 || std::abs(arriba - abajo) > std::max(3, lado / 50)) return nada();
    /* negro de verdad en la mitad de cada franja pegada a la imagen (con dos filas de paso: el reducido las mezcla) */
    for (int y = arriba - arriba / 2; y < arriba - 2; y++)
      if (visto[(size_t)y] > 0.02f) return nada();
    for (int y = b + 2; y < b + abajo / 2; y++)
      if (visto[(size_t)y] > 0.02f) return nada();
    const float alto = (float)(b - a) / (float)lado;
    if (aspecto / alto <= kCompleto) return nada();
    if (seguidas > 0 && std::fabs(alto - altoPropuesto) <= 0.012f) seguidas++;
    else seguidas = 1, altoPropuesto = alto;
    if (seguidas < kSeguidas) return false;
    completo = true, filaDe = a, filaHasta = b, dentroDesde = -1.0;
    cuanto = std::min(2.0f, 1.0f / alto);
    return true;
  }
};
