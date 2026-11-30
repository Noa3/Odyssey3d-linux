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
      /* (v1.18, segunda vuelta, con Movie Mode a paso fijo) Las llegadas se ajustan a un PEINE de periodo fijo: cada
         una cae en el diente mas cercano (el siguiente, o dos o tres mas alla si se perdieron cuadros; en el mismo, si
         es un cuadro de mas, que no cuenta), y el peine se corrige un 30 % hacia cada llegada. El periodo sale del
         propio ajuste (primero el tramo medio, y dos vueltas mas con el afinado). Mas de cuatro dientes es un paron: se
         empieza de nuevo y ese rato no cuenta. «A su paso»: las llegadas a menos de 0,35 periodos de su diente.
         Antes se contaba tramo a tramo desde la mediana, con «un cuadro» hasta 1,7 medianas: con las llegadas a saltos
         de una captura de verdad, dos cuadros muy juntos (20 y 45 ms) contaban como uno. MEDIDO en el compositor aparte
         con saltos de +-12 ms: un video de 23,976 salia a ratos como de 23,4 o de 22,6, el boton se iba y el reloj de
         paso fijo se quedaba lento (114 cuadros de 120 cada 5 s). Contando por tramos no tiene arreglo (se probo con
         otros topes: o rompia la pelicula a 59,94 Hz, o contaba de mas o de menos): contra el peine cada llegada se
         aparta solo su propio salto, no la suma de dos */
      double per = (llegadas.back() - llegadas.front()) / (double)(llegadas.size() - 1);
      double cuadros = 0.0, tiempo = 0.0;
      double buenos = 0.0, vistos = 0.0;
      for (int vuelta = 0; vuelta < 3 && per > 0.0; vuelta++) {
        cuadros = tiempo = buenos = vistos = 0.0;
        double e = llegadas.front(), ini = e;   /* el diente en el que va, y donde empezo el tramo sin parones */
        for (size_t k = 1; k < llegadas.size(); k++) {
          const double n = std::round((llegadas[k] - e) / per);
          if (n < 1.0) continue;
          if (n > 4.0) {
            tiempo += e - ini;
            ini = e = llegadas[k];
            continue;
          }
          const double diente = e + n * per, error = llegadas[k] - diente;
          cuadros += n, vistos += 1.0;
          if (std::fabs(error) <= 0.35 * per) buenos += 1.0;
          e = diente + 0.3 * error;
        }
        tiempo += e - ini;
        if (cuadros > 0.0 && tiempo > 0.0) per = tiempo / cuadros;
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
