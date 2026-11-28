/* plataforma.cpp (Linux) — ver plataforma.h. lanzarSuelto es POSIX: src/posix/plataforma.cpp */
#include "plataforma.h"

#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace plat {

std::string rutaEjecutable() {
  char b[4096];
  const ssize_t n = ::readlink("/proc/self/exe", b, sizeof b - 1);
  return n > 0 ? std::string(b, (size_t)n) : std::string();
}

bool abrirDireccion(const std::string &url) { return lanzarSuelto({"xdg-open", url}); }

bool procesoVivo(long pid, const std::string &prefijo) {
  if (pid <= 1) return false;
  char comm[64] = {0};
  FILE *c = std::fopen(("/proc/" + std::to_string(pid) + "/comm").c_str(), "re");
  if (!c) return false;
  if (!std::fgets(comm, sizeof comm, c)) comm[0] = 0;
  std::fclose(c);
  return prefijo.empty() ? comm[0] != 0 : std::strncmp(comm, prefijo.c_str(), prefijo.size()) == 0;
}

}  // namespace plat
