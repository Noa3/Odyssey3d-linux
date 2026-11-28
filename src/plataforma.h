/* plataforma.h — (v1.18) lo que se le pide al sistema operativo, detras de una interfaz.
   Rodolfo: «ve la viabilidad de portar a windows», «Sí, prepáralo». Es el primer paso: que el codigo comun deje de llamar
   al sistema por su cuenta. Aqui van las primitivas sueltas (procesos, direcciones, el propio ejecutable); las piezas
   grandes ya tenian su interfaz en src/ (wm.h, capture.h, overlay.h, atajos.h, notify.h, bandeja.h, mpris.h, camera.h,
   lens.h, scaler.h, ircam.h) y su implementacion de Linux esta en src/linux. La de aqui: src/linux/plataforma.cpp y,
   lo que es POSIX y sirve igual en macOS (lanzarSuelto), src/posix/plataforma.cpp.
   Lo que aun llama al sistema desde el codigo comun esta contado en docs/PORT-WINDOWS.md (y lo de macOS, en
   docs/PORT-MAC.md): se ira pasando por aqui. */
#pragma once

#include <string>
#include <vector>

namespace plat {

/* la ruta del ejecutable que corre (vacia si no se sabe) */
std::string rutaEjecutable();

/* Lanza un programa que vive por su cuenta: no es hijo nuestro (no hay que recogerlo), sobrevive a quien lo lanza y no
   hereda ni la entrada ni la salida. `argv[0]` se busca en el PATH. Devuelve si se pudo lanzar el intermediario (no si
   el programa existe) */
bool lanzarSuelto(const std::vector<std::string> &argv);

/* Abre una direccion (o un fichero) con lo que tenga puesto el usuario: el navegador, el gestor de ficheros */
bool abrirDireccion(const std::string &url);

/* Ese proceso sigue vivo y su nombre empieza por `prefijo` (vacio: cualquier nombre) */
bool procesoVivo(long pid, const std::string &prefijo = std::string());

}  // namespace plat
