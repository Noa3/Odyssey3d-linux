/* prueba_plataforma.cpp — lo que promete plataforma.h, con la implementacion de esta plataforma. Sirve igual para la de
   otra: es el contrato. No abre ninguna direccion (abrirDireccion es lanzarSuelto con el programa del sistema).
   g++ -std=c++17 -O1 -Isrc tools/prueba_plataforma.cpp src/linux/plataforma.cpp src/posix/plataforma.cpp -o /tmp/plataforma && /tmp/plataforma CARPETA */
#include "plataforma.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <thread>
#include <unistd.h>

static int fallos = 0;
#define MIRA(c, que)                                         \
  do {                                                       \
    const bool bien_ = (c);                                  \
    if (!bien_) ++fallos;                                    \
    std::printf("%s  %s\n", bien_ ? "bien " : "MAL  ", que); \
  } while (0)

int main(int argc, char **argv) {
  const std::string dir = argc > 1 ? argv[1] : ".";
  const std::string yo = plat::rutaEjecutable();
  MIRA(!yo.empty() && yo.find("plataforma") != std::string::npos, "el ejecutable sabe donde esta");
  MIRA(plat::procesoVivo((long)::getpid()) && plat::procesoVivo((long)::getpid(), "p_plat"), "este proceso esta vivo, y por su nombre");
  MIRA(!plat::procesoVivo((long)::getpid(), "otro-nombre") && !plat::procesoVivo(0) && !plat::procesoVivo(4194000), "ni con otro nombre, ni el 0, ni uno que no existe");
  const std::string marca = dir + "/lanzado.txt";
  std::remove(marca.c_str());
  MIRA(plat::lanzarSuelto({"sh", "-c", "sleep 0.3; echo suelto > '" + marca + "'"}), "lanzarSuelto vuelve enseguida");
  bool estaba = std::ifstream(marca).good();
  std::this_thread::sleep_for(std::chrono::milliseconds(900));
  std::string dicho;
  std::ifstream(marca) >> dicho;
  MIRA(!estaba && dicho == "suelto", "y el programa lanzado siguio por su cuenta");
  MIRA(!plat::lanzarSuelto({}), "sin programa no lanza nada");
  std::printf("%s\n", fallos ? "HAY FALLOS" : "todo bien");
  return fallos ? 1 : 0;
}
