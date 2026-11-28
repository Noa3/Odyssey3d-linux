/* plataforma.cpp (Linux) — ver plataforma.h */
#include "plataforma.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

namespace plat {

std::string rutaEjecutable() {
  char b[4096];
  const ssize_t n = ::readlink("/proc/self/exe", b, sizeof b - 1);
  return n > 0 ? std::string(b, (size_t)n) : std::string();
}

/* doble fork con setsid: el nieto queda huerfano (lo recoge init) y en su propia sesion; el hijo intermedio se recoge
   aqui mismo, asi no quedan zombis */
bool lanzarSuelto(const std::vector<std::string> &argv) {
  if (argv.empty()) return false;
  const pid_t pid = ::fork();
  if (pid < 0) return false;
  if (pid == 0) {
    ::setsid();
    if (::fork() != 0) ::_exit(0);
    const int nulo = ::open("/dev/null", O_RDWR);
    if (nulo >= 0) {
      ::dup2(nulo, 0);
      ::dup2(nulo, 1);
      ::dup2(nulo, 2);
    }
    std::vector<char *> a;
    for (const std::string &s : argv) a.push_back(const_cast<char *>(s.c_str()));
    a.push_back(nullptr);
    ::execvp(a[0], a.data());
    ::_exit(127);
  }
  int st = 0;
  ::waitpid(pid, &st, 0);
  return true;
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
