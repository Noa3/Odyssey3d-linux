#pragma once
/* haz.h — (v1.18) ShaderBeam en el visor 3D: el «Blur Busters CRT Beam Simulator» a cada refresco del panel.
   Rodolfo, señalando https://github.com/mausimus/ShaderBeam: «create this one too».

   ShaderBeam (mausimus, MIT) es un programa de Windows que captura el escritorio y lo vuelve a pintar a pantalla completa
   a cada refresco del monitor con el simulador del haz de un CRT de Mark Rejhon (Blur Busters) y Timothy Lottes (MIT
   2024), o con un BFI simple (un refresco con imagen y los demas en negro). Un panel LCD u OLED deja cada cuadro quieto
   todo su tiempo (muestra y retencion) y el ojo, que sigue lo que se mueve, lo ve corrido: a 60 cuadros, 16,7 ms de
   estela. El simulador enciende en cada refresco solo la franja por donde pasaria el haz y reparte lo que no cabe (los
   pixeles claros) en los refrescos siguientes: mucha menos estela, a cambio de brillo.

   No es un efecto de ReShade: los efectos corren una vez por cuadro del juego y esto tiene que correr una vez por
   refresco del panel (2,75 refrescos por cuadro con un juego a 60 en el G90XF a 165 Hz). Por eso va en la trama
   (shaders/weave.frag, haz()), que el visor ya presenta al ritmo del panel (FIFO), y no en la cadena de efectos.
   Del ShaderBeam se trae: los dos modos, la ganancia contra el desenfoque, la gamma, la direccion del barrido, el desliz
   contra la retencion de los LCD (solo cuando los refrescos por cuadro son un entero par, como hace su «Auto") y el
   cambio de cuadro solo al empezar cada refresco del CRT (su NewInputRequired). Su modo «frame-ahead»: los tres cuadros
   que lee el sombreador son el mismo, el ultimo. No se trae su captura (aqui la imagen ya esta en el visor), ni la
   camara lenta, ni el banco de pruebas, ni el uso de una segunda tarjeta.

   Los ajustes van con los de los efectos (efectos.h: all.conf o el del juego), con estas claves:
     shaderbeam = si|no   shaderbeam.modo = crt|bfi   shaderbeam.hz = 60   shaderbeam.ganancia = 0.5
     shaderbeam.gamma = 2.2   shaderbeam.barrido = 1 (0 ninguno, 1 arriba→abajo, 2 abajo→arriba, 3 izq→der, 4 der→izq) */
#include <cmath>
#include <cstdint>

