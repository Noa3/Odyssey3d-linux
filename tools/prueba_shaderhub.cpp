/* prueba_shaderhub.cpp — shaderhub.h: lo que dice un serve.conf del modo rendimiento de ShaderHub.
   g++ -std=c++17 -O1 -Isrc tools/prueba_shaderhub.cpp -o /tmp/shaderhub && /tmp/shaderhub */
#include "shaderhub.h"

#include <cstdio>

static int fallos = 0;
#define MIRA(c, que)                                         \
  do {                                                       \
    const bool bien_ = (c);                                  \
    if (!bien_) ++fallos;                                    \
    std::printf("%s  %s\n", bien_ ? "bien " : "MAL  ", que); \
  } while (0)

int main() {
  using shaderhub::rendimientoEn;
  MIRA(!rendimientoEn("") && !rendimientoEn("modo = ask\nsin_3d = si\n"), "sin la clave, no");
  MIRA(rendimientoEn("shaderhub_rendimiento = si\n") && rendimientoEn("  shaderhub_rendimiento=SI  # sin profundidad\n") &&
           rendimientoEn("shaderhub_rendimiento = 1") && rendimientoEn("shaderhub_rendimiento = on"),
       "si, 1 y on lo ponen, con espacios, mayusculas y comentario");
  MIRA(!rendimientoEn("shaderhub_rendimiento = no\n") && !rendimientoEn("shaderhub_rendimiento = no  # antes: si\n"),
       "no lo quita, y lo que diga el comentario no cuenta");
  MIRA(!rendimientoEn("shaderhub_rendimiento = si\nshaderhub_rendimiento = no\n") &&
           rendimientoEn("shaderhub_rendimiento = no\nmodo = ask\nshaderhub_rendimiento = si\n"),
       "manda la ultima linea");
  MIRA(!rendimientoEn("# shaderhub_rendimiento = si\n") && !rendimientoEn("shaderhub = si\n") &&
           !rendimientoEn("shaderhub_rendimiento_otra = si\n"),
       "ni comentada, ni la clave shaderhub, ni otra que empiece igual");
  ::setenv("ODYSSEYVK_SHADERHUB_RENDIMIENTO", "1", 1);
  const bool forzado = shaderhub::rendimiento();
  ::setenv("ODYSSEYVK_SHADERHUB_RENDIMIENTO", "0", 1);
  MIRA(forzado && !shaderhub::rendimiento(), "la variable de las pruebas manda sobre el archivo");
  std::printf("%s\n", fallos ? "HAY FALLOS" : "todo bien");
  return fallos ? 1 : 0;
}
