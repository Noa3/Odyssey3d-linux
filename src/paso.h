/* paso.h — (v1.18) los cuadros de una pelicula, a paso fijo («Movie Mode»).
   Rodolfo: «quiero que la pantalla muestre 24», y a «¿hago que Movie Mode reparta los cuadros a paso fijo, aunque
   retrase la imagen un cuadro?»: «Sí, a paso fijo».

   Los cuadros del video no llegan al visor a paso: MEDIDO en el registro del servicio el 28-nov (28 medidas de 5 s con
   YouTube en el navegador), el hueco mas largo entre dos cuadros es de 61 ms de mediana, cuando un cuadro de pelicula
   son 41,7, y en 15 de las 28 hay huecos de mas de 50 ms. Enseñando cada cuadro en cuanto llega, esos saltos se ven.

   Aqui se lleva un reloj propio que da un «toque» cada cuadro de pelicula (cada T segundos: T sale de cadencia.h y se
   afina solo), y el visor toma el cuadro nuevo de la captura cuando toca, no cuando llega. El reloj se pone a medio
   camino entre llegada y llegada (cada llegada lo corrige un poco: si llegan pronto se adelanta, si tarde se atrasa),
   asi que un cuadro que llega hasta medio cuadro antes o despues de su hora sale igualmente a su paso. Lo que cuesta:
   la imagen va, de media, medio cuadro por detras (21 ms a 24) y hasta uno entero.
   Si a un toque no ha llegado nada (el cuadro viene tarde), ese cuadro sale en cuanto llegue y el reloj sigue a lo
   suyo; si entre dos toques llegan dos, sale el ultimo (el otro se pierde: sin guardar cuadros no hay otra).
   Con el monitor a un numero entero de refrescos por cuadro (119,88 Hz con una pelicula de 23,976: cinco justos; es lo
   que pone «Movie Mode · 120 Hz») el reloj no va por libre: se ANCLA a las vueltas del visor, que entonces dibuja en
   todos los refrescos, y toma un cuadro nuevo cada N vueltas exactas. Asi cada cuadro de la pelicula dura N refrescos,
   ni uno mas ni uno menos; solo cuando el reloj del video y el del monitor se han separado un refresco entero (cada
   varios minutos) un cuadro dura uno mas o uno menos.
   Se prueba solo con tools/prueba_paso.cpp */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace paso {

/* el ritmo de pelicula mas cercano al medido (el medido baila un 1 %): 23,976, 24 o 25; si no es ninguno, el medido */
inline double nominal(double fps) {
  if (fps >= 23.0 && fps < 24.5) return 23.976;   /* todo lo que cadencia.h da por pelicula (23 a 25,4) cae en uno de los dos */
  if (fps >= 24.5 && fps <= 25.4) return 25.0;
  return fps;
}
/* cuantos refrescos justos dura un cuadro de ese video en un monitor a `hz` (0 si no es un numero entero: 165 Hz con
   una pelicula da 6,88). Se prueba con 23,976 y con 24, que no se distinguen midiendo */
inline int refrescosPorCuadro(double fps, double hz) {
  if (!(fps > 1.0) || !(hz > 1.0)) return 0;
  const double n0 = nominal(fps);
  for (double f : {n0, n0 == 23.976 ? 24.0 : n0}) {
    const double r = hz / f;
    const int n = (int)std::lround(r);
    if (n >= 2 && std::fabs(r - n) < 0.0045 * n) return n;
  }
  return 0;
}
/* de los modos del monitor («3840x2160@119.88», con su indice) y el de ahora, el de la misma resolucion que deja un
   numero entero de refrescos por cuadro (el de mas hercios si hay varios). -1 si no hay ninguno. En *hz, sus hercios */
inline int modoParaPelicula(const std::vector<std::pair<int, std::string>> &modos, const std::string &ahora, double fps, double *hz = nullptr) {
  const size_t arroba = ahora.find('@');
  if (arroba == std::string::npos) return -1;
  const std::string res = ahora.substr(0, arroba + 1);
  int mejor = -1;
  double mejorHz = 0.0;
  for (const auto &m : modos) {
    if (m.second.rfind(res, 0) != 0) continue;
    const double h = std::atof(m.second.c_str() + res.size());
    if (refrescosPorCuadro(fps, h) > 0 && h > mejorHz) mejor = m.first, mejorHz = h;
  }
  if (hz) *hz = mejorHz;
  return mejor;
}

}  // namespace paso

