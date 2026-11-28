/* shaderhub.h — (v1.18) el modo rendimiento de ShaderHub: sin profundidad.
   Rodolfo: «la profundidad gasta mucho rendimiento en el modo no 3d?, si lo hace considera un modo rendimiento en
   shaderhub sin elka».
   MEDIDO el 28-nov con Cyberpunk a 3840x2160 en ShaderHub (tools de la sesion: tres tandas de 22 s por fase):
     - sin ningun efecto que la lea, la red de profundidad no corria, pero se cargaba igual al arrancar: unos 650 MB de
       memoria de su tarjeta y 0,7 s del arranque;
     - con MXAO (lee la profundidad): un mapa cada 3 cuadros, un tercio de nucleo mas en el visor y la red ocupando su
       tarjeta (del 9 al 16 % de una RTX 5080; en la del juego, se lo quita al juego);
     - y un fallo: al quitar el efecto la red seguia corriendo hasta cerrar la sesion (efectos_vk.h, conProfundidad).
   Lo que queda:
     - en ShaderHub la red ya no se carga al arrancar: se carga la primera vez que un efecto puesto lee la profundidad;
     - `shaderhub_rendimiento = si` en serve.conf (el interruptor de Ajustes y el boton «Rendimiento» de la pastilla de
       ShaderHub): los efectos que leen la profundidad no corren y la red ni se carga ni corre.
   Se lee aqui, sin mas dependencias, porque lo miran el visor y el panel. tools/prueba_shaderhub.cpp */
#pragma once

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace shaderhub {

/* lo que dice el texto de un serve.conf: la ultima linea `shaderhub_rendimiento = ...` manda; sin ella, no */
inline bool rendimientoEn(const std::string &texto) {
  std::istringstream f(texto);
  std::string l;
  bool si = false;
  static const std::string clave = "shaderhub_rendimiento";
  while (std::getline(f, l)) {
    const size_t a = l.find_first_not_of(" \t");
    if (a == std::string::npos || l.compare(a, clave.size(), clave) != 0) continue;
    size_t ig = l.find_first_not_of(" \t", a + clave.size());
    if (ig == std::string::npos || l[ig] != '=') continue;   /* otra clave que empieza igual */
    std::string v = l.substr(ig + 1);
    v = v.substr(0, v.find('#'));
    for (char &c : v) c = (char)std::tolower((unsigned char)c);
    si = v.find("si") != std::string::npos || v.find('1') != std::string::npos || v.find("on") != std::string::npos;
  }
  return si;
}

/* el modo rendimiento esta puesto. ODYSSEYVK_SHADERHUB_RENDIMIENTO=1|0 lo fija para las pruebas */
inline bool rendimiento() {
  if (const char *e = std::getenv("ODYSSEYVK_SHADERHUB_RENDIMIENTO")) return e[0] == '1';
  const char *x = std::getenv("XDG_CONFIG_HOME"), *h = std::getenv("HOME");
  const std::string ruta = (x && *x ? std::string(x) : std::string(h ? h : "") + "/.config") + "/odysseyvk/serve.conf";
  std::ifstream f(ruta);
  std::stringstream t;
  t << f.rdbuf();
  return rendimientoEn(t.str());
}

}  // namespace shaderhub