namespace haz {

enum Modo { Apagado = 0, Crt = 1, BfiSimple = 2 };

struct Ajustes {
  bool puesto = false;      /* su pastilla en la pestana Efectos */
  int modo = Crt;           /* Crt o BfiSimple */
  float hz = 60.0f;         /* los Hz del CRT que se simula: los cuadros por segundo del juego */
  float ganancia = 0.5f;    /* «Gain vs Blur» de ShaderBeam: 1 = el brillo de siempre (los claros sin menos estela) */
  float gamma = 2.2f;       /* la del panel: si no cuadra, salen franjas horizontales que se mueven */
  int barrido = 1;          /* de arriba abajo */
  bool depura = false;      /* la vista de depuracion (abajo): `shaderbeam.depura = si` */
  bool operator==(const Ajustes &o) const {
    return puesto == o.puesto && modo == o.modo && hz == o.hz && ganancia == o.ganancia && gamma == o.gamma &&
           barrido == o.barrido && depura == o.depura;
  }
  bool operator!=(const Ajustes &o) const { return !(*this == o); }
};

/* los topes de los deslizadores y de lo que se lee del archivo. (v1.25) Los Hz del CRT ya no paran en 120 (Rodolfo:
   «eleva los frames maximos del beam a los del monitor que lo corra, porque asi no funciona bien»: con el video a 96
   cuadros por la generacion de cuadros, o un juego a mas de 120, el CRT no podia ir a los cuadros que llegan y cada uno
   se encendia a destiempo). El archivo admite hasta kHzMax y el deslizador llega a los Hz del monitor (hzTope) */
constexpr float kHzMin = 30.0f, kHzMax = 500.0f, kGananciaMin = 0.1f, kGananciaMax = 1.0f, kGammaMin = 1.5f, kGammaMax = 3.0f;
inline float topar(float v, float a, float b) { return std::isfinite(v) ? (v < a ? a : (v > b ? b : v)) : a; }
/* hasta donde llega el deslizador de los Hz del CRT: los Hz del monitor que corre el visor (120 si no se saben) */
inline float hzTope(double hzPanel) {
  if (!(hzPanel >= 50.0)) return 120.0f;
  return topar((float)std::floor(hzPanel + 0.5), 60.0f, kHzMax);
}

/* refrescos del panel por cada refresco del CRT (el FRAMES_PER_HZ del sombreador; no hace falta que sea entero). En un LCD
   (el G90XF lo es) con un numero entero PAR, el encendido coincide siempre con la misma polaridad de la inversion del
   panel y deja la imagen marcada: ShaderBeam le suma 0,001 («LCD Anti-retention», Auto) y el patron se va corriendo
   despacio. Con 165/60 = 2,75 no hace falta; con 82,5 Hz (2 refrescos) si */
inline float refrescosPorCrt(double hzPanel, double hzCrt) {
  if (!(hzPanel > 0.0) || !(hzCrt > 0.0)) return 1.0f;
  double n = hzPanel / hzCrt;
  if (n < 1.0) n = 1.0;
  const double r = std::floor(n + 0.5);
  if (std::fabs(n - r) < 1e-4 && ((long long)r % 2) == 0) n = r + 0.001;
  return (float)n;
}

/* (v1.25) Los refrescos por cuadro de cada modo. El haz del CRT vale con cualquier numero (reparte la luz). El BFI
   simple no: es un refresco encendido y los demas en negro, y con un numero que no sea entero la cuenta se escapa
   (MEDIDO en el registro del 29-nov: a 84 Hz sobre 165, 1,964 refrescos por cuadro, salen dos encendidos seguidos cada
   55 refrescos, un destello tres veces por segundo; a 120 Hz, 1,375, la cadencia es encendido-negro-encendido-encendido
   y parpadea a 45 Hz). Asi que el BFI va siempre al divisor entero mas cercano de los Hz del panel, de 2 para arriba:
   a 165 Hz, 82,5 (1 de cada 2), 55 (1 de cada 3), 41,25... */
inline float refrescosDe(int modo, double hzPanel, double hzCrt) {
  if (modo != BfiSimple) return refrescosPorCrt(hzPanel, hzCrt);
  if (!(hzPanel > 0.0) || !(hzCrt > 0.0)) return 2.0f;
  double r = std::floor(hzPanel / hzCrt + 0.5);
  if (r < 2.0) r = 2.0;
  return refrescosPorCrt(hzPanel, hzPanel / r);
}
/* los Hz a los que va de verdad (los del panel entre sus refrescos por cuadro): en el BFI no son los del deslizador */
inline double hzReales(double hzPanel, float n) { return n > 0.0f && hzPanel > 0.0 ? hzPanel / (double)n : 0.0; }

/* lo que el sombreador necesita para el refresco numero `k` del panel (contados desde que se encendio), como lo calcula
   ShaderBeam en CRTBeamSimulatorShader::Render: en dobles, porque con floats fmod y floor fallan en algun cuadro suelto
   (su nota: «frame 3910») */
struct Fase {
  float raster = 0.0f;      /* donde va el haz, de 0 (arriba) a 1 */
  double ciclo = 0.0;       /* el refresco del CRT en que va (crtHzCounter) */
  bool cicloNuevo = true;   /* este refresco empieza uno del CRT: es cuando se toma el cuadro nuevo del juego */
};
inline Fase fase(uint64_t k, float n) {
  Fase f;
  const double N = n > 0.0f ? (double)n : 1.0;
  const double x = (double)k;
  f.raster = (float)(std::fmod(x, N) / N);
  f.ciclo = std::floor(x / N);
  f.cicloNuevo = k == 0 || std::floor((x - 1.0) / N) != f.ciclo;
  return f;
}

/* La vista de depuracion (Rodolfo: «crea un modo de vista de depuracion de shaderbeam en su seccion, que haga mas claro si
   funciona o no, en todos los modos»). Con ella puesta el sombreador parte la pantalla por una raya: a su izquierda sin
   el haz y a su derecha con el, y por las dos pasa una banda de barras blancas que avanzan un paso por refresco del CRT
   (lo mismo que un juego a esos cuadros): seguidas con la vista, a la izquierda se ven corridas y a la derecha finas. Y
   la interfaz pone un cuadro con las cuentas y un veredicto, que es esto */
constexpr double kPasoBarras = 0.004;   /* lo que avanzan las barras por refresco del CRT, en anchos de pantalla (15 px en 3840) */
inline float corrimientoBarras(double ciclo) { return (float)(ciclo * kPasoBarras - std::floor(ciclo * kPasoBarras)); }

/* (v1.25) Rodolfo: «la vista de depuracion en shaderbeam se ve mal». Entre otras cosas el veredicto decia «No funciona»
   con menos de dos refrescos por cuadro, y eso no es verdad con el haz del CRT: de 1 a 2 quita estela, menos (cada punto
   sigue encendido como poco un refresco entero del panel, 1/n del cuadro). Ahora eso es «a medias», y solo con el CRT a
   los Hz del panel (un refresco por cuadro) no hace nada. Y se cuentan los refrescos perdidos de verdad (los cuadros del
   visor que tardan mas de un refresco y medio): con uno o dos por segundo la media de pintados no baja del 93 % y el
   veredicto decia «Funciona» mientras se veian los destellos */
enum Veredicto {
  Bien = 0,
  SinEfecto = 1,         /* un refresco del panel por cada uno del CRT: no hay refresco que dejar a oscuras */
  VisorLento = 2,        /* el visor no pinta todos los refrescos del panel: el haz se salta franjas y parpadea */
  FuenteDistinta = 3,    /* funciona, pero los cuadros que llegan no son los Hz del CRT */
  Parcial = 4,           /* entre uno y dos refrescos por cuadro: quita estela, pero menos que con dos o mas */
  PierdeRefrescos = 5,   /* se pierden refrescos sueltos (el compositor o el visor): cada uno es un destello */
};
/* `n`: refrescos del panel por refresco del CRT · `pintados`: los que el visor presento por segundo (0 = aun no se sabe) ·
   `hzCrt`: los Hz a los que va de verdad (hzReales) · `fuente`: los cuadros nuevos por segundo que llegan (0 = no se
   sabe) · `perdidos`: refrescos perdidos por segundo (los cuadros de mas de refresco y medio) */
inline Veredicto veredicto(float n, double hzPanel, double pintados, double hzCrt, double fuente, double perdidos = 0.0) {
  if (n < 1.05f) return SinEfecto;
  if (hzPanel > 0.0 && pintados > 0.0 && pintados < 0.93 * hzPanel) return VisorLento;
  if (perdidos >= 1.5) return PierdeRefrescos;
  if (n < 1.9f) return Parcial;
  if (hzCrt > 0.0 && fuente > 5.0 && (fuente < 0.88 * hzCrt || fuente > 1.12 * hzCrt)) return FuenteDistinta;
  return Bien;
}
/* lo menos que dura encendido un punto, en partes del cuadro del CRT: un refresco del panel (la estela que queda, frente
   a la de siempre, que es el cuadro entero) */
inline double estelaMinima(float n) { return n > 1.0f ? 1.0 / (double)n : 1.0; }

/* (v1.25) donde va la vista de depuracion: la raya (a su izquierda sin el haz, a su derecha con el) y la banda de las
   barras de prueba, en partes de la pantalla. La raya se arrastra desde el panel; sin el, a media pantalla */
struct Zona {
  float x = 0.0f, y = 0.0f, w = 1.0f, h = 1.0f;   /* el hueco que deja el panel (la pantalla entera sin el) */
  float raya = 0.5f;                               /* de 0 a 1 en la pantalla */
  bool operator==(const Zona &o) const { return x == o.x && y == o.y && w == o.w && h == o.h && raya == o.raya; }
  bool operator!=(const Zona &o) const { return !(*this == o); }
  /* la banda de las barras: fina, para que tape poco de la imagen; debajo de ella, abajo a la izquierda, va el cuadro */
  float bandaY0() const { return y + h * 0.60f; }
  float bandaY1() const { return y + h * 0.655f; }
};

}  // namespace haz