struct PasoFijo {
  bool activo = false;
  double T = 0.0;          /* lo que dura un cuadro, afinado */
  double T0 = 0.0;         /* el de partida (cadencia.h): T no se aparta de el mas de un 2 % */
  double proximo = -1.0;   /* el proximo toque */
  bool debe = false;       /* paso un toque sin cuadro: el que llegue sale en el acto */
  bool hayNuevo = false;   /* ha llegado un cuadro que aun no se ha tomado */
  double ultimaLlegada = -1.0;
  double ultimaToma = -1.0;   /* cuando se tomo el ultimo cuadro */
  /* anclado a los refrescos del monitor */
  double refresco = 0.0;   /* lo que dura un refresco; 0 = el reloj va por libre */
  int N = 0;               /* refrescos por cuadro */
  double fase = 0.0;       /* lo que el toque se va apartando de medio cuadro tras la llegada (suavizado) */
  int resbalones = 0;      /* veces que un cuadro duro un refresco de mas o de menos para seguir al video */
  /* para el registro (medir antes de suponer): cuadros que llegaron con otro aun sin tomar (ese se pierde), toques sin
     cuadro, y lo mas tarde que la vuelta del visor atendio un toque */
  int pisados = 0, vacios = 0;
  double tardeMax = 0.0;

  void quitar() { *this = PasoFijo{}; }
  bool anclado() const { return activo && refresco > 0.0; }
  /* se pone en marcha (o se pone al dia) con el ritmo medido y los hercios del monitor */
  void poner(double ahora, double fps, double hz = 0.0) {
    if (!(fps > 1.0)) return;
    const int n = paso::refrescosPorCuadro(fps, hz);
    const double r = n > 0 ? 1.0 / hz : 0.0;
    const double t0 = n > 0 ? n * r : 1.0 / paso::nominal(fps);
    if (!activo || n != N || std::fabs(r - refresco) > 1e-9) {
      const bool hab = hayNuevo;
      *this = PasoFijo{};
      activo = true, T = T0 = t0, refresco = r, N = n, proximo = ahora + 0.5 * T, hayNuevo = hab;
    } else {
      T0 = t0;
      T = n > 0 ? t0 : std::max(0.98 * T0, std::min(1.02 * T0, T));
    }
  }
  /* ha llegado un cuadro nuevo de la captura (aun sin tomar) */
  void llegada(double ahora) {
    if (!activo) {
      hayNuevo = true;
      return;
    }
    if (hayNuevo) pisados++;
    hayNuevo = true;
    /* tras un paron (pausa, salto en el video) se empieza de nuevo: el toque, a medio cuadro de esta llegada */
    if (ultimaLlegada >= 0.0 && ahora - ultimaLlegada > 3.0 * T) proximo = ahora + 0.5 * T, debe = false, fase = 0.0;
    ultimaLlegada = ahora;
    /* lo que falta para el proximo toque tendria que ser medio cuadro */
    double falta = proximo + (refresco > 0.0 ? 0.5 * refresco : 0.0) - ahora;
    falta -= T * std::floor(falta / T);              /* a [0, T) */
    const double error = falta - 0.5 * T;            /* > 0: el toque queda demasiado lejos de la llegada */
    if (refresco > 0.0) {
      fase += 0.03 * (error - fase);                 /* anclado: se lleva la cuenta y se corrige por refrescos enteros */
    } else {
      proximo -= 0.06 * error;
      T = std::max(0.98 * T0, std::min(1.02 * T0, T - 0.003 * error));
    }
  }
  /* ¿se toma ahora el cuadro que haya? (una vez por vuelta del visor) */
  bool toca(double ahora) {
    if (!activo) return hayNuevo ? (hayNuevo = false, true) : false;
    bool toque = false;
    if (ahora >= proximo) {
      toque = true;
      tardeMax = std::max(tardeMax, ahora - proximo);
      if (refresco > 0.0) {
        /* la vuelta de ahora cae justo tras un refresco: el proximo toque, N refrescos despues (medio de margen) */
        proximo = ahora + N * refresco - 0.5 * refresco;
        /* (con holgura: las llegadas se ven a refrescos enteros, asi que la cuenta ronda +-medio refresco; a 0,6 iba y
           venia: MEDIDO en la prueba, 12 resbalones en 5 minutos donde tocaban 2) */
        if (fase > 0.8 * refresco) proximo -= refresco, fase -= refresco, resbalones++;
        else if (fase < -0.8 * refresco) proximo += refresco, fase += refresco, resbalones++;
      } else {
        proximo += T;
        if (proximo <= ahora) proximo = ahora + T - std::fmod(ahora - proximo, T);   /* venia muy atrasado: sin acumular toques */
      }
    }
    if (toque) {
      if (hayNuevo) return hayNuevo = false, debe = false, ultimaToma = ahora, true;
      /* nada que tomar. Si el cuadro en pantalla ya lleva casi el suyo, el que llegue sale en el acto; si se acaba de
         poner (uno tardon que salio en el acto), no: el siguiente espera a su toque. Sin esto, tras un tardon todos
         salian en el acto (cada toque se quedaba sin cuadro porque el anterior ya se lo habia llevado) */
      vacios++;
      if (ultimaToma < 0.0 || ahora - ultimaToma >= 0.75 * T) debe = true;
      return false;
    }
    if (debe && hayNuevo) return hayNuevo = false, debe = false, ultimaToma = ahora, true;
    return false;
  }
};
