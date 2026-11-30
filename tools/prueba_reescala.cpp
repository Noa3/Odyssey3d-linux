/* prueba_reescala.cpp — (v1.18) la medida del paso de un video estirado (src/reescala.h), sin tarjeta: de una imagen
   cruda (RGB de 8 bits, ANCHO x ALTO) saca los recortes como los traeria el visor y dice el paso que sale.

   compilacion y uso:
     g++ -O2 -std=c++17 -Isrc tools/prueba_reescala.cpp -o /tmp/prueba_reescala
     /tmp/prueba_reescala ANCHO ALTO imagen.rgb [PASO_ESPERADO]     (0 = sin estirar; con el, sale 1 si no coincide)
*/
#include "reescala.h"

#include <cstdio>
#include <cstring>

/* sin argumentos: la historia. Los votos se suman de medida en medida: un video de verdad da 0, 1 o 2 por medida */
static reescala::Votos votos(std::initializer_list<std::pair<double, int>> v, int sinRejilla = 0) {
  reescala::Votos r;
  r.porPaso.assign(v.begin(), v.end());
  r.sinRejilla = sinRejilla;
  return r;
}
static int pruebaHistoria() {
  reescala::Historia h;
  int fallos = 0;
  auto mira = [&](const char *que, double espera) {
    const bool bien = std::fabs(h.paso() - espera) < 1e-6;
    std::printf("%s %s: paso %.1f\n", bien ? "bien " : "FALLA", que, h.paso());
    if (!bien) fallos++;
  };
  mira("sin medidas", -1.0);
  h.apunta(votos({{3.0, 1}}));
  h.apunta(votos({}));
  mira("un voto suelto: todavia ninguno", -1.0);
  h.apunta(votos({{3.0, 1}}));
  h.apunta(votos({{3.0, 1}}));
  mira("tres votos en cuatro medidas (el registro de Rodolfo: un 720p suave)", 3.0);
  std::printf("%s estable con la ultima a favor\n", h.estable() ? "bien " : "FALLA"), fallos += h.estable() ? 0 : 1;
  h.apunta(votos({}));
  mira("una medida sin votos no cambia nada", 3.0);
  /* el reproductor pasa a 360p: los votos nuevos, de uno en uno o de dos en dos */
  h.apunta(votos({{6.0, 2}}));
  mira("dos votos a 360p: todavia no", 3.0);
  std::printf("%s deja de ser estable (el visor vuelve a medir cada segundo)\n", !h.estable() ? "bien " : "FALLA"), fallos += !h.estable() ? 0 : 1;
  h.apunta(votos({{6.0, 1}}));
  mira("tres en las dos ultimas medidas: el video paso a 360p", 6.0);
  /* votos repartidos (su registro: «9.00:2 6.00:3»): sin mayoria en esa medida, pero el recuento la tiene */
  h.nueva();
  h.apunta(votos({{9.0, 2}, {6.0, 3}}));
  mira("9.00:2 6.00:3: sin mayoria todavia", -1.0);
  h.apunta(votos({{6.0, 3}}));
  mira("y con 6.00:3 mas, 360p", 6.0);
  /* a la resolucion de la pantalla: los nitidos no caben en ninguna */
  h.apunta(votos({}, 5));
  h.apunta(votos({}, 6));
  mira("dos medidas con los nitidos sin rejilla: sin estirar", 0.0);
  /* 854 y 853,33 de ancho: dos pasos casi iguales son el mismo */
  h.nueva();
  h.apunta(votos({{4.5, 2}, {4.4965, 2}}));
  std::printf("%s 4.50:2 y 4.4965:2 cuentan juntos: paso %.4f\n", h.paso() > 4.4 ? "bien " : "FALLA", h.paso()), fallos += h.paso() > 4.4 ? 0 : 1;
  std::printf(fallos ? "%d FALLOS\n" : "todo bien\n", fallos);
  return fallos ? 1 : 0;
}

int main(int argc, char **argv) {
  if (argc == 1) return pruebaHistoria();
  if (argc < 4) {
    std::fprintf(stderr, "uso: prueba_reescala ANCHO ALTO imagen.rgb [PASO_ESPERADO]\n");
    return 2;
  }
  const int w = std::atoi(argv[1]), h = std::atoi(argv[2]);
  std::vector<uint8_t> rgb((size_t)w * h * 3);
  FILE *f = std::fopen(argv[3], "rb");
  if (!f || std::fread(rgb.data(), 1, rgb.size(), f) != rgb.size()) {
    std::fprintf(stderr, "no se pudo leer %s (%dx%d)\n", argv[3], w, h);
    return 2;
  }
  std::fclose(f);
  reescala::Historia hist;
  std::string dicho;
  for (int vuelta = 0; vuelta < 6; vuelta++) {
    int x0[reescala::kRecortes], y0[reescala::kRecortes];
    reescala::sitios(w, h, vuelta, x0, y0);
    std::vector<uint8_t> rec((size_t)reescala::kRecortes * reescala::kLado * reescala::kLado * 4);
    for (int k = 0; k < reescala::kRecortes; k++)
      for (int y = 0; y < reescala::kLado; y++)
        for (int x = 0; x < reescala::kLado; x++) {
          const uint8_t *s = &rgb[((size_t)(y0[k] + y) * w + (size_t)(x0[k] + x)) * 3];
          uint8_t *d = &rec[((size_t)k * reescala::kLado * reescala::kLado + (size_t)y * reescala::kLado + (size_t)x) * 4];
          d[0] = s[0], d[1] = s[1], d[2] = s[2], d[3] = 255;
        }
    hist.apunta(reescala::votar(rec.data(), x0, y0, w, h, &dicho));
    if (vuelta == 0) std::printf("    %s\n", dicho.c_str());
  }
  const double paso = hist.paso();
  std::printf("  paso %.3f (%s)", paso, paso > 0.0 ? (std::to_string(reescala::altoDePaso(w, h, paso)) + "p").c_str() : paso == 0.0 ? "sin estirar" : "no se sabe");
  if (argc > 4) {
    const double espera = std::atof(argv[4]);
    const bool bien = std::fabs(paso - espera) < 0.02;
    std::printf(" · %s\n", bien ? "bien" : "FALLA");
    return bien ? 0 : 1;
  }
  std::printf("\n");
  return 0;
}
