/* lens_puerto.cpp (Linux) — dar con el puerto serie de la placa de la lente: ver lens.h.
   (v1.18) Lo demas de la lente (abrir el puerto y su protocolo) es POSIX y esta en src/posix/lens.cpp */
#include "lens.h"
#include "util.h"

#include <filesystem>

namespace fs = std::filesystem;

static const uint16_t FPC_VID = 0x354B;
static const uint16_t FPC_PID = 0x0116;

std::string Lens::findPort() {
  std::error_code ec;
  fs::path base("/sys/class/tty");
  if (!fs::is_directory(base, ec)) return {};
  for (const auto &e : fs::directory_iterator(base, ec)) {
    std::string name = e.path().filename().string();
    if (name.rfind("ttyACM", 0) != 0) continue;
    std::error_code ec2;
    fs::path dev = fs::canonical(e.path() / "device", ec2);
    for (int depth = 0; depth < 8 && dev != fs::path("/"); depth++, dev = dev.parent_path()) {
      std::string vid, pid;
      if (!readSmallFile((dev / "idVendor").string(), vid) || !readSmallFile((dev / "idProduct").string(), pid))
        continue;
      if (strLower(strTrim(vid)) == usbIdToHex(FPC_VID) && strLower(strTrim(pid)) == usbIdToHex(FPC_PID))
        return "/dev/" + name;
    }
  }
  return {};
}
