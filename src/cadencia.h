/* cadencia.h — (v1.18) a cuantos cuadros por segundo va el video que llega, y si es el ritmo de una pelicula.
   Rodolfo: «Cuando detectes que un video va a 24 cuadros por segundo, significa que es una pelicula. Quiero que
   automaticamente añadas al hub un boton que diga Movie Mode, para que [...] pongas todo el visor a los 24 frames,
   igual que la pelicula».

   Lo que se sabe del video es cuando llega cada cuadro nuevo de la captura. El compositor los manda cuando la ventana
   cambia, que con un video a pantalla completa es cuando el video cambia de cuadro; pero no llegan a paso exacto (van
   al refresco del monitor: a 165 Hz, un cuadro de pelicula dura 6 o 7 refrescos), a veces se pierde uno y a veces
   llega alguno de mas (el raton, un aviso). Asi que no se cuentan los cuadros de un segundo: se toman los ultimos
   segundos, se mira lo que tarda de corriente uno en llegar (la mediana), el que llega mucho antes es uno de mas y
   el que tarda el doble o el triple cuenta por dos o por tres; los cuadros por segundo son los cuadros contados entre
   el tiempo que ocuparon. Pelicula es de 23 a 25,4 (23,976, 24 y 25), con la mayor parte de los cuadros a su
   paso, y sostenido 3 s para ponerse y otros 3 para quitarse.
   Se prueba solo con tools/prueba_cadencia.cpp */
#pragma once

#include <algorithm>
#include <cmath>
#include <deque>
#include <vector>

struct Cadencia {
  std::deque<double> llegadas;   /* cuando llego cada cuadro nuevo, los ultimos kVentana segundos */
  double fps = 0.0;              /* 0 = todavia no se sabe */
  double alPaso = 0.0;           /* la parte de los cuadros que llegan a su paso */
  bool pelicula = false;
  double desde = -1.0;           /* desde cuando lo medido lleva diciendo lo contrario de `pelicula` */
  double mirado = -1.0;

  static constexpr double kVentana = 5.0;

  void olvidar() { *this = Cadencia{}; }
  /* llega un cuadro nuevo del video */
  void cuadro(double ahora) {
    llegadas.push_back(ahora);
    while (!llegadas.empty() && ahora - llegadas.front() > kVentana) llegadas.pop_front();
  }
  /* se rehace la cuenta (dos veces por segundo basta); true si `pelicula` cambio */
  bool mirar(double ahora) {
    if (mirado >= 0.0 && ahora - mirado < 0.5) return false;
    mirado = ahora;
    while (!llegadas.empty() && ahora - llegadas.front() > kVentana) llegadas.pop_front();
    fps = 0.0, alPaso = 0.0;
    if (llegadas.size() >= 40 && llegadas.back() - llegadas.front() >= 3.0) {
      std::vector<double> d;
      for (size_t i = 1; i < llegadas.size(); i++) d.push_back(llegadas[i] - llegadas[i - 1]);
      std::vector<double> o(d);
      std::nth_element(o.begin(), o.begin() + o.size() / 2, o.end());
      const double m = o[o.size() / 2];
      /* un cuadro a su paso tarda entre 0,55 y 1,7 medianas (a 60 Hz una pelicula alterna dos y tres refrescos: 1 y
         1,5); el que llega antes es uno de mas (se junta con el siguiente); el que tarda mas, uno o dos perdidos */
      double cuadros = 0.0, tiempo = 0.0, sumaPaso = 0.0, resto = 0.0;
      size_t buenos = 0, vistos = 0;
      for (double x : d) {
        x += resto, resto = 0.0;
        if (x < 0.55 * m) {
          resto = x;
          continue;
        }
        vistos++;
        if (x <= 1.7 * m) {
          cuadros += 1.0, tiempo += x, sumaPaso += x, buenos++;
        } else {
          const double paso = buenos ? sumaPaso / (double)buenos : m, n = std::round(x / paso);
          if (n >= 2.0 && n <= 4.0) cuadros += n, tiempo += x;   /* mas que eso es un paron: no cuenta */
        }
      }
      if (tiempo > 0.0 && vistos > 0) fps = cuadros / tiempo, alPaso = (double)buenos / (double)vistos;
    }
    const bool ahoraSi = fps >= 23.0 && fps <= 25.4 && alPaso >= 0.75;
    if (ahoraSi == pelicula) {
      desde = -1.0;
      return false;
    }
    if (desde < 0.0) desde = ahora;
    if (ahora - desde < 3.0) return false;
    pelicula = ahoraSi, desde = -1.0;
    return true;
  }
};
