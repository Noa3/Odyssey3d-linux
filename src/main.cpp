/* odysseyvk — glasses-free 3D viewer/player for the Samsung Odyssey 3D (G90XF) on Wayland. Hardware control side:
   lenticular lens, MediaTek scaler, IR illuminator and the panel's mode. */
#include "plataforma.h"
#include "trackfeed.h"
#include "ircam.h"
#include "lens.h"
#include "calib.h"
#include "camera.h"
#include "track.h"
#include "atajos.h"
#include "bususuario.h"
#include "gamepad.h"   /* (1.98) the controller's central button opens the hub with no session */
#include "desk_mouse.h"   /* (2.0) and on the desktop it is the mouse */
#include "virtual_input.h"
#include "pad_keyboard_hud.h"   /* (2.0) the on-screen keyboard, for ctl hud */
#include "pad_profiles.h"
#include "pad_guide.h"
#include "cursor_theme.h"       /* (2.0) the hub's cursor on the desktop, with the controller */
#include <condition_variable>
#include <mutex>
#include "idle.h"
#include "teclado.h"
#include <linux/input-event-codes.h>
#include <atomic>
#include <thread>
#include "priority_choice.h"
#include "relief_presets.h"
#include "attract.h"
#include "rendimiento.h"
#include "panel.h"
#include "mpris.h"
#include "ajuste.h"
#include "lens_tuning.h"
#include "barra.h"
#include "preferencias.h"
#include "json_mini.h"
#include "integraciones.h"
#include "close_and_apply.h"   /* (3.0.4) «Cerrar y aplicar» */
#include "stores.h"   /* (1.98) `spatialhub stores` */
#include "accounts.h"
#include "fg_memory.h"
#include "weft_migration.h"
#include "game_copies.h"
#include "report_capture.h"   /* (3.0.14) the game capture of a bug report */
#include "anticheat.h"
#include "crash_report.h"     /* (3.0.56) Smoke when a game dies: what killed it, and a report the user files */
#include "../capa/feature_guard.h"   /* (3.0.24) Smoke: its per-game memory */
#include "../capa/process_role.h"   /* (3.1.2) the game's executable, for the layer and Neural Forge's */
#include "mako.h"   /* (v1.18) `spatialhub mako`: MAKO FG */
#include "mako_offer.h"   /* (1.98) its offer, in `ctl hud` */
#include "efectos.h"   /* (v1.18) `spatialhub effects`: the ReShade effects */
#include "neural_forge_app.h"   /* (2.7.0) Neural Forge's app, opened in the background for a game */
#include "neural_model.h"   /* (2.6.19) `spatialhub neural status`: the model the user extracted */
#include "neural_plugin_ctl.h"   /* (2.6.31) SpatialHub's own neural rendering inside the game: its plugin and settings */
#include "neural_switch.h"       /* (2.7.2) both renderers in a game, and which one acts */
#include "efectos_vk.h"
#include "bandeja.h"
#include "ddc.h"
#include "frenojuego.h"
#include "handover.h"
#include "aspect.h"
#include "depth_memory.h"
#include "oem.h"
#include "capasajenas.h"
#include "versiones.h"   /* (v1.18) going back to an earlier version */
#include "hdr_eyes.h"
#include "pantallas.h"   /* (v1.18) the connected screens */
#include "headshare.h"    /* (2.7.9) the head for the foveated neural rendering (headstream --share) */
#include "headrecord.h"   /* (3.1.2) spatialhub headrecord */
#include "headlook.h"
#include "head_calibration.h"   /* (3.0.44) the user's calibration of where the head points */
#include "neural_fovea.h"
#include "face_watch.h"         /* (2.7.9) «Caras con detalle»: the viewer looks for faces */
#include "entorno.h"     /* (v1.18) what this desktop offers and what works on it */
#include "wallpaper.h"   /* (v1.96) */
#include "lockscreen.h"
#include "screensavers.h"   /* (2.0) KDE's lock and screen given back when uninstalling */
#include "kde_corners.h"     /* (2.2) and its screen corners */
#include "saver.h"       /* (1.98) the screen savers */
#include "pantallas.h"
#include "service.h"     /* (v1.95) the service under any init system */
#include "shaderhub.h"   /* (v1.18) ShaderHub's performance mode */
#include "marca.h"       /* (v1.18) SpatialHub and ShaderHub */
#include "idioma.h"
#include "wm.h"
#ifdef HAVE_WAYLAND_WM
#include "overlay.h"
#include "desktop_beam.h"
#endif
#include "capture.h"
#include "glimport.h"
#include "vkdev.h"
#include "vkprobe.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "notify.h"
#include "shortcut_toggles.h"   /* (2.7.5) the Efectos and neural rendering shortcuts on the Full 3D desktop */
#include "scaler.h"
#include "session.h"
#include "panel_handoff.h"
#include "testsrc.h"
#include "vkui.h"
#include "config_dir.h"
#include "panel_layout.h"
#include "panel_window.h"
#include "desk3d.h"
#include "option_conflicts_state.h"   /* (3.0.6) options that break each other */
#include "desk_session.h"
#include "video_profile.h"
#include "full3d_kde.h"
#include "saver.h"
#include "util.h"
#include "video_regions.h"
#include "panel_ajustes.h"
#include "viewer.h"
#include "depth.h"
#include "depth_preview.h"
#include "weave.h"

#include <GLFW/glfw3.h>

#include <poll.h>

#include <csignal>
#include <cctype>
#include <deque>
#include <functional>
#include <map>
#include <set>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/eventfd.h>
#ifdef __linux__
#include <sys/prctl.h>
#endif
#include <sys/wait.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <sys/utsname.h>
#include <unistd.h>
#include <vector>

#include "dlss_import.h"        /* (2.8.0) */
#include "plugin_actions.h"     /* (2.8.0) */
#include "plugin_catalog.h"     /* (2.8.0) */
#include "plugin_updates.h"     /* (3.0.2) */
#include "service_children.h"   /* (2.8.0) */
#include "play_claim.h"         /* (2.8.5) */

static const char *rotW(int r) {
  const char *w = Panel::rotationWord(r);
  return w ? w : "desconocida";
}

static constexpr char kUsage[] = R"help(SpatialHub · glasses-free 3D on the Samsung Odyssey 3D (G90XF) under Wayland

Usage: spatialhub COMMAND [OPTIONS]

  settings [--games]             Open or close the hub
  play [--sbs|--tb] FILE          Play a video in mpv; the service shows it in 3D
  displays                        List connected displays and their capabilities
  doctor                          Check the lens, scaler, IR camera, output and permissions
  environment                     Show supported desktop integration
  integrations [list|write|detect] Inspect or write the Steam launch options (close Steam before writing)
  stores [list|write|refresh]      Inspect or update launcher integration and refresh games and covers
  effects [list|sources|download ID|remove ID|clean]
                                  Manage the effects library
  service [status|enable|start]   Manage the desktop watcher
  update                          Install the latest version for this distribution
  rollback [N]                   List saved versions or restore version N
  uninstall                       Remove the program and keep user settings
  mako [status|install-layer|install|remove|uninstall]
                                  Manage MAKO FG (MAKO Renderer's frame generation) and LSFG
                                  (Lossless Scaling Frame Generation) through MAKO; uninstall
                                  removes MAKO itself. Weft (SpatialHub's own frame generation)
                                  is built in and is every game's default ("Automatic")
  plugin [list|enable ID|disable ID|remove ID [--settings]|essentials|path]
                                  List and manage plugins and the models a new user needs
  smoke [list|on APPID [FEATURE]|keep APPID [FEATURE]]
                                  List what Smoke reduced or switched off in a game because
                                  it slowed it, hand it back, or keep it whole in that game
  crash [list|show ID|report ID|dismiss ID]
                                  The games Smoke saw die: why, and a GitHub report to review

Display and viewer diagnostics:

  test [--windowed]               Open a calibration pattern with the viewer controls
  screentest [bars|zones|phase|colours|black|hdr|letters|eye] [left|right]
                                  Show a lens calibration pattern
  headrecord [--seconds 30] [--eyes] [--phase TAG]
                                  Ask the running head tracker to log every frame (pose, angles, why
                                  not, landmarks) to ~/.local/state/odysseyvk/headrecord.jsonl; --eyes
                                  also keeps each camera frame and its eye strip (pictures of your face)
  weave                           Write a PNG of the calculated weave
  attrs                           Report the calculated weave attributes
  text-detect PPM                 Inspect the text detection mask
  player-bar-detect PNG...        Find player bar rows in split video
  capture3d [--uuid ID]           Convert a captured fullscreen window
  serve [--dry]                  Watch fullscreen windows

  ctl lens [info|auth|on|off|state] [--port /dev/ttyACM0]
  ctl scaler [on|off] [--dev /dev/sg1]
  ctl ir [on|off] [--dev /dev/video2]
  ctl edgesync [on|off|status] [--dev /dev/i2c-N] [--no-save]
  ctl calib [--out DIR]            Read the monitor's camera calibration
  ctl camera [--dev N] [--size 1280x480] [--format MJPG]
  ctl camera-preview [--dev /dev/videoN] [--fps 8] [--seconds 25]
  ctl track [--seconds 20] [--dump FILE] [--photo IMAGE|--synthetic]
  ctl panel [status|apply|restore] [--output DP-4] [--hz 120] [--dry]
  ctl windows [--watch]            List or watch desktop windows
  ctl window ACTION [--uuid ID]    Inspect or control a window
  ctl show-viewer                  Bring the viewer forward
  ctl moveto OUTPUT                Move the running game to an output
  ctl outputs                      List output positions and sizes
  ctl stacking                     List windows in stacking order
  ctl capture [--uuid ID] [--out FILE] [--seconds N]
  ctl capture-gl [--uuid ID] [--out FILE] [--seconds N]
  ctl vkprobe [--gpu N] [--gpu-only] [--verbose] [--uuid ID] [--out FILE]
  ctl notify [--wait N]
  ctl capture-rate [--uuid ID] [--seconds N]
  ctl video [status|pause|play|toggle]
  ctl overlay [--seconds N] [--dump FILE] [--title TITLE] [--body TEXT]
  ctl desktop [on|off|status]
  ctl 3d [on|off|toggle|status]
  ctl pill [hide|show|toggle|status]
  ctl legacy [on|off|toggle|status]
  ctl tuning [KEY VALUE ... | clear | factory | status | models]
  ctl shortcuts [test|remove]

Viewer options:

  --output OUTPUT                 Select the output; defaults to the 3840x2160 panel
  --hz N                          Target refresh rate; default 120 Hz
  --windowed                      Open in a window
  --no-panel                      Leave the output mode, scale and rotation alone
  --no-mouse-passthrough          Route clicks outside the pill to the viewer
  --no-lens / --no-scaler         Leave the lens or scaler alone
  --2d                            Start in 2D passthrough
  --tb                            Use top-bottom video instead of side-by-side
  --hwdec MODE                    play: mpv decoding mode (default auto-safe; nvdec, no...)
  --eye-x/--eye-y/--eye-z CM       Eye position; default 0, 8.39, 65.11 cm
  --track                         Track the head with the monitor camera
  --track-dev DEV / --track-model ONNX / --track-calib-dir DIR
  --track-offset-x/y/z CM / --track-flip-x/-y
  --track-score 0.6 / --track-smoothing 0.35 / --track-fixed
  --track-mono yes|no|auto        Estimate depth from face size with a webcam
  --track-fov 65 / --track-face 140
                                  Webcam horizontal field of view (degrees) and face width (mm)
  --text-on-panel yes|no|auto     Anchor text and subtitles to the screen plane
  --align CYCLES / --pitch F       Starting phase offset and phase ramp scale
  --filter F                       Weave filter slope (default 10; 0 sharp, 3 soft)
  --calib-dir DIR                  Panel correction maps
  --solid / --no-corr / --out FILE Available for weave
  --no-hud                         Hide the Vulkan HUD
  --ui-scale X                     Pill scale factor (default 2 at 4K)
  --borderless                     Maximize a borderless window
  --always                        Present at the output refresh rate between source frames
  --pos X,Y                        Set the window offset from the captured output
  --gl                             Use the legacy OpenGL viewer

Viewer keys: Esc exit, 3 toggle 3D, F invert depth, arrows adjust lens and crosstalk,
comma/period adjust filter, 9/0 convergence, 8 reset. Vulkan also supports Ctrl+Shift+1..6 for hub
controls and 7/8 for pill size. In play, mpv keeps its own keys.
)help";

static std::string flag(int argc, char **argv, const char *name) {
  for (int i = 0; i < argc; i++)
    if (std::string(argv[i]) == name && i + 1 < argc) return argv[i + 1];
  return {};
}

static bool hasFlag(int argc, char **argv, const char *name) {
  for (int i = 0; i < argc; i++)
    if (std::string(argv[i]) == name) return true;
  return false;
}

/* the lens board was not found: what was looked for, and that a candidate's is there if it is */
static void sayNoLensPort() {
  std::fprintf(stderr, "lens port not found (looked for USB %s)\n", supported::lensIds().c_str());
  const supported::Monitor *whose = nullptr;
  if (!Lens::findAnyPort(&whose).empty())
    std::fprintf(stderr, "there is %s's, %s, which nobody has tried yet: `probar_3d = si` in serve.conf to try it\n", whose->name,
                 whose->lens.text().c_str());
}

static int cmdLens(int argc, char **argv) {
  std::string what = argc > 0 ? argv[0] : "info";
  std::string port = flag(argc, argv, "--port");
  const supported::Monitor *whose = nullptr;
  if (port.empty()) {
    port = Lens::findAnyPort(&whose);
    if (port.empty()) {
      sayNoLensPort();
      return 1;
    }
  } else {
    whose = supported::byLens(Lens::usbOf(port));
  }
  /* a candidate's board that nobody asked to try: it is only looked at (info, state) or turned off */
  const bool onlyLook = whose && !supported::usable(*whose);
  if (onlyLook && (what == "auth" || what == "on")) {
    std::fprintf(stderr, "%s's lens board (USB %s) has not been tried by anybody: `probar_3d = si` in serve.conf first\n",
                 whose->name, whose->lens.text().c_str());
    return 1;
  }
  Lens lens;
  if (!lens.open(port)) {
    std::fprintf(stderr, "%s\n", lens.lastError().c_str());
    return 1;
  }
  std::printf("puerto: %s\n", port.c_str());
  if (whose && !whose->confirmed) std::printf("  monitor  : %s (candidate)\n", whose->name);
  if (what == "info") {
    for (auto &kv : lens.info())
      std::printf("  %-10s: %s\n", kv.first.c_str(), kv.second.c_str());
    std::printf("  auth     : %s\n", lens.authenticated() ? "si" : "no");
    return 0;
  }
  if (what == "auth") {
    bool ok = lens.authenticate();
    std::printf("authenticate: %s\n", ok ? "ok" : "fallo");
    if (!ok) std::fprintf(stderr, "%s\n", lens.lastError().c_str());
    std::printf("  auth     : %s\n", lens.authenticated() ? "si" : "no");
    return ok ? 0 : 1;
  }
  if (what == "on" || what == "off") {
    bool on = what == "on";
    if (!onlyLook && !lens.authenticate()) std::fprintf(stderr, "aviso: auth fallo: %s\n", lens.lastError().c_str());
    bool ok = on ? lens.on() : lens.off();
    std::printf("lente %s: %s\n", on ? "on" : "off", ok ? "ok" : "fallo");
    if (!ok) std::fprintf(stderr, "%s\n", lens.lastError().c_str());
    std::printf("  estado   : %s\n", lens.state() ? "on" : "off");
    return ok ? 0 : 1;
  }
  if (what == "state") {
    std::printf("  estado   : %s\n", lens.state() ? "on" : "off");
    std::printf("  auth     : %s\n", lens.authenticated() ? "si" : "no");
    return 0;
  }
  std::fprintf(stderr, "subcomando de lens desconocido: %s\n", what.c_str());
  return 2;
}

static bool saveBlobFile(const std::string &dir, const char *name, const std::vector<uint8_t> &blob) {
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  const std::string path = dir + "/" + name;
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  if (!f) {
    std::fprintf(stderr, "no se pudo escribir %s\n", path.c_str());
    return false;
  }
  f.write((const char *)blob.data(), (std::streamsize)blob.size());
  f.close();
  std::printf("  %-14s %6zu bytes -> %s\n", name, blob.size(), path.c_str());
  return true;
}

static int cmdCalib(int argc, char **argv) {
  std::string port = flag(argc, argv, "--port");
  std::string out = flag(argc, argv, "--out");
  if (out.empty()) out = ownCalibDir();   /* it used to be ./calib: whoever ran it elsewhere than in the home went without */
  if (port.empty()) {
    port = Lens::findPort();
    if (port.empty()) {
      sayNoLensPort();
      return 1;
    }
  }
  Lens lens;
  if (!lens.open(port)) {
    std::fprintf(stderr, "%s\n", lens.lastError().c_str());
    return 1;
  }
  std::printf("puerto: %s\n", port.c_str());
  if (!lens.authenticated() && !lens.authenticate()) {
    std::fprintf(stderr, "hace falta autenticar el tablero para leer la calibracion: %s\n",
                 lens.lastError().c_str());
    return 1;
  }
  struct Pedido {
    const char *cmd;
    size_t tam;
    int ms;
    const char *archivo;
  };
  const Pedido pedidos[] = {
      {"SR+CHIP", 32, 2000, "chip.bin"},
      {"SR+CALCAM", 256, 2000, "SR+CALCAM.bin"},
      {"SR+CALET", 256, 2000, "SR+CALET.bin"},
      {"SR+CAL3D", 0x20000, 10000, "SR+CAL3D.bin"},
  };
  int fallos = 0;
  std::vector<uint8_t> camBlob, letBlob;
  std::vector<std::pair<const char *, std::vector<uint8_t>>> read;
  for (const auto &p : pedidos) {
    std::vector<uint8_t> blob;
    if (!lens.readFixed(p.cmd, p.tam, p.ms, blob)) {
      std::fprintf(stderr, "%s: %s\n", p.cmd, lens.lastError().c_str());
      ++fallos;
      continue;
    }
    read.emplace_back(p.archivo, blob);
    if (std::string(p.cmd) == "SR+CALCAM") camBlob = blob;
    if (std::string(p.cmd) == "SR+CALET") letBlob = blob;
  }
  CameraCalibration cam;
  if (cam.fromBlob(camBlob)) {
    for (int v = 0; v < 2; v++) {
      const double *k = v ? cam.rightIntrinsics : cam.leftIntrinsics;
      std::printf("  camara %-9s fx=%.3f fy=%.3f cx=%.3f cy=%.3f\n", v ? "derecha" : "izquierda", k[0],
                  k[1], k[2], k[3]);
    }
    std::printf("  distorsion izquierda:");
    for (int i = 0; i < 8; i++) std::printf(" %.6f", cam.leftDistortion[i]);
    std::printf("\n  distorsion derecha :");
    for (int i = 0; i < 8; i++) std::printf(" %.6f", cam.rightDistortion[i]);
    std::printf("\n  rotacion vector: %.6f %.6f %.6f\n", cam.rotationVector[0], cam.rotationVector[1],
                cam.rotationVector[2]);
    std::printf("  traslacion     : %.4f %.4f %.4f\n", cam.translation[0], cam.translation[1],
                cam.translation[2]);
  } else if (!camBlob.empty()) {
    std::fprintf(stderr, "SR+CALCAM no tiene la forma esperada\n");
    ++fallos;
  }
  TrackerTransform tr;
  if (tr.fromBlob(letBlob)) {
    std::printf("  camara->panel: X=%.4f Y=%.4f Z=%.4f cm   giros X=%.4f Y=%.4f Z=%.4f grados\n",
                tr.translationCentimetres[0], tr.translationCentimetres[1],
                tr.translationCentimetres[2], tr.rotationDegrees[0], tr.rotationDegrees[1],
                tr.rotationDegrees[2]);
  } else if (!letBlob.empty()) {
    std::fprintf(stderr, "SR+CALET no tiene la forma esperada\n");
    ++fallos;
  }
  /* both or none: what is there may be another board's */
  if (!cam.valid || !tr.valid) {
    std::fprintf(stderr, "the board did not give the two of them: nothing was saved, try again\n");
    return 1;
  }
  for (const auto &r : read)
    if (!saveBlobFile(out, r.first, r.second)) ++fallos;
  if (!fallos && out == ownCalibDir()) std::printf("calibration of this monitor saved: the next 3D session uses it\n");
  return fallos ? 1 : 0;
}

/* path of the face model, looked for next to the program and in the usual places */
static std::string defaultModelPath() {
  std::vector<std::string> bases;
  bases.push_back(".");
  bases.push_back("..");
  char link[4096];
  ssize_t n = readlink("/proc/self/exe", link, sizeof link - 1);
  if (n > 0) {
    link[n] = 0;
    std::string dir = link;
    size_t slash = dir.find_last_of('/');
    if (slash != std::string::npos) dir = dir.substr(0, slash);
    bases.push_back(dir);
    bases.push_back(dir + "/..");
    bases.push_back(dir + "/../share/odysseyvk");
    bases.push_back("/usr/local/share/odysseyvk");
    bases.push_back("/usr/share/odysseyvk");
  }
  for (const auto &b : bases) {
    const std::string p = b + "/modelos/face_detection_yunet_2023mar.onnx";
    if (fileExists(p)) return p;
  }
  return std::string();
}

static bool pickCameraDevice(std::string &dev, std::string *err) {
  if (!dev.empty()) return true;
  auto devs = IrCam::findDevices();
  if (!devs.empty()) {
    dev = devs.front();
    return true;
  }
  for (int i = 0; i < 10; i++) {
    const std::string p = "/dev/video" + std::to_string(i);
    auto modes = Camera::modes(p);
    if (!modes.empty()) {
      dev = p;
      return true;
    }
  }
  if (err) *err = "no se encontro ninguna camara de video (/dev/video*)";
  return false;
}

static int cmdCamera(int argc, char **argv) {
  std::string dev = flag(argc, argv, "--dev");
  std::string err;
  if (!pickCameraDevice(dev, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("camara: %s\n", dev.c_str());
  std::string nota;
  Camera::keepAwake(dev, &nota);
  std::printf("  energia %s  (%s)\n", Camera::powerState(dev).c_str(), nota.c_str());
  for (const auto &m : Camera::modes(dev))
    std::printf("  modo   %s %dx%d @ %d fps\n", m.fourcc.c_str(), m.width, m.height, m.fps);
  if (hasFlag(argc, argv, "--modes-only")) return 0;

  const std::string sizeS = flag(argc, argv, "--size");
  const std::string format = flag(argc, argv, "--format").empty() ? "MJPG" : flag(argc, argv, "--format");
  int fps = atoi(flag(argc, argv, "--fps").c_str());
  if (fps <= 0) fps = 60;
  int wanted = atoi(flag(argc, argv, "--frames").c_str());
  if (wanted <= 0) wanted = 5;
  int width = 1280, height = 480;
  if (!sizeS.empty()) {
    if (std::sscanf(sizeS.c_str(), "%dx%d", &width, &height) != 2) {
      std::fprintf(stderr, "--size quiere decir WxH\n");
      return 2;
    }
  }
  Camera cam;
  if (!cam.open(dev, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  if (!cam.setFormat(width, height, format, fps, &err)) {
    std::fprintf(stderr, "ajuste de formato: %s\n", err.c_str());
    return 1;
  }
  std::printf("formato  %dx%d %s @ %d fps\n", cam.width(), cam.height(), format.c_str(), fps);
  if (!cam.start(&err)) {
    std::fprintf(stderr, "arranque del flujo: %s\n", err.c_str());
    return 1;
  }
  const std::string out = flag(argc, argv, "--out");
  int ok = 0;
  for (int i = 0; i < wanted; i++) {
    const uint8_t *data = nullptr;
    size_t size = 0;
    std::string why;
    if (!cam.read(&data, &size, 4000, &why)) {
      std::fprintf(stderr, "fotograma %d: %s\n", i + 1, why.c_str());
      break;
    }
    ok++;
    std::printf("fotograma %d: %zu bytes\n", i + 1, size);
    if (!out.empty()) {
      const std::string path = out + "." + (cam.mjpeg() ? "jpg" : "yuyv");
      FILE *f = std::fopen(path.c_str(), "wb");
      if (f) {
        std::fwrite(data, 1, size, f);
        std::fclose(f);
        std::printf("         guardado en %s\n", path.c_str());
      }
    }
    cam.release();
  }
  cam.stop();
  std::printf("%d de %d fotogramas\n", ok, wanted);
  return ok > 0 ? 0 : 1;
}

/* ---------------- the camera's stand-alone view: `spatialhub ctl camera-preview` --------------------------- It opens the camera and
   dumps the last frame to `camara.jpg` some eight times per second, without tracking and without a network. What it is for:
   the Preview checkbox of the settings window's Camera sheet wants to show what the camera sees even if there is NO 3D
   session open, and the only one that usually opens the camera is the viewer. The window starts this process as a child and
   closes it when the checkbox is unticked, and here there are three ways out so as never to leave the camera grabbed:
     - if the viewer is writing its `estado` and that session wants the camera (`camara_pedida = si`) it withdraws with code
       3: that way the preview gives the camera back to the tracking in half a second, and the viewer reopens it (it tries a
       few times when the session starts);
     - if its standard input is closed, or any key is sent to it, it stops at once (it goes away even if the window that
       started it has its process die);
     - and it stops by itself after `--seconds` (25 by default), just in case.
   The frame is stored exactly as the camera gives it (MJPG). If the camera does not know about JPEG, it goes from YUYV to
   PPM, which the window reads without decoders. */
/* What the viewer did with the camera, read from its `estado` file: how many seconds ago it touched it (-1 if never) and
   whether that session wants the camera (`camara_pedida = si`). The age alone is not enough to yield: there may be a
   session open without tracking (`rastreo = no` in serve.conf) and there the camera is free, so the preview is still
   welcome. And waiting for it to say `facetracking = abierto` is no use either: if we have the camera, the viewer never
   manages to open it and would never say so, so both sides would wait for each other for ever. It yields by INTENTION, not
   by success. */
static void estadoVisor(double *edad, bool *quiereCamara) {
  if (edad) *edad = -1.0;
  if (quiereCamara) *quiereCamara = false;
  const std::string ruta = ajuste::rutaEstado();
  struct stat st{};
  if (stat(ruta.c_str(), &st) != 0) return;   /* it does not exist: there was never a viewer */
  const double ahora = (double)std::chrono::duration<double>(
                           std::chrono::system_clock::now().time_since_epoch()).count();
  if (edad) *edad = ahora - (double)st.st_mtim.tv_sec - (double)st.st_mtim.tv_nsec / 1e9;
  std::ifstream in(ruta);
  std::string linea;
  while (std::getline(in, linea)) {
    if (linea.rfind("camara_pedida = ", 0) == 0) {
      if (quiereCamara) *quiereCamara = linea.compare(16, 2, "si") == 0;
      break;
    }
  }
}

/* YUYV422 -> PPM (P6). The monitor's camera sends JPEG, but an old webcam does not, and the settings window has to be able
   to paint something without decoders. Returns empty if the frame does not add up. */
static std::vector<uint8_t> yuyvAPpm(const uint8_t *p, size_t size, int w, int h) {
  if (w <= 0 || h <= 0 || size < (size_t)w * (size_t)h * 2u) return {};
  std::vector<uint8_t> out;
  out.reserve((size_t)w * (size_t)h * 3u + 64u);
  char cabecera[64];
  const int largo = std::snprintf(cabecera, sizeof cabecera, "P6\n%d %d\n255\n", w, h);
  out.insert(out.end(), cabecera, cabecera + largo);
  const auto tope = [](int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); };
  for (int i = 0; i < w * h; i++) {
    const size_t par = (size_t)i * 2u;
    const size_t base = par & ~(size_t)1;
    const int y = p[par], cb = p[base + 1], cr = p[base + 3];
    out.push_back((uint8_t)tope(y + (int)(1.402 * (cr - 128))));
    out.push_back((uint8_t)tope(y - (int)(0.344 * (cb - 128) + 0.714 * (cr - 128))));
    out.push_back((uint8_t)tope(y + (int)(1.772 * (cb - 128))));
  }
  return out;
}

static int cmdVistaCamara(int argc, char **argv) {
  std::string err;
  std::string dev = flag(argc, argv, "--dev");
  if (!pickCameraDevice(dev, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  double fps = std::atof(flag(argc, argv, "--fps").c_str());
  if (fps <= 0.0) fps = 8.0;
  fps = fps < 1.0 ? 1.0 : (fps > 30.0 ? 30.0 : fps);
  double limite = std::atof(flag(argc, argv, "--seconds").c_str());
  if (limite <= 0.0) limite = 25.0;
  if (limite > 600.0) limite = 600.0;
  bool vigilarEntrada = !hasFlag(argc, argv, "--no-input");

  /* The mode: JPEG first (the window paints it as it is) and within that format the one that gives the most pixels, without
     going too far; if it does not know about JPEG, YUYV. Huge modes are skipped: a preview does not need to bring 4K over
     the USB. The list is queried BEFORE opening, just as `ctl camera` does: querying and opening on the same closed node is
     what leaves the 04e8:20d7 quiet. */
  std::vector<Camera::Mode> modos = Camera::modes(dev);
  const auto puntua = [](const Camera::Mode &m) {
    const long bonus = m.fourcc == "MJPG" ? 4000000L : (m.fourcc == "YUYV" ? 0L : -4000000L);
    return bonus + (long)m.width * (long)m.height / 1000L;
  };
  std::sort(modos.begin(), modos.end(),
            [&](const Camera::Mode &a, const Camera::Mode &b) { return puntua(a) > puntua(b); });

  double edad = -1.0;
  bool quiereCamara = false;
  estadoVisor(&edad, &quiereCamara);
  Camera cam;
  if (!cam.open(dev, &err)) {
    if (edad >= 0.0 && edad < 2.5 && quiereCamara)
      std::fprintf(stderr, "%s: hay una sesion 3D abierta y la camara la tiene el visor; marca la "
                           "casilla otra vez cuando se cierre\n", err.c_str());
    else
      std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  bool listo = false;
  for (const Camera::Mode &m : modos) {
    if ((long)m.width * (long)m.height > 1920L * 1200L) continue;
    if (cam.setFormat(m.width, m.height, m.fourcc, m.fps, &err)) { listo = true; break; }
  }
  if (!listo) {
    const int fijos[][3] = {{1280, 480, 60}, {1280, 720, 30}, {640, 480, 30}};
    for (const auto &f : fijos) {
      if (cam.setFormat(f[0], f[1], "MJPG", f[2], &err)) { listo = true; break; }
      if (cam.setFormat(f[0], f[1], "YUYV", f[2], &err)) { listo = true; break; }
    }
  }
  if (!listo) {
    std::fprintf(stderr, "ningun modo de %s sirvio para la vista: %s\n", dev.c_str(), err.c_str());
    return 1;
  }
  if (!cam.start(&err)) {
    std::fprintf(stderr, "arranque del flujo: %s\n", err.c_str());
    return 1;
  }
  std::printf("vista      %s %dx%d %s · %g cuadros por segundo · hasta %g s\n", dev.c_str(), cam.width(),
              cam.height(), cam.mjpeg() ? "MJPG" : "YUYV", fps, limite);
  std::fflush(stdout);

  const auto t0 = std::chrono::steady_clock::now();
  const auto instantes = [&t0]() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  };
  long long leidos = 0, volcados = 0, sinCuadros = 0;
  double marcaCuadro = -1e9, marcaInfo = -1e9, marcaCeso = -1e9;
  std::string nota;
  int salida = 0;
  for (;;) {
    const double visto = instantes();
    if (visto >= limite) { nota = "se acabo el tiempo pedido"; break; }
    if (vigilarEntrada) {
      /* The input is the off button: the window that started this process writes a line to it or closes its pipe when it
         unticks the checkbox, and then the process goes away by itself, releasing the camera in its own closing. An end of
         file is not always an order: if the input is neither a pipe nor a terminal (started with the input closed or
         pointing at /dev/null) there is nobody who can write, and it stops looking at the input instead of leaving after
         zero seconds. */
      struct pollfd p{0, POLLIN, 0};
      const int pr = poll(&p, 1, 0);
      if (pr > 0 && (p.revents & (POLLIN | POLLHUP | POLLERR))) {
        char descarte = 0;
        const ssize_t leido = (p.revents & POLLIN) ? ::read(0, &descarte, 1) : 0;
        if (leido > 0) { nota = "me mandaron algo por la entrada: suelto la camara"; break; }
        /* the input ended. If it was a pipe or a terminal, that IS an order: the window that started us closed its side (or
           someone pressed Ctrl-D), and the camera has to be released. If it was /dev/null or a file, there is simply nobody
           on the other side who can send anything. */
        struct stat stEntrada;
        const bool delante = fstat(0, &stEntrada) == 0 && (S_ISFIFO(stEntrada.st_mode) || isatty(0));
        if (delante) {
          nota = "se cerro la entrada (se fue la ventana que nos levanto): suelto la camara";
          break;
        }
        vigilarEntrada = false;
        std::printf("vista      la entrada no es una tuberia ni una terminal: no hay boton de apagar por ahi\n");
        std::fflush(stdout);
      }
    }
    if (visto - marcaCeso >= 0.4) {
      marcaCeso = visto;
      double edad = -1.0;
      bool quiereCamara = false;
      estadoVisor(&edad, &quiereCamara);
      if (edad >= 0.0 && edad < 2.5 && quiereCamara) {
        nota = "el visor quiere la camara para su sesion: le cedo";
        salida = 3;
        break;
      }
    }
    const uint8_t *data = nullptr;
    size_t size = 0;
    std::string why;
    if (!cam.read(&data, &size, 400, &why)) {
      if (++sinCuadros > 20) { nota = "la camara dejo de mandar cuadros: " + why; salida = 1; break; }
      /* after two seconds without a single frame the reason is reported: if the camera sends nothing, that is what has to
         be read, and there is no need to wait for the summary at the end (nor for the eight-second cut) */
      if (sinCuadros == 5) {
        std::printf("vista      %s no mando ningun cuadro en dos segundos: %s\n", dev.c_str(), why.c_str());
        std::fflush(stdout);
      }
      continue;
    }
    sinCuadros = 0;
    leidos++;
    if (visto - marcaCuadro >= 1.0 / fps) {
      marcaCuadro = visto;
      const std::vector<uint8_t> cuadro =
          cam.mjpeg() ? std::vector<uint8_t>(data, data + size) : yuyvAPpm(data, size, cam.width(), cam.height());
      if (cuadro.empty())
        nota = "el cuadro no tiene el tamano esperado";
      else if (!ajuste::escribirCamaraVista(cuadro, &err))
        nota = err;
      else
        volcados++;
    }
    cam.release();
    if (visto - marcaInfo >= 1.0) {
      marcaInfo = visto;
      const std::string colofon = nota.empty() ? std::string() : " · " + nota;
      std::printf("vista      %lld cuadros, %lld guardados · %.1f por segundo%s\n", leidos, volcados,
                  leidos / std::max(visto, 0.001), colofon.c_str());
      std::fflush(stdout);
    }
  }
  cam.stop();
  std::printf("vista      parada: %lld cuadros, %lld guardados · %s\n", leidos, volcados,
              nota.empty() ? "sin motivo" : nota.c_str());
  std::fflush(stdout);
  return salida;
}

#ifdef HAVE_OPENCV
/* One line per frame with everything the tracking measures (v0.74): with this the noise of each piece is seen (the pixels
   of each eye in each view, each eye's 3D point, the raw pose and the filtered one) without having to guess it from the
   viewer's line per second. */
static void csvCabecera(FILE *f) {
  std::fprintf(f, "t,cara,valida,mantenida,camX,camY,camZ,crudoX,crudoY,crudoZ,panelX,panelY,panelZ,ipd,error,"
                  "dIzqX,dIzqY,dDerX,dDerY,iIzqX,iIzqY,iDerX,iDerY,dX,dY,dZ,iX,iY,iZ,"
                  "fino,parFranja,parDisp,mIzqX,mIzqY,mDerX,mDerY\n");
}
static void csvLinea(FILE *f, double t, const TrackSample &m) {
  std::fprintf(f, "%.4f,%d,%d,%d,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f", t, m.detected ? 1 : 0,
               m.accepted ? 1 : 0, m.predicted ? 1 : 0, m.eyeMillimetres[0], m.eyeMillimetres[1],
               m.eyeMillimetres[2], m.rawPanelCentimetres[0], m.rawPanelCentimetres[1],
               m.rawPanelCentimetres[2], m.panelCentimetres[0], m.panelCentimetres[1], m.panelCentimetres[2],
               m.ipdMillimetres, m.reprojectionPx);
  for (int e = 0; e < 2; e++)
    for (int k = 0; k < 4; k++) std::fprintf(f, ",%.2f", m.ojoPx[e][k]);
  for (int e = 0; e < 2; e++)
    for (int k = 0; k < 3; k++) std::fprintf(f, ",%.2f", m.ojoMm[e][k]);
  std::fprintf(f, ",%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n", m.fino ? 1 : 0, m.puntajeFranja, m.puntajeDisparidad,
               m.medioPx[0], m.medioPx[1], m.medioPx[2], m.medioPx[3]);
}

/* (v1.72) where the head is, a line each 16 ms («SEEN X Y Z», centimetres from the panel's middle), for the settings panel's covers; it
   opens the camera as the viewer does and lets go of it when it is told to stop or whoever asked is gone. `--webcam`: by the face in a single view, with
   whichever camera there is. `--fake`, without any */
static volatile std::sig_atomic_t g_headStop = 0;
static void onHeadStop(int) { g_headStop = 1; }
/* (2.7.9) `headstream --share [--webcam] [--panel-cm W H]`: the head for «Detalle donde miras» while a game runs without a viewer (on a
   screen without 3D, or a 2D game): written to the headshare (headshare.h) with where it points (headlook.h), nothing on stdout. It
   opens the camera only while nobody else has it: a 3D session or Full 3D mode (the hub's `sesion`), a viewer that asks for the
   camera (`camara_pedida` in its `estado`) or another writer of the headshare gets it back within a quarter of a second, and it
   takes it again only after the camera has been nobody's for kFreeFor seconds. `spatialhub game` starts it, and it ends with the
   game (its parent).
   (2.7.13) Rodolfo: «creo que el linkearlo al movimiento de cabeza se lo quita al paralaje, ¿lo pueden compartir?». The parallax's
   tracker is the viewer: this one is only for when there is none. Before, it looked once a second and took the camera as soon as
   the hub said `sesion = ninguna`: at a game's start (before its viewer) and in the instant between two viewers (the hub writes
   its state once a second), so the viewer found the camera busy and the parallax went without a head until its retries got it
   back, or for the whole session once they ran out */
#ifdef HAVE_OPENCV
/* (3.0.44) the monitor the head is calibrated for: `connector`'s, or the first 3D one; its EDID key and its model (head_calibration.h).
   Looked up again every 5 s at most: reading the screens reads their EDID */
static void headCalibrationMonitor(const std::string &connector, double now, std::string *key, std::string *model) {
  static double at = -10.0;
  static std::string lastConnector, k, m;
  if (now - at < 5.0 && connector == lastConnector) {
    *key = k, *model = m;
    return;
  }
  at = now, lastConnector = connector;
  const auto all = pantallas::lista();
  k = connector, m.clear();
  for (const pantallas::Pantalla &p : all)
    if (connector.empty() ? p.clase != pantallas::Normal : p.conector == connector) {
      k = pantallas::keyOf(p.conector, all), m = p.nombre;
      break;
    }
  *key = k, *model = m;
}
static int headShare(int argc, char **argv) {
  const bool webcam = hasFlag(argc, argv, "--webcam");
  double panel[2] = {0.0, 0.0};
  for (int i = 0; i + 2 < argc; i++)
    if (std::strcmp(argv[i], "--panel-cm") == 0) panel[0] = std::atof(argv[i + 1]), panel[1] = std::atof(argv[i + 2]);
  TrackFeed feed;
  TrackFeedOptions fo;
  fo.model = fo.set.model = defaultModelPath();
  /* (3.0.22) on the 3D monitor its camera; `--webcam`: a webcam only, never the monitor's camera. `--dev`: which webcam.
     (3.0.56) No webcam stands in for the monitor's camera any more */
  fo.webcamOnly = webcam;
  fo.monitorOnly = !webcam;   /* (3.0.56) the 3D monitor's own camera only, never a webcam in its place (camhang::choose) */
  fo.device = flag(argc, argv, "--dev");
  fo.set.sampleHeadAngles = true;
  headlook::Look look;
  long long goodBefore = -1;
  double rateAt = -1.0, rate = 0.0, loggedAt = -1.0;
  /* how long the camera must have been nobody's before this takes it: longer than the hub's state takes to say a new viewer
     (once a second) and than a viewer's restart, so the gap between two viewers never hands it the camera */
  constexpr double kFreeFor = 3.0;
  double lookedAt = -10.0, startedAt = -10.0, freeSince = -1.0;
  bool yield = true;
  std::fprintf(stderr, "[head-share] the head for the foveated neural rendering, from %s%s\n",
               webcam ? "a webcam" : "the monitor's camera (never a webcam in its place)", fo.device.empty() ? "" : (" " + fo.device).c_str());
  while (!g_headStop) {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const double now = (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
    if (now - lookedAt >= 0.25) {
      lookedAt = now;
      /* somebody else's: a viewer's session, a viewer that asks for the camera, or another fresh writer */
      const auto hub = ajuste::leerEstadoHub();
      const auto it = hub.find("sesion");
      const bool session = it != hub.end() && !it->second.empty() && it->second != "ninguna";
      double viewerAge = -1.0;
      bool viewerWants = false;
      estadoVisor(&viewerAge, &viewerWants);
      const bool viewer = viewerWants && viewerAge >= 0.0 && viewerAge < 2.5;
      headshare::Pose other;
      const bool otherWriter = headshare::read(other) && other.pid != (int)::getpid();
      const bool taken = session || viewer || otherWriter;
      if (taken) freeSince = -1.0;
      else if (freeSince < 0.0) freeSince = now;
      const bool should = taken || now - freeSince < kFreeFor;
      if (should && !yield && taken)
        std::fprintf(stderr, "[head-share] %s has the camera: letting it go\n",
                     session ? "a 3D session" : viewer ? "a viewer" : "another program");
      yield = should;
      if (yield && (feed.running() || feed.opening())) feed.stop(), look.forget();
      if (!yield && !feed.running() && !feed.opening() && now - startedAt >= 5.0) {
        startedAt = now;
        std::fprintf(stderr, "[head-share] nobody has had the camera for %.0f s: opening it\n", kFreeFor);
        feed.startInBackground(fo, TrackFeed::Attempt::Final);
      }
    }
    std::string err;
    if (feed.poll(&err) == TrackFeed::Opening::Failed) std::fprintf(stderr, "[head-share] the camera did not open: %s\n", err.c_str());
    if (!yield && feed.running()) {
      const TrackFeedState st = feed.state();
      const bool fresh = st.seen && st.age >= 0.0 && st.age < 0.3;
      double at[2];
      /* a webcam measures from itself, at the screen's top edge: the panel's middle is half its height lower */
      double head[3] = {st.sample.panelCentimetres[0], st.sample.panelCentimetres[1], st.sample.panelCentimetres[2]};
      if (st.mono && panel[1] > 0.0) head[1] += 0.5 * panel[1];
      const int kind = look.point(head, st.sample.headAnglesValid, st.sample.yawDegrees, st.sample.pitchDegrees, at, panel[0] > 0.0 ? panel : nullptr);
      {   /* (3.0.44) the user's calibration for the 3D monitor (the hub's `pantalla`) and this camera, and «Centrar la postura» */
        static headcal::Tracker cal;
        static double hubAt = -10.0;
        static std::string connector;
        if (now - hubAt >= 5.0) {
          hubAt = now;
          const auto hub = ajuste::leerEstadoHub();
          const auto out = hub.find("pantalla");
          connector = out == hub.end() ? std::string() : out->second;
        }
        std::string key, model;
        headCalibrationMonitor(connector, now, &key, &model);
        double mapped[2] = {at[0], at[1]};
        static bool mesh = false;   /* (3.1.2) the angles' source, kept over frames without angles */
        if (st.sample.headAngleSource) mesh = st.sample.headAngleSource == 2;
        if (cal.step(key, model, st.mono, mapped, now, mesh)) look.forget(), std::fprintf(stderr, "[head-share] centred again: the neutral is taken anew\n");
        cal.settled(look.ready(), look.withoutAngles(headlook::monotonicSeconds()));   /* (3.0.56) the panel waits for it */
        look.drift(!cal.measuring());
        headshare::Angles angles;   /* (3.0.56) for the head probe */
        angles.valid = st.sample.headAnglesValid, angles.neutralReady = look.ready();
        angles.yaw = st.sample.yawDegrees, angles.pitch = st.sample.pitchDegrees;
        angles.neutralYaw = look.neutralYaw(), angles.neutralPitch = look.neutralPitch();
        angles.raw[0] = at[0], angles.raw[1] = at[1], angles.mesh = mesh;
        headshare::publishAngles(angles);
        if (kind == 2) at[0] = mapped[0], at[1] = mapped[1];
      }
      headshare::publish(fresh, head, kind, at, panel);
      /* (3.0.22) once a second, which camera and how fast, for the panel; every half minute in the log */
      if (now - rateAt >= 1.0) {
        if (goodBefore >= 0 && rateAt > 0.0) rate = (double)(st.good - goodBefore) / (now - rateAt);
        goodBefore = st.good, rateAt = now;
        headshare::Source src;
        src.kind = !st.mono ? headshare::Source::Monitor : st.standInFor.empty() ? headshare::Source::Webcam : headshare::Source::WebcamStandIn;
        src.camera = st.nombre, src.why = st.standInFor, src.posesPerSecond = rate, src.latencyMs = st.latencyMs;
        headshare::publishSource(src);
        if (now - loggedAt >= 30.0) {
          loggedAt = now;
          std::fprintf(stderr, "[head-share] %s (%s): %.1f poses a second, %.0f ms from the picture to the pose (worst %.0f)%s%s\n",
                       st.nombre.c_str(), st.mode.c_str(), rate, st.latencyMs, st.latencyWorstMs, st.standInFor.empty() ? "" : "; standing in for the monitor's camera: ",
                       st.standInFor.c_str());
        }
      }
    }
    ::usleep(16000);
  }
  feed.stop();
  return 0;
}
#endif

/* (3.1.2) `headrecord [--seconds N] [--eyes] [--phase TAG]`: asks the tracker that is running (the viewer's, or `headstream`) for a
   record of every frame (headrecord.h), for the time given, and says what it saw. It never opens the camera: without a tracker
   running, nothing is written and it says so */
static int cmdHeadRecord(int argc, char **argv) {
  double seconds = 30.0;
  bool eyes = false;
  std::string phase = "-";
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--seconds" && i + 1 < argc) seconds = std::atof(argv[++i]);
    else if (a == "--eyes") eyes = true;
    else if (a == "--phase" && i + 1 < argc) phase = argv[++i];
    else {
      std::fprintf(stderr, "usage: spatialhub headrecord [--seconds 30] [--eyes] [--phase TAG]\n");
      return 2;
    }
  }
  if (!(seconds > 0.0 && seconds <= 600.0)) {
    std::fprintf(stderr, "headrecord: --seconds goes from 1 to 600\n");
    return 2;
  }
  const std::string path = headrecord::statePath("headrecord.jsonl");
  struct stat before {};
  const bool had = ::stat(path.c_str(), &before) == 0;
  std::printf("[head record] asking the running tracker for %.0f s%s; look at the screen as usual\n", seconds,
              eyes ? ", with the camera's frames and eye strips (pictures of your face, kept in ~/.local/state/odysseyvk/headrecord-eyes)" : "");
  std::fflush(stdout);
  const auto start = std::chrono::steady_clock::now();
  while (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < seconds) {
    headrecord::ask(phase, eyes);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
  headrecord::stop();
  std::this_thread::sleep_for(std::chrono::milliseconds(1200));   /* the tracker looks twice a second */
  struct stat after {};
  if (::stat(path.c_str(), &after) != 0 || (had && after.st_mtime < before.st_mtime) ||
      std::difftime(std::time(nullptr), after.st_mtime) > seconds + 5.0) {
    std::fprintf(stderr, "[head record] no tracker wrote anything: open a 3D session with head tracking and try again\n");
    return 1;
  }
  /* a summary: frames, how many had angles, and why the others did not */
  std::ifstream in(path);
  std::string l;
  long frames = 0, faces = 0, angles = 0;
  std::map<std::string, long> refused;
  double yawMin = 1e9, yawMax = -1e9, pitchMin = 1e9, pitchMax = -1e9;
  while (std::getline(in, l)) {
    frames++;
    auto field = [&](const char *key) -> std::string {
      const size_t at = l.find(std::string("\"") + key + "\":");
      if (at == std::string::npos) return {};
      size_t b = at + std::strlen(key) + 3, e = b;
      if (b < l.size() && l[b] == '"') {
        e = l.find('"', b + 1);
        return e == std::string::npos ? std::string() : l.substr(b + 1, e - b - 1);
      }
      while (e < l.size() && l[e] != ',' && l[e] != '}') e++;
      return l.substr(b, e - b);
    };
    if (field("landmarks_px").empty() && l.find("\"landmarks_px\"") == std::string::npos) continue;
    faces++;
    if (field("angles") == "1") {
      angles++;
      const double y = std::atof(field("yaw").c_str()), p = std::atof(field("pitch").c_str());
      yawMin = std::min(yawMin, y), yawMax = std::max(yawMax, y), pitchMin = std::min(pitchMin, p), pitchMax = std::max(pitchMax, p);
    } else {
      const std::string why = field("refused");
      refused[why.empty() ? "-" : why]++;
    }
  }
  std::printf("[head record] %ld frames, %ld with a face, %ld of them with angles (%.0f %%)\n", frames, faces, angles,
              faces ? 100.0 * (double)angles / (double)faces : 0.0);
  if (angles) std::printf("[head record] yaw from %+.1f to %+.1f, pitch from %+.1f to %+.1f degrees\n", yawMin, yawMax, pitchMin, pitchMax);
  for (const auto &r : refused) std::printf("[head record] without angles: %s, %ld frames\n", r.first.c_str(), r.second);
  std::printf("[head record] %s\n", path.c_str());
  return 0;
}

static int cmdHeadStream(int argc, char **argv) {
  ::prctl(PR_SET_PDEATHSIG, SIGTERM);
  std::signal(SIGTERM, onHeadStop);
  std::signal(SIGINT, onHeadStop);
  std::signal(SIGPIPE, SIG_IGN);
#ifdef HAVE_OPENCV
  if (hasFlag(argc, argv, "--share")) return headShare(argc, argv);
#else
  if (hasFlag(argc, argv, "--share")) return 1;
#endif
  const bool fake = hasFlag(argc, argv, "--fake");
  auto say = [](int seen, double x, double y, double z) {
    char line[96];
    const int n = std::snprintf(line, sizeof line, "%d %.2f %.2f %.2f\n", seen, x, y, z);
    if (::write(1, line, (size_t)n) < 0 && errno != EAGAIN) g_headStop = 1;
  };
#ifdef HAVE_OPENCV
  TrackFeed feed;
  if (!fake) {
    TrackFeedOptions fo;
    fo.model = fo.set.model = defaultModelPath();
    fo.webcamOnly = hasFlag(argc, argv, "--webcam");
    fo.monitorOnly = !fo.webcamOnly;   /* (3.0.56) on the 3D monitor its own camera only */
    std::string e;
    if (!feed.start(fo, &e)) {
      std::fprintf(stderr, "[rastreo] %s\n", e.c_str());
      return 1;
    }
  }
#else
  if (!fake) return 1;
#endif
  for (int k = 0; !g_headStop; k++) {
    if (fake) {
      /* (1.98) up and down as a seated person moves (some 5 cm a minute were MEASURED in Rodolfo's log, v1.84): with 8 cm it went from one end
         of the tilt to the other all the time (Rodolfo, with it: «que el modo de espera sin facetracker sea menos agresivo en los arriba y abajo») */
      say(1, 18.0 * std::sin(k * 0.016 * 1.3), 2.5 * std::sin(k * 0.016 * 0.5), 60.0);
    }
#ifdef HAVE_OPENCV
    else {
      const TrackFeedState st = feed.state();
      const double *c = st.sample.panelCentimetres;
      say(st.seen && st.age >= 0.0 && st.age < 0.6 ? 1 : 0, c[0], c[1], c[2]);
      /* (2.7.13) while the camera is this one's, the rest of the runtime reads the head here too (headshare.h): «Detalle donde
         miras» following the head, and `headstream --share`, which sees a writer and leaves the camera alone. Only from the
         monitor's two views, which measure from the panel's middle as the viewer does */
      if (feed.running() && !st.mono) headshare::publish(st.seen && st.age >= 0.0 && st.age < 0.3, c);
    }
#endif
    ::usleep(16000);
  }
#ifdef HAVE_OPENCV
  feed.stop();
#endif
  return 0;
}

static int cmdTrack(int argc, char **argv) {
  TrackSettings set;
  /* --mono: yes = use the ordinary webcam through the single-view path; no = demand the two views of the monitor's camera;
     auto (by default) = look at the device. The single-view path needs no factory calibration. */
  const std::string pedidoMono = flag(argc, argv, "--mono").empty() ? "auto" : flag(argc, argv, "--mono");
  if (!flag(argc, argv, "--fov").empty()) set.hFovDegrees = atof(flag(argc, argv, "--fov").c_str());
  if (!flag(argc, argv, "--face").empty()) set.faceWidthMillimetres = atof(flag(argc, argv, "--face").c_str());
  if (hasFlag(argc, argv, "--mono-simulated")) {
    /* The mono path's arithmetic, without a camera or a network: a 150 mm face at 650 mm with an ordinary webcam's field.
       If the inverse does not give the same back, the formula or the units went astray. */
    std::printf("via mono sin camara (cara de %.0f mm, campo de %.0f grados)\n",
                set.faceWidthMillimetres, set.hFovDegrees);
    std::printf("ancho de imagen  cara medida   distancia recuperada\n");
    bool ok = true;
    for (const int ancho : {640, 1280}) {
      for (const double dist : {400.0, 650.0, 900.0}) {
        double px = 0.0, rec = 0.0;
        HeadTracker::monoSimular(set.hFovDegrees, ancho, set.faceWidthMillimetres, dist, &px, &rec);
        const double error = std::fabs(rec - dist);
        if (error > 0.01) ok = false;
        std::printf("      %4d px        %6.1f px          %8.1f mm  (error %.3f)\n", ancho, px, rec, error);
      }
    }
    std::printf("%s\n", ok ? "la cuenta cuadra" : "MAL: la distancia no vuelve");
    return ok ? 0 : 1;
  }
  set.model = flag(argc, argv, "--track-model");
  if (set.model.empty()) set.model = defaultModelPath();
  if (set.model.empty()) {
    std::fprintf(stderr, "falta el modelo de cara: descarga face_detection_yunet_2023mar.onnx en "
                         "modelos/ o usa --track-model RUTA\n");
    return 1;
  }
  if (!flag(argc, argv, "--score").empty()) set.score = (float)atof(flag(argc, argv, "--score").c_str());
  if (!flag(argc, argv, "--smoothing").empty()) set.smoothing = atof(flag(argc, argv, "--smoothing").c_str());
  if (!flag(argc, argv, "--max-jump").empty()) set.maxJumpCentimetres = atof(flag(argc, argv, "--max-jump").c_str());
  if (!flag(argc, argv, "--enhance").empty()) set.realce = flag(argc, argv, "--enhance") != "no";
  if (!flag(argc, argv, "--fine").empty()) set.fino = flag(argc, argv, "--fine") != "no";
  if (!flag(argc, argv, "--euro").empty()) {
    /* --euro MIN[;BETA]: the pose's filter, to compare it on a recording */
    std::string e = flag(argc, argv, "--euro");
    for (char &c : e)
      if (c == ',') c = '.';
    std::sscanf(e.c_str(), "%lf;%lf", &set.euroMinCorte, &set.euroBeta);
    set.euroMinCorteFino = set.euroMinCorte;
    set.euroBetaFino = set.euroBeta;
  }

  std::string err;
  CameraCalibration calib;
  TrackerTransform xform;
  const std::string dir = flag(argc, argv, "--calib-dir");
  bool calibVale = loadFactoryCalib(dir, &calib, &xform, &err);
  const std::string calibFallo = err;
  const bool pedidoFoto = !flag(argc, argv, "--photo").empty();
  /* --record DIR stores each frame exactly as the camera gives it (and its clock in tiempos.txt); --repeat DIR passes that
     recording through the tracking without opening the camera, with the same times; --csv ARCHIVO leaves one line per
     frame. That way a change in the tracking is measured on the SAME frames, before and after. */
  const std::string grabar = flag(argc, argv, "--record");
  const std::string repetir = flag(argc, argv, "--repeat");
  const std::string csvRuta = flag(argc, argv, "--csv");
  const bool pedidoSintetico = hasFlag(argc, argv, "--synthetic") || !repetir.empty();
  bool mono = false;
  std::string dev = flag(argc, argv, "--dev");
  bool delMonitor = false;
  if (pedidoFoto || pedidoSintetico) {
    /* The photo and the geometry's test work on the two views: what is plugged in now does not change what is being
       tested. */
    mono = (pedidoMono == "yes" || pedidoMono == "1");
  } else {
    if (!pickCameraDevice(dev, &err)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    delMonitor = Camera::esEstereoDelMonitor(dev);
    if (pedidoMono == "yes" || pedidoMono == "1") mono = true;
    else if (pedidoMono == "no" || pedidoMono == "0") mono = false;
    else mono = !delMonitor;   /* auto: any other webcam goes through the face */
  }
  set.mono = mono;
  if (mono) {
    if (!pedidoFoto && !pedidoSintetico)
      std::printf("camara       %s: una sola vista, la distancia sale del ancho de la cara (no hace falta calibracion)\n",
                  dev.c_str());
  } else if (!calibVale) {
    std::fprintf(stderr, "%s\n", calibFallo.c_str());
    return 1;
  } else {
    std::printf("calibracion  %s\n", cameraCalibDir(dir).c_str());
    if (!pedidoFoto && !pedidoSintetico && !delMonitor) {
      std::printf("aviso      %s no es la camara del monitor: sus dos mitades no son dos vistas de lo mismo\n",
                  dev.c_str());
      std::printf("             (use --mono yes, or auto, to track by the size of the face)\n");
    }
  }
  std::printf("modelo       %s\n", set.model.c_str());

  const std::string dump = flag(argc, argv, "--dump");
  const std::string volcar = flag(argc, argv, "--dump-raw");
  const std::string foto = flag(argc, argv, "--photo");
  if (pedidoFoto) {
    if (mono) {
      std::fprintf(stderr, "--photo works on the two views of the monitor's camera; with an ordinary webcam"
                           " use --dev and read the tracking lines\n");
      return 1;
    }
    HeadTracker tracker;
    if (!tracker.init(calib, xform, set, &err)) {
      std::fprintf(stderr, "rastreador: %s\n", err.c_str());
      return 1;
    }
    TrackSample sample;
    std::string info;
    if (!HeadTracker::describeStill(foto, set, dump, tracker, &sample, &info, &err)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("%s\n", info.c_str());
    if (!dump.empty()) std::printf("anotado      %s\n", dump.c_str());
    return sample.accepted ? 0 : 1;
  }

  HeadTracker tracker;
  if (!tracker.init(calib, xform, set, &err)) {
    std::fprintf(stderr, "rastreador: %s\n", err.c_str());
    return 1;
  }
  if (pedidoSintetico && mono) {
    std::fprintf(stderr, "--synthetic tests the geometry of the two views: it cannot be used with --mono yes\n");
    return 1;
  }
  if (!repetir.empty()) {
    std::ifstream ft(repetir + "/tiempos.txt");
    std::vector<double> tiempos;
    for (double tt; ft >> tt;) tiempos.push_back(tt);
    if (tiempos.empty()) {
      std::fprintf(stderr, "--repeat: no timestamps in %s/tiempos.txt\n", repetir.c_str());
      return 1;
    }
    FILE *csv = csvRuta.empty() ? nullptr : std::fopen(csvRuta.c_str(), "w");
    if (csv) csvCabecera(csv);
    int validas = 0, conCara = 0;
    for (size_t n = 0; n < tiempos.size(); n++) {
      char nombre[32];
      std::snprintf(nombre, sizeof nombre, "/%06zu.jpg", n);
      std::ifstream fc(repetir + nombre, std::ios::binary);
      const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(fc)), std::istreambuf_iterator<char>());
      std::vector<uint8_t> left, right;
      int vw = 0, vh = 0;
      std::string why;
      TrackSample sample;
      if (!bytes.empty() &&
          HeadTracker::decodeFrame(bytes.data(), bytes.size(), 1280, 480, true, left, right, vw, vh, &why)) {
        tracker.fijarReloj(tiempos[n]);
        tracker.process(left.data(), right.data(), vw, vh, sample, &why);
      }
      if (sample.detected) conCara++;
      if (sample.accepted && !sample.predicted) validas++;
      if (csv) csvLinea(csv, tiempos[n], sample);
    }
    if (csv) std::fclose(csv);
    std::printf("%zu cuadros repetidos, %d con cara, %d poses validas\n", tiempos.size(), conCara, validas);
    return 0;
  }
  if (hasFlag(argc, argv, "--synthetic")) {
    /* A known 3D point is compressed into the two views and returned through the whole chain: that way it is seen whether
       the geometry and the signs add up without a camera. */
    const double puntos[][3] = {{0, 0, 600},  {0, 0, 500},   {0, 0, 700},  {30, 0, 600},
                                {-30, 0, 600}, {0, 30, 600}, {0, -30, 600}, {60, 0, 600},
                                {-60, 0, 600}, {0, 60, 600}, {0, -60, 600}, {0, 0, 900}};
    std::printf("punto pedido (mm)        pixeles izq/der                recuperado (mm)        panel (cm)\n");
    for (const auto &p : puntos) {
      double px[4];
      if (!tracker.projectPoint(p, px, &err)) {
        std::fprintf(stderr, "proyeccion: %s\n", err.c_str());
        return 1;
      }
      tracker.reset();
      TrackSample sample;
      tracker.submitEyes(px, sample, &err);
      std::printf("(%7.1f %7.1f %7.1f)  (%7.1f,%7.1f) (%7.1f,%7.1f)  (%7.1f %7.1f %7.1f)  (%6.2f %6.2f %6.2f)  %.3f px %s\n",
                  p[0], p[1], p[2], px[0], px[1], px[2], px[3], sample.eyeMillimetres[0],
                  sample.eyeMillimetres[1], sample.eyeMillimetres[2], sample.panelCentimetres[0],
                  sample.panelCentimetres[1], sample.panelCentimetres[2], sample.reprojectionPx,
                  sample.accepted ? "" : (sample.reason.empty() ? "descartada" : sample.reason.c_str()));
    }
    return 0;
  }

  if (dev.empty() && !pickCameraDevice(dev, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  Camera cam;
  if (!cam.open(dev, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("energia      %s\n", Camera::powerState(dev).c_str());
  if (!cam.lastNote().empty()) std::printf("             %s\n", cam.lastNote().c_str());
  struct Intento {
    int w, h, fps;
    const char *fourcc;
  };
  Intento listaEstereo[] = {{1280, 480, 60, "MJPG"}, {1280, 480, 15, "YUYV"}, {640, 480, 30, "YUYV"}};
  Intento listaMono[] = {{1280, 720, 30, "MJPG"}, {640, 480, 30, "MJPG"}, {640, 480, 60, "MJPG"},
                         {640, 480, 30, "YUYV"}, {320, 240, 30, "YUYV"}};
  const Intento *intentos = mono ? listaMono : listaEstereo;
  const size_t cuenta = mono ? sizeof listaMono / sizeof listaMono[0] : sizeof listaEstereo / sizeof listaEstereo[0];
  bool listo = false;
  for (size_t numero = 0; numero < cuenta && !listo; numero++) {
    const Intento &it = intentos[numero];
    if (cam.setFormat(it.w, it.h, it.fourcc, it.fps, &err)) {
      std::printf("camara       %s %dx%d %s @ %d\n", dev.c_str(), it.w, it.h, it.fourcc, it.fps);
      listo = true;
      break;
    }
    std::fprintf(stderr, "aviso: %dx%d %s no fue posible (%s)\n", it.w, it.h, it.fourcc, err.c_str());
  }
  if (!listo) return 1;
  if (!cam.start(&err)) {
    std::fprintf(stderr, "arranque del flujo: %s\n", err.c_str());
    return 1;
  }
  const int segundos = atoi(flag(argc, argv, "--seconds").c_str());
  const int segundosLimite = segundos > 0 ? segundos : 20;
  const int mostrarCada = std::max(1, atoi(flag(argc, argv, "--every").c_str()) ? atoi(flag(argc, argv, "--every").c_str()) : 15);
  auto t0 = std::chrono::steady_clock::now();
  int leidos = 0, aceptados = 0;
  int sinCara = 0, ojosMal = 0, geoMal = 0, porRealce = 0;
  FILE *csvVivo = csvRuta.empty() ? nullptr : std::fopen(csvRuta.c_str(), "w");
  if (csvVivo) csvCabecera(csvVivo);
  std::ofstream tiemposGrabados;
  if (!grabar.empty()) tiemposGrabados.open(grabar + "/tiempos.txt");
  bool dumpHecho = false;
  double marcaCuadro = -10.0;   /* the last raw frame that was stored for the view */
  while (true) {
    const auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration<double>(now - t0).count() >= (double)segundosLimite) break;
    const uint8_t *data = nullptr;
    size_t size = 0;
    std::string why;
    if (!cam.read(&data, &size, 2000, &why)) {
      std::fprintf(stderr, "lectura: %s\n", why.c_str());
      break;
    }
    leidos++;
    const double tCuadro = std::chrono::duration<double>(now - t0).count();
    if (!grabar.empty() && cam.mjpeg()) {
      char nombre[32];
      std::snprintf(nombre, sizeof nombre, "/%06d.jpg", leidos - 1);
      std::ofstream fc(grabar + nombre, std::ios::binary);
      fc.write((const char *)data, (std::streamsize)size);
      tiemposGrabados << std::fixed << tCuadro << "\n";
    }
    std::vector<uint8_t> left, right;
    /* the probing leaves the last raw frame in the same place as the viewer (camara.jpg), so the window's camera sheet has
       something to show without having to put up the overlay or open the monitor's camera twice */
    const double vistos = std::chrono::duration<double>(now - t0).count();
    if (vistos - marcaCuadro >= 2.0) {
      marcaCuadro = vistos;
      std::string errVista;
      if (!ajuste::escribirCamaraVista(std::vector<uint8_t>(data, data + size), &errVista))
        std::fprintf(stderr, "aviso: %s\n", errVista.c_str());
    }
    int vw = 0, vh = 0;
    bool dec = false;
    if (mono) {
      dec = HeadTracker::decodeMono(data, size, cam.width(), cam.height(), cam.mjpeg(), left, &why);
      vw = cam.width();
      vh = cam.height();
    } else {
      dec = HeadTracker::decodeFrame(data, size, cam.width(), cam.height(), cam.mjpeg(), left, right, vw,
                                     vh, &why);
    }
    if (!dec) {
      cam.release();
      std::fprintf(stderr, "decodificacion: %s\n", why.c_str());
      continue;
    }
    const uint8_t *lp = left.data(), *rp = right.data();
    /* --dump-raw: notes the FIRST live frame even if there is no face, to compare the frame that arrives through V4L2
       with the same frame saved to disk */
    if (!volcar.empty() && (leidos == 1 || leidos == 30)) {
      double brillo = 0, saturados = 0;
      HeadTracker::brilloDeVista(left.data(), vw, vh, &brillo, &saturados);
      std::printf("cuadro %-4d %zu bytes, vista %dx%d, mjpeg=%d, brillo %.1f, saturados %.1f%%\n",
                  leidos, size, vw, vh, cam.mjpeg() ? 1 : 0, brillo, saturados);
      std::string d3;
      const std::string png = volcar + "." + std::to_string(leidos) + ".png";
      if (HeadTracker::saveAnnotated(lp, rp, vw, vh, set, png, &d3))
        std::printf("anotado vivo %s\n", png.c_str());
      else
        std::fprintf(stderr, "volcar: %s\n", d3.c_str());
      const std::string crudo = volcar + "." + std::to_string(leidos) + ".jpg";
      std::ofstream flujo(crudo, std::ios::binary);
      flujo.write((const char *)data, (std::streamsize)size);
      std::printf("crudo vivo   %s\n", crudo.c_str());
      /* A/B inside the same process: the SAME frame, through the file's path */
      TrackSample muestra2;
      std::string info2;
      if (HeadTracker::describeStill(crudo, set, volcar + "." + std::to_string(leidos) + ".anot.jpg",
                                     tracker, &muestra2, &info2))
        std::printf("via archivo  %s\n", info2.c_str());
      else
        std::printf("via archivo  fallo: %s\n", info2.c_str());
    }
    TrackSample sample;
    if (mono)
      tracker.processMono(lp, vw, vh, sample, &why);
    else
      tracker.process(lp, rp, vw, vh, sample, &why);
    if (csvVivo) csvLinea(csvVivo, tCuadro, sample);
    if (sample.accepted && !sample.predicted) aceptados++;
    if (!sample.detected) {
      if (sample.reason == "sin cara") sinCara++;
      else if (sample.eyesRejected) ojosMal++;
      else geoMal++;
    }
    if (sample.enhanced) porRealce++;
    if (!dump.empty() && !dumpHecho && sample.detected && !mono) {
      std::string d2;
      if (HeadTracker::saveAnnotated(lp, rp, vw, vh, set, dump, &d2))
        std::printf("anotado      %s\n", dump.c_str());
      else
        std::fprintf(stderr, "anotado: %s\n", d2.c_str());
      dumpHecho = true;
    }
    cam.release();
    if (leidos % mostrarCada == 0) {
      std::string detalle;
      if (mono)
        detalle = sample.faceWidthPx > 0 ? "cara " + std::to_string((int)sample.faceWidthPx) + " px" : "sin cara";
      else {
        char ipd[32];
        std::snprintf(ipd, sizeof ipd, "ipd %5.1f", sample.ipdMillimetres);
        detalle = ipd;
      }
      std::printf("cara %s  panel %7.2f %7.2f %7.2f cm  %-14s  error %4.2f px  %5.1f ms  %s\n",
                  sample.detected ? "si " : "no ", sample.panelCentimetres[0],
                  sample.panelCentimetres[1], sample.panelCentimetres[2], detalle.c_str(),
                  sample.reprojectionPx, sample.latencyMs,
                  sample.accepted ? (sample.predicted ? "mantenida" : "valida")
                                  : (sample.reason.empty() ? "sin usar" : sample.reason.c_str()));
      std::fflush(stdout);
    }
  }
  cam.stop();
  if (csvVivo) std::fclose(csvVivo);
  std::printf("%d fotogramas leidos, %d poses validas\n", leidos, aceptados);
  std::printf("careos       sin cara %d, cara descartada por los ojos %d, geometria rechazada %d"
              " (a las %d las saco el reintento con CLAHE)\n",
              sinCara, ojosMal, geoMal, porRealce);
  return aceptados > 0 ? 0 : 1;
}
#endif

static int cmdScaler(int argc, char **argv) {
  std::string what = argc > 0 ? argv[0] : "off";
  std::string dev = flag(argc, argv, "--dev");
  if (dev.empty()) {
    dev = Scaler::findDevice();
    if (dev.empty()) {
      std::fprintf(stderr, "no se encontro el dispositivo scaler (buscado por vendor GCREADER)\n");
      return 1;
    }
  }
  Scaler sc;
  if (!sc.open(dev)) {
    std::fprintf(stderr, "%s\n", sc.lastError().c_str());
    return 1;
  }
  bool on = what == "on";
  int status = -1, host = -1;
  bool ok = sc.set3d(on, &status, &host);
  std::printf("scaler %s sobre %s: %s (status=%d host=%d)\n", on ? "on" : "off", dev.c_str(),
              ok ? "ok" : "fallo", status, host);
  if (!ok) std::fprintf(stderr, "%s\n", sc.lastError().c_str());
  return ok ? 0 : 1;
}

/* (v1.65) `ctl edgesync [on|off|status]`: EdgeSync, the lights under the screen following the picture. It goes over DDC/CI
   (ddc.h); `estado` only reads. on and off also leave it written in serve.conf (`edgesync = si|no`), which is what the service looks
   at to set it again: with `--no-save` it is only sent to the monitor. */
static int cmdEdgeSyncVigia(int argc, char **argv);   /* the service's part, alone: below, next to it */
static int cmdEdgeSync(int argc, char **argv) {
  const std::string que = argc > 0 && argv[0][0] != '-' ? strLower(argv[0]) : std::string("status");
  if (que == "watch") return cmdEdgeSyncVigia(argc - 1, argv + 1);
  const std::string dev = flag(argc, argv, "--dev");
  auto pinta = [](const ddc::luces::Estado &e) {
    std::printf("  DDC/CI bus   : %s\n", e.bus.c_str());
    std::printf("  orders       : %s (0xEB = 0x%02X)\n", e.habilitado ? "enabled" : "not enabled", e.modo & 0xff);
    std::printf("  light        : %s\n", e.luz ? "on" : "off");
    std::printf("  EdgeSync     : %s (0xF8 = 0x%02X)\n", e.sincronia ? "on" : "off", e.crudo & 0xff);
    if (e.efecto >= 0) std::printf("  effect       : %d%s\n", e.efecto, e.efecto == 3 ? " (static)" : "");
    if (e.color >= 0) std::printf("  colour       : %d\n", e.color);
  };
  std::string err;
  ddc::luces::Estado e;
  if (que == "status") {
    if (!ddc::luces::leerEstado(e, &err, dev)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    pinta(e);
    return 0;
  }
  const bool encender = que == "on";
  if (!encender && que != "off") {
    std::printf("usage: spatialhub ctl edgesync [on|off|status|watch] [--dev /dev/i2c-N] [--no-save]\n");
    return 2;
  }
  std::string hecho;
  const bool ok = ddc::luces::edgeSync(encender, &e, &err, &hecho, dev);
  if (!ok) {
    std::fprintf(stderr, "%s\n", err.c_str());
    if (!e.bus.empty()) pinta(e);
    return 1;
  }
  std::printf("EdgeSync %s%s\n", encender ? "on" : "off",
              hecho.empty() ? " (it already was)" : (" · sent: " + hecho).c_str());
  pinta(e);
  if (!hasFlag(argc, argv, "--no-save")) {
    if (!ajuste::fijarEnServeConf("edgesync", encender ? "si" : "no", &err))
      std::fprintf(stderr, "[edgesync] in the monitor yes, but serve.conf could not be written: %s\n", err.c_str());
    else
      std::printf("it stays written in serve.conf (edgesync = %s)\n", encender ? "si" : "no");
  }
  return 0;
}

static int cmdIr(int argc, char **argv) {
  std::string what = argc > 0 ? argv[0] : "on";
  std::string dev = flag(argc, argv, "--dev");
  if (dev.empty()) {
    auto devs = IrCam::findDevices();
    if (devs.empty()) {
      std::fprintf(stderr, "the monitor's camera was not found (looked for USB %s)\n", supported::cameraIds().c_str());
      return 1;
    }
    dev = devs.front();
    std::fprintf(stderr, "usando %s\n", dev.c_str());
  }
  /* This camera's UVC control endpoint only answers after authenticating the lens. */
  {
    Lens lens;
    std::string port = Lens::findPort();
    if (!port.empty() && lens.open(port)) {
      if (!lens.authenticated() && !lens.authenticate())
        std::fprintf(stderr, "aviso: auth de lente fallo (%s); el IR puede no responder\n",
                     lens.lastError().c_str());
    }
  }
  IrCam cam;
  if (!cam.open(dev)) {
    std::fprintf(stderr, "%s\n", cam.lastError().c_str());
    return 1;
  }
  /* The IR illuminator needs no order: the camera turns it on by itself when it sends video. The control we tried (unit 3,
     selector 2 of the XU) makes the UVC control endpoint stop answering (timeout -110) and then S_FMT / STREAMON return EIO
     until the monitor's USB is unplugged. That is why it is only sent if asked for explicitly with --unit and --sel. */
  const std::string unitS = flag(argc, argv, "--unit"), selS = flag(argc, argv, "--sel"),
                      bytesS = flag(argc, argv, "--bytes");
  if (unitS.empty() || selS.empty()) {
    std::printf("ir %s: no enviado a proposito\n", what.c_str());
    std::printf("  la unidad 3 no responde a GET_LEN y el puerto de control se bloquea; la camara\n");
    std::printf("  ya enciende el IR sola al mandar video.\n");
    std::printf("  para experimentar: ctl ir %s --unit N --sel N [--bytes 01]\n", what.c_str());
    return 0;
  }
  const int unit = atoi(unitS.c_str()), sel = atoi(selS.c_str());
  std::vector<uint8_t> payload = bytesS.empty() ? std::vector<uint8_t>{(uint8_t)(what == "off" ? 0 : 1)}
                                                : unhex(bytesS);
  if (payload.empty()) {
    std::fprintf(stderr, "--bytes vacio\n");
    return 2;
  }
  const bool ok = cam.setCur(unit, sel, payload);
  std::printf("ir %s (unidad %d selector %d): %s\n", what.c_str(), unit, sel, ok ? "ok" : "fallo");
  if (!ok) std::fprintf(stderr, "%s\n", cam.lastError().c_str());
  return ok ? 0 : 1;
}

#ifdef HAVE_CAPTURE
/* Chooses the window to capture: --uuid's one or, if it was not given, the first full-screen one. */
static bool pickWindow(int argc, char **argv, std::string &uuid, WindowInfo &win, bool &haveWin) {
  uuid = flag(argc, argv, "--uuid");
  haveWin = false;
  if (!uuid.empty()) return true;
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return false;
  }
  wm.settle();
  std::vector<std::string> ownAppIds;
  for (const auto &window : wm.windows())
    if (hubidentity::isAppId(window.appId)) ownAppIds.push_back(window.appId);
  if (!wm.fullscreenCandidate(win, ownAppIds)) {
    std::fprintf(stderr, "No fullscreen window found. List windows with `spatialhub ctl windows` and pass --uuid.\n");
    return false;
  }
  uuid = win.uuid;
  haveWin = true;
  std::printf("ventana: %s | %s | %ux%u uuid=%s\n", win.appId.c_str(), win.title.c_str(), win.w, win.h,
              uuid.c_str());
  return true;
}
#endif

static int cmdCapture(int argc, char **argv) {
#ifndef HAVE_CAPTURE
  (void)argc; (void)argv;
  std::fprintf(stderr, "compilado sin soporte de captura (hace falta libpipewire-0.3 y plasma-wayland-protocols)\n");
  return 1;
#else
  std::string out = flag(argc, argv, "--out");
  if (out.empty()) out = "captura.png";
  int secs = 4;
  std::string sd = flag(argc, argv, "--seconds");
  if (!sd.empty()) secs = std::atoi(sd.c_str());

  std::string uuid;
  WindowInfo win;
  bool haveWin = false;
  if (!pickWindow(argc, argv, uuid, win, haveWin)) return 1;

  std::string err;
  WindowCapture cap;
  std::string cls = flag(argc, argv, "--class");
  if (!cls.empty()) cap.setStreamClass(cls);
  if (!cap.start(uuid, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("pidiendo el flujo de la ventana...\n");
  for (int i = 0; i < secs * 2; ++i) {
    struct pollfd pfd{cap.fd(), POLLIN, 0};
    poll(&pfd, 1, 500);
    cap.pump();
    std::printf("%s\n", cap.describe().c_str());
    std::fflush(stdout);
    if (cap.framesFlowing()) break;
  }
  std::vector<uint8_t> px;
  int w = 0, h = 0, stride = 0;
  if (!cap.copyFrame(px, w, h, stride)) {
    std::fprintf(stderr, "han llegado %llu fotogramas pero no se pueden leer con la CPU: %s\n",
                  static_cast<unsigned long long>(cap.frameCount()), cap.lastError().c_str());
    std::fprintf(stderr, "prueba `ctl capture-gl`, que usa el fotograma directamente en la GPU\n");
    cap.stop();
    return 1;
  }
  std::printf("fotograma: %dx%d paso %d (%zu bytes)\n", w, h, stride, px.size());
  if (haveWin && win.w && w && (static_cast<int>(win.w) != w || static_cast<int>(win.h) != h))
    std::printf("(ojo: la ventana mide %ux%u)\n", win.w, win.h);
#ifndef HAVE_PNG
  std::fprintf(stderr, "sin libpng: no se puede guardar el PNG\n");
  cap.stop();
  return 0;
#else
  std::vector<uint8_t> rgba(px.size());
  for (size_t i = 0; i + 3 < px.size(); i += 4) {
    rgba[i] = px[i + 2];
    rgba[i + 1] = px[i + 1];
    rgba[i + 2] = px[i];
    rgba[i + 3] = px[i + 3];
  }
  if (!glPngSave(out, w, h, rgba.data())) {
    std::fprintf(stderr, "no se pudo escribir %s\n", out.c_str());
    cap.stop();
    return 1;
  }
  std::printf("guardado %s\n", out.c_str());
#endif
  cap.stop();
  return 0;
#endif
}

#ifdef HAVE_CAPTURE
/* Test of the GPU's path: captures the window, imports the DMA-BUF as an OpenGL texture and dumps it to PNG. It serves to
   check that the compositor and the driver cooperate. */
static int cmdCaptureGl(int argc, char **argv) {
  std::string uuid;
  WindowInfo win;
  bool haveWin = false;
  if (!pickWindow(argc, argv, uuid, win, haveWin)) return 1;
  std::string out = flag(argc, argv, "--out");
  if (out.empty()) out = "captura-gl.png";
  int secs = 4;
  std::string sd = flag(argc, argv, "--seconds");
  if (!sd.empty()) secs = std::atoi(sd.c_str());

  if (!glfwInit()) {
    std::fprintf(stderr, "glfwInit fallo\n");
    return 1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
#ifdef GLFW_WAYLAND_APP_ID
  glfwWindowHintString(GLFW_WAYLAND_APP_ID, hubidentity::kAppId);
#endif
  GLFWwindow *winGl = glfwCreateWindow(320, 240, "SpatialHub OpenGL diagnostics", nullptr, nullptr);
  if (!winGl) {
    std::fprintf(stderr, "no se pudo crear el contexto OpenGL\n");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(winGl);
  std::printf("GL: %s | %s\n", reinterpret_cast<const char *>(glGetString(GL_VENDOR)),
              reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
  if (flag(argc, argv, "--verbose") == "1" || hasFlag(argc, argv, "--verbose")) {
    std::string glx;
    GLint nExt = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &nExt);
    for (GLint i = 0; i < nExt; ++i) {
      const char *e = reinterpret_cast<const char *>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
      if (e) glx += std::string(e) + " ";
    }
    std::printf("extensiones GL (%d): %s\n", nExt, glx.c_str());
    for (const char *needle : {"GL_OES_EGL_image", "GL_EXT_EGL_image_storage", "GL_OES_EGL_image_external"})
      std::printf("  %s: %s\n", needle, glx.find(needle) != std::string::npos ? "sí" : "no");
    const char *ee = eglQueryString(eglGetCurrentDisplay(), EGL_EXTENSIONS);
    std::string egx = ee ? ee : "";
    for (const char *needle : {"EGL_EXT_image_dma_buf_import", "EGL_EXT_image_dma_buf_import_modifiers",
                               "EGL_EXT_gl_colorspace", "EGL_KHR_image_base"})
      std::printf("  %s: %s\n", needle, egx.find(needle) != std::string::npos ? "sí" : "no");
    std::fflush(stdout);
  }

  GpuImporter imp;
  std::string err;
  if (!imp.init(&err)) {
    std::fprintf(stderr, "importación DMA-BUF no disponible: %s\n", err.c_str());
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
  std::printf("ruta de importación: %s\n", imp.method().c_str());

  WindowCapture cap;
  std::string cls = flag(argc, argv, "--class");
  if (!cls.empty()) cap.setStreamClass(cls);
  if (!cap.start(uuid, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
  std::printf("pidiendo el flujo de la ventana...\n");
  for (int i = 0; i < secs * 2; ++i) {
    struct pollfd pfd{cap.fd(), POLLIN, 0};
    poll(&pfd, 1, 500);
    cap.pump();
    glfwPollEvents();
    if (cap.framesFlowing()) break;
    if (i % 2 == 1) std::printf("%s\n", cap.describe().c_str());
    std::fflush(stdout);
  }
  CapturedFrame cf;
  if (!cap.lastFrame(cf)) {
    std::fprintf(stderr, "no llegó ningún fotograma (%s)\n", cap.lastError().c_str());
    cap.stop();
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
  GpuFrame gf;
  gf.fd = cf.fd;
  gf.w = cf.w;
  gf.h = cf.h;
  gf.stride = cf.stride;
  gf.offset = cf.offset;
  gf.modifier = cf.modifier;
  gf.fourcc = cf.fourcc;
  gf.dmabuf = cf.dmabuf;
  std::printf("fotograma: %dx%d paso %d fd %d modificador 0x%llx%s\n", gf.w, gf.h, gf.stride, gf.fd,
              static_cast<unsigned long long>(gf.modifier), gf.dmabuf ? "" : " (memoria compartida)");

  GLuint tex = imp.upload(gf, &err);
  if (!tex) {
    std::fprintf(stderr, "no se pudo importar: %s\n", err.c_str());
    cap.stop();
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
  std::printf("textura OpenGL %u importada\n", tex);
  std::vector<uint8_t> rgba;
  if (!glImportReadback(tex, gf.w, gf.h, rgba, &err)) {
    std::fprintf(stderr, "no se pudo leer la textura: %s\n", err.c_str());
    cap.stop();
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
#ifdef HAVE_PNG
  if (!glPngSave(out, gf.w, gf.h, rgba.data())) {
    std::fprintf(stderr, "no se pudo escribir %s\n", out.c_str());
    cap.stop();
    glfwDestroyWindow(winGl);
    glfwTerminate();
    return 1;
  }
  std::printf("guardado %s (%d fotogramas recibidos)\n", out.c_str(), static_cast<int>(cap.frameCount()));
#else
  (void)out;
  std::printf("leídos %zu bytes de la textura (sin libpng no se guarda el PNG)\n", rgba.size());
#endif
  cap.stop();
  glfwDestroyWindow(winGl);
  glfwTerminate();
  return 0;
}
#endif

static int cmdNotify(int argc, char **argv) {
#ifndef HAVE_SDBUS
  (void)argc; (void)argv;
  std::fprintf(stderr, "compilado sin libsystemd (sd-bus): hace falta el paquete systemd-libs\n");
  return 1;
#else
  int waitSecs = 30;
  std::string w = flag(argc, argv, "--wait");
  if (!w.empty()) waitSecs = std::atoi(w.c_str());
  std::string err;
  Notifier n;
  if (!n.open(&err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("portal de avisos: version %u\n", n.version());
  std::vector<std::pair<std::string, std::string>> botones = {
      {"sbs", "3D lado a lado"}, {"tb", "3D arriba/abajo"}, {"conv", "Video normal a 3D"},
      {"flat", "Solo lente"}, {"no", "No"}};
  if (!n.send("odysseyvk-prueba", "Video a pantalla completa detectado",
              "Elige como quieres verlo en el Odyssey 3D", botones, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("aviso enviado; esperando la pulsacion (%d s, Ctrl+C para salir)\n", waitSecs);
  fflush(stdout);
  bool picked = false;
  n.setOnAction([&](const std::string &id, const std::string &action) {
    std::printf("accion: id=%s accion=%s\n", id.c_str(), action.c_str());
    fflush(stdout);
    picked = true;
  });
  for (int i = 0; !picked && i < waitSecs * 4; ++i) {
    struct pollfd pfd{n.fd(), POLLIN, 0};
    poll(&pfd, 1, 250);
    if (pfd.revents & POLLIN) n.process();
  }
  n.remove("odysseyvk-prueba");
  if (!picked) std::printf("no pulso nadie ningun boton\n");
  return picked ? 0 : 3;
#endif
}

static int cmdWindows(int argc, char **argv) {
#ifndef HAVE_WAYLAND_WM
  (void)argc; (void)argv;
  std::fprintf(stderr, "compilado sin soporte de ventanas (hace falta wayland-client y plasma-wayland-protocols)\n");
  return 1;
#else
  bool watch = hasFlag(argc, argv, "--watch");
  std::string err;
  WindowMonitor wm;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  wm.settle();
  std::printf("%-34s  %-20s  %-30s  %-24s  %-17s  %s\n", "uuid", "app_id", "titulo", "estado", "posicion y tamano",
              "pid");
  for (const auto &w : wm.windows()) {
    std::string t = w.title;
    if (t.size() > 28) t = t.substr(0, 27) + "\xe2\x80\xa6";
    char geo[32];
    std::snprintf(geo, sizeof geo, "%5d,%-4d %ux%u", w.x, w.y, w.w, w.h);
    std::printf("%-34s  %-20s  %-30s  %-24s  %-17s  %u\n", w.uuid.c_str(), w.appId.c_str(), t.c_str(),
                WindowInfo::stateList(w.states).c_str(), geo, w.pid);
  }
  WindowInfo cand;
  if (wm.fullscreenCandidate(cand, {}))
    std::printf("\ncandidata a pantalla completa: %s (%s) uuid=%s\n", cand.appId.c_str(), cand.title.c_str(),
                cand.uuid.c_str());
  else
    std::printf("\nno hay ninguna ventana a pantalla completa\n");
  if (!watch) return 0;

  std::printf("\n(vigilando cambios, Ctrl+C para salir)\n");
  std::string prev;
  wm.setOnChange([&]() {
    WindowInfo c;
    std::string now = wm.fullscreenCandidate(c, {}) ? c.uuid : std::string();
    if (now == prev) return;
    prev = now;
    if (now.empty())
      std::printf("[%zu ventanas] ya no hay pantalla completa\n", wm.windows().size());
    else
      std::printf("[%zu ventanas] pantalla completa: %s | %s | uuid=%s\n", wm.windows().size(), c.appId.c_str(),
                  c.title.c_str(), c.uuid.c_str());
    fflush(stdout);
  });
  for (;;) wm.waitAndDispatch(1000);
#endif
}

static int cmdPanel(int argc, char **argv) {
  std::string what = argc > 0 ? argv[0] : "status";
  std::string out = flag(argc, argv, "--output");
  double hz = atof(flag(argc, argv, "--hz").c_str());
  if (hz <= 0) hz = 120.0;
  if (!Panel::available()) {
    std::fprintf(stderr, "kscreen-doctor no esta disponible (hace falta KDE/kscreen)\n");
    return 1;
  }
  if (out.empty()) {
    std::string err;
    auto names = Panel::outputs(&err);
    if (names.empty()) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    out = names.front();
    if (names.size() > 1)
      std::fprintf(stderr, "usando output %s\n", out.c_str());
  }
  PanelState st;
  std::string err;
  if (!Panel::query(out, st, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  if (what == "status") {
    std::printf("output   : %s\n", st.name.c_str());
    std::printf("  modo   : %d (%s)\n", st.modeIndex, st.modeRes.c_str());
    std::printf("  escala : %g\n", st.scale);
    std::printf("  rotacion: %d (%s)\n", st.rotation, rotW(st.rotation));
    if (st.geom)
      std::printf("  sitio  : %d,%d  %dx%d logico\n", st.x, st.y, st.w, st.h);
    std::printf("  vrr    : %s\n", st.vrr.empty() ? "?" : st.vrr.c_str());
    std::printf("  hdr    : %s\n", st.hdr ? "on" : "off");
    std::printf("  modos  : ");
    for (auto &m : st.modes)
      if (m.second.rfind("3840x2160@", 0) == 0) std::printf("%d:%s  ", m.first, m.second.c_str());
    std::printf("\n");
    std::printf("  objetivo: modo %d, escala 1, rotacion none\n", Panel::pickMode(st, hz));
    return 0;
  }
  if (what == "apply") {
    bool dry = hasFlag(argc, argv, "--dry");
    bool sinDespejar = hasFlag(argc, argv, "--no-layout");
    int mode = Panel::pickMode(st, hz);
    /* Clearing: if setting the panel to scale 1 makes its logical area grow on top of the other monitor, that monitor is
       moved in the same atomic order (and its original place is stored). */
    std::vector<Placement> movidas, originales;
    if (!sinDespejar) {
      std::vector<PanelState> todos;
      int nw = 0, nh = 0;
      if (Panel::allOutputs(todos) && Panel::modeSize(st, mode, 1.0, nw, nh)) {
        movidas = Panel::despejar(todos, out, nw, nh);
        for (const Placement &q : movidas) {
          int ox = q.x, oy = q.y;
          for (const PanelState &s : todos)
            if (s.name == q.name && s.geom) {
              ox = s.x; oy = s.y;
              originales.push_back(Placement{s.name, s.x, s.y});
            }
          std::printf("  %s: de %d,%d a %d,%d para no montar %dx%d con el panel nuevo\n", q.name.c_str(),
                      ox, oy, q.x, q.y, nw, nh);
        }
      }
    }
    const PanelBackup backup{st, &originales};
    if (!Panel::apply(out, mode, 1.0, RotNone, true, backup, &err, dry, movidas.empty() ? nullptr : &movidas)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("%s\n", dry ? err.c_str() : "panel aplicado");
    if (!dry) {
      PanelState after;
      if (Panel::query(out, after))
        std::printf("  ahora: %s escala %g rotacion %d (%s)\n", after.modeRes.c_str(), after.scale, after.rotation, rotW(after.rotation));
    }
    return 0;
  }
  if (what == "snapshot") {
    std::string snapPath;
    if (!Panel::saveSnapshot(st, &snapPath, &err)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("estado guardado en %s: modo %d %s, escala %g, rotacion %d (%s)\n", snapPath.c_str(), st.modeIndex,
                st.modeRes.c_str(), st.scale, st.rotation, rotW(st.rotation));
    return 0;
  }
  if (what == "restore") {
    PanelState snap{};
    std::vector<Placement> otras;
    std::string snapPath;
    if (!Panel::loadSnapshot(snap, &snapPath, &err, &otras)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("  instantanea: %s  modo %d %s, escala %g, rotacion %d (%s)\n", snapPath.c_str(), snap.modeIndex,
                snap.modeRes.c_str(), snap.scale, snap.rotation, rotW(snap.rotation));
    for (const Placement &q : otras)
      std::printf("  sitio de origen de %s: %d,%d\n", q.name.c_str(), q.x, q.y);
    if (hasFlag(argc, argv, "--dry")) {
      std::printf("  ejecutaría: kscreen-doctor output.%s.mode.%d output.%s.scale.%g", snap.name.c_str(),
                  snap.modeIndex, snap.name.c_str(), snap.scale);
      if (const char *w = Panel::rotationWord(snap.rotation))
        std::printf(" output.%s.rotation.%s", snap.name.c_str(), w);
      for (const Placement &q : otras)
        std::printf(" output.%s.position.%d,%d", q.name.c_str(), q.x, q.y);
      std::printf("\n");
      return 0;
    }
    if (!Panel::restore(snap, &err, otras.empty() ? nullptr : &otras)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("panel restaurado\n");
    return 0;
  }
  std::fprintf(stderr, "subcomando de panel desconocido: %s\n", what.c_str());
  return 2;
}

/* ---------------- Vulkan tests ---------------- */
/* Checks, without opening a window, whether this GPU can import the DMA-BUF KWin delivers and sample it. It is the step
   that decides how the viewer is ported to Vulkan. */
static int cmdVkProbe(int argc, char **argv) {
  std::string err;
  bool verboso = hasFlag(argc, argv, "--verbose");
  std::string out = flag(argc, argv, "--out");
  bool soloGpu = hasFlag(argc, argv, "--gpu-only");
  int secs = 4;
  if (std::string s = flag(argc, argv, "--seconds"); !s.empty()) secs = std::atoi(s.c_str());

  VkDev dev;
  if (!dev.init({}, &err)) {
    std::fprintf(stderr, "[vulkan] no se pudo crear la instancia: %s\n", err.c_str());
    return 1;
  }
  int gpuElegida = -1;
  if (std::string g = flag(argc, argv, "--gpu"); !g.empty()) gpuElegida = std::atoi(g.c_str());
  if (!dev.createDevice({}, VK_NULL_HANDLE, &err, gpuElegida)) {
    std::fprintf(stderr, "[vulkan] %s\n", err.c_str());
    return 1;
  }
  std::printf("[vulkan] gpu: %s · importación DMA-BUF: %s\n", dev.deviceName().c_str(),
              dev.hasDmaBufImport() ? "sí" : "no");
  std::fflush(stdout);
  if (verboso) {
    std::printf("[vulkan] %s\n", dev.describeModifiers(VK_FORMAT_B8G8R8A8_UNORM).c_str());
    std::printf("[vulkan] %s\n", dev.describeModifiers(VK_FORMAT_R8G8B8A8_UNORM).c_str());
    std::printf("[vulkan] %s\n", dev.describeExternal(VK_FORMAT_B8G8R8A8_UNORM).c_str());
    std::printf("[vulkan] %s\n", dev.describeExternal(VK_FORMAT_R8G8B8A8_UNORM).c_str());
    std::fflush(stdout);
  }
  if (soloGpu) return 0;

#ifndef HAVE_CAPTURE
  (void)out; (void)secs;
  std::fprintf(stderr, "compilado sin soporte de captura: usa --gpu para mirar sólo la GPU\n");
  return 1;
#else
  std::string uuid;
  WindowInfo win;
  bool haveWin = false;
  if (!pickWindow(argc, argv, uuid, win, haveWin)) return 1;

  WindowCapture cap;
  std::string cls = flag(argc, argv, "--class");
  if (!cls.empty()) cap.setStreamClass(cls);
  if (!cap.start(uuid, &err)) {
    std::fprintf(stderr, "[vulkan] %s\n", err.c_str());
    return 1;
  }
  std::printf("[vulkan] pidiendo el flujo de la ventana a KWin...\n");
  std::fflush(stdout);
  for (int i = 0; i < secs * 2; ++i) {
    struct pollfd pfd{cap.fd(), POLLIN, 0};
    poll(&pfd, 1, 500);
    cap.pump();
    if (cap.framesFlowing()) break;
    if (i % 2 == 1) std::printf("%s\n", cap.describe().c_str());
    std::fflush(stdout);
  }
  CapturedFrame cf;
  if (!cap.lastFrame(cf)) {
    std::fprintf(stderr, "[vulkan] no llegó ningún fotograma: %s\n", cap.lastError().c_str());
    cap.stop();
    return 1;
  }
  GpuFrame gf;
  gf.fd = cf.fd;
  gf.w = cf.w;
  gf.h = cf.h;
  gf.stride = cf.stride;
  gf.offset = cf.offset;
  gf.modifier = cf.modifier;
  gf.fourcc = cf.fourcc;
  gf.dmabuf = cf.dmabuf;

  std::string info;
  std::vector<uint8_t> rgba;
  bool ok = vkProbeFrame(dev, gf, rgba, info, &err);
  cap.stop();
  std::printf("%s", info.c_str());
  if (!ok) {
    std::fprintf(stderr, "[vulkan] %s\n", err.c_str());
    return 1;
  }
  /* summary to know whether there really is an image (not all black) */
  unsigned long sumR = 0, sumG = 0, sumB = 0;
  int muestras = 0;
  for (size_t i = 0; i + 3 < rgba.size(); i += 4 * 97) {
    sumR += rgba[i];
    sumG += rgba[i + 1];
    sumB += rgba[i + 2];
    muestras++;
  }
  if (muestras)
    std::printf("promedio muestreado: R %lu G %lu B %lu sobre %d puntos\n", sumR / (unsigned long)muestras,
                sumG / (unsigned long)muestras, sumB / (unsigned long)muestras, muestras);
  if (out.empty()) out = "captura-vk.png";
  if (!glPngSave(out, gf.w, gf.h, rgba.data())) {
    std::fprintf(stderr, "[vulkan] no se pudo escribir %s\n", out.c_str());
    return 1;
  }
  std::printf("guardado %s (%llu fotogramas recibidos)\n", out.c_str(),
              static_cast<unsigned long long>(cap.frameCount()));
  return 0;
#endif
}

/* ---------------- helpers for options and data ---------------- */

/* The panel's correction maps, the two from the same folder. They are from the factory PER UNIT: each G90XF's are written on
   its own assembly line, so the user's come first and then the default ones (calib.h). Without any the weave uses flat ones:
   kFlatCorrA in weave.h. `ownOnly`: not the default ones, which are a G90XF's and are no good for another monitor */
static bool findPanelMaps(const std::string &calibDir, std::string &a, std::string &b, bool ownOnly = false) {
  for (const std::string &d : calibDirs(calibDir)) {
    if (ownOnly && d != calibDir && isDefaultCalib(d)) continue;
    a = d + "/3DStackCorrection_A.png";
    b = d + "/3DStackCorrection_B.png";
    if (fileExists(a) && fileExists(b)) return true;
  }
  a.clear(), b.clear();
  return false;
}

/* A number written with a point or with a comma: in this house both forms are normal and a "0,6" read as 0 would have
   looked as if the new control did nothing. */
static double leerNumero(const char *s) {
  char tmp[64];
  size_t k = 0;
  for (; s[k] && k + 1 < sizeof tmp; k++) tmp[k] = (s[k] == ',') ? '.' : s[k];
  tmp[k] = '\0';
  return std::atof(tmp);
}

static bool parseViewerFlags(int argc, char **argv, ViewerOpts &o) {
  bool enEspera = false;   /* --converter-standby: the network travels, but the converter starts off */
  for (int i = 0; i < argc; i++) {
    std::string a = argv[i];
    auto need = [&](const char *what) {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "falta el valor de %s\n", a.c_str());
        return false;
      }
      return true;
    };
    if (a == "--output") { if (!need("output")) return false; o.output = argv[++i]; }
    else if (a == "--hz") { if (!need("hz")) return false; o.hz = atof(argv[++i]); }
    else if (a == "--w") { if (!need("w")) return false; o.w = atoi(argv[++i]); }
    else if (a == "--h") { if (!need("h")) return false; o.h = atoi(argv[++i]); }
    else if (a == "--windowed") o.windowed = true;
    else if (a == "--no-panel") o.noPanel = true;
    else if (a == "--no-layout") o.noLayout = true;
    else if (a == "--no-mouse-passthrough") o.noPassthrough = true;
    else if (a == "--no-lens") o.noLens = true;
    else if (a == "--no-scaler") o.noScaler = true;
    else if (a == "--2d") { o.no3d = true; o.fmtGiven = true; }
    else if (a == "--tb" || a == "--top-bottom") { o.topBottom = true; o.fmtGiven = true; }
    else if (a == "--sbs" || a == "--side-by-side") o.fmtGiven = true;
    else if (a == "--detect") o.detectar = true;
    else if (a == "--convert") {
      o.conver = true;
      o.fmtGiven = true;   /* the format is already chosen: there is no need to ask again */
    }
    else if (a == "--model") {
      if (i + 1 >= argc) { std::fprintf(stderr, "%s necesita una ruta\n", a.c_str()); return 2; }
      o.modelPath = argv[++i];
      o.conver = true;
    } else if (a == "--video-model") {   /* (v1.16) the videos-only network */
      if (i + 1 >= argc) { std::fprintf(stderr, "%s necesita una ruta\n", a.c_str()); return 2; }
      o.modeloVideo = argv[++i];
    } else if (a == "--alt-model") {
      if (i + 1 >= argc) { std::fprintf(stderr, "%s necesita una ruta\n", a.c_str()); return 2; }
      o.altModel = argv[++i];
      o.conver = true;   /* the other network of the viewer's button 1 / 2 */
    }
    else if (a == "--net-gpu") {
      if (i + 1 >= argc) { std::fprintf(stderr, "%s necesita un numero\n", a.c_str()); return 2; }
      const std::string v = strLower(argv[++i]);
      o.redAuto = v == "auto";   /* (v1.18) the network's card, measured */
      o.convGpu = o.redAuto ? 0 : std::max(0, std::atoi(v.c_str()));
    } else if (a == "--every") {
      if (i + 1 >= argc) { std::fprintf(stderr, "%s necesita un numero\n", a.c_str()); return 2; }
      o.convEach = std::max(1, std::atoi(argv[++i]));
    }
    else if (a == "--ui-scale") {
      if (!need("ui-scale")) return false;
      o.uiScale = (float)std::atof(argv[++i]);
    }
    else if (a == "--no-hud") o.noHud = true;
    else if (a == "--borderless") o.borderless = true;
    else if (a == "--always") o.alwaysRender = true;
    else if (a == "--pos") {
      if (!need("pos")) return false;
      const char *v = argv[++i];
      const char *c = std::strchr(v, ',');
      if (c) { o.posX = std::atoi(v); o.posY = std::atoi(c + 1); }
    }
    else if (a == "--cpu-pattern") o.cpuPattern = true;
    else if (a == "--no-corr") o.noCorr = true;
    else if (a == "--solid") o.solid = true;
    else if (a == "--out") { if (!need("out")) return false; o.outPath = argv[++i]; }
    else if (a == "--dump") { if (!need("dump")) return false; o.dumpPath = argv[++i]; }
    else if (a == "--hwdec") { if (!need("hwdec")) return false; setenv("ODYSSEY_HWDEC", argv[++i], 1); }
    else if (a == "--eye-x") { if (!need("eye-x")) return false; o.eyeX = atof(argv[++i]); }
    else if (a == "--eye-y") { if (!need("eye-y")) return false; o.eyeY = atof(argv[++i]); }
    else if (a == "--eye-z") { if (!need("eye-z")) return false; o.eyeZ = atof(argv[++i]); }
    else if (a == "--track") o.track = true;
    else if (a == "--legacy") o.legado = true;
    else if (a == "--track-fixed") o.trackFixed = true;
    else if (a == "--track-flip-x") o.trackFlipX = true;
    else if (a == "--track-flip-y") o.trackFlipY = true;
    else if (a == "--track-dev") { if (!need("track-dev")) return false; o.trackDevice = argv[++i]; }
    else if (a == "--track-model") { if (!need("track-model")) return false; o.trackModel = argv[++i]; }
    else if (a == "--track-calib-dir") { if (!need("track-calib-dir")) return false; o.trackCalibDir = argv[++i]; }
    else if (a == "--track-offset-x") { if (!need("track-offset-x")) return false; o.trackOffsetX = atof(argv[++i]); }
    else if (a == "--track-offset-y") { if (!need("track-offset-y")) return false; o.trackOffsetY = atof(argv[++i]); }
    else if (a == "--track-offset-z") { if (!need("track-offset-z")) return false; o.trackOffsetZ = atof(argv[++i]); }
    else if (a == "--track-score") { if (!need("track-score")) return false; o.trackScore = (float)atof(argv[++i]); }
    else if (a == "--track-smoothing") { if (!need("track-smoothing")) return false; o.trackSmoothing = atof(argv[++i]); }
    else if (a == "--track-mono") {
      if (!need("track-mono")) return false;
      const std::string v = argv[++i];
      if (v == "yes" || v == "1") o.trackMono = 1;
      else if (v == "no" || v == "0") o.trackMono = 0;
      else if (v == "auto") o.trackMono = -1;
      else { std::fprintf(stderr, "--track-mono takes yes, no or auto\n"); return false; }
    }
    else if (a == "--track-fov") { if (!need("track-fov")) return false; o.trackCampo = atof(argv[++i]); }
    else if (a == "--track-face") { if (!need("track-face")) return false; o.trackCara = atof(argv[++i]); }
    else if (a == "--text-on-panel") {
      if (!need("text-on-panel")) return false;
      const std::string v = argv[++i];
      if (v == "yes" || v == "1") o.textoPanel = 1;
      else if (v == "no" || v == "0") o.textoPanel = 0;
      else if (v == "auto") o.textoPanel = -1;
      else { std::fprintf(stderr, "--text-on-panel takes yes, no or auto\n"); return false; }
    }
    else if (a == "--align") { if (!need("align")) return false; o.align = atof(argv[++i]); }
    else if (a == "--pitch") { if (!need("pitch")) return false; o.pitch = atof(argv[++i]); }
    else if (a == "--filter") { if (!need("filter")) return false; o.filtro = atof(argv[++i]); }
    else if (a == "--planes") { if (!need("planes")) return false; o.planos = (float)leerNumero(argv[++i]); }
    else if (a == "--samples") { if (!need("samples")) return false; o.muestras = (int)leerNumero(argv[++i]); }
    else if (a == "--fixed-map") { if (!need("fixed-map")) return false; o.mapaFijo = argv[++i]; }
    else if (a == "--support-plane") { if (!need("support-plane")) return false; o.apoyo = leerNumero(argv[++i]); }
    else if (a == "--relief") { if (!need("relief")) return false; o.relieve = (int)leerNumero(argv[++i]); }
    else if (a == "--calib-dir") { if (!need("calib-dir")) return false; o.corrDir = argv[++i]; }
    else if (a == "--dump-follow") o.dumpKeep = true;
    else if (a == "--uuid") { if (!need("uuid")) return false; o.captureUuid = argv[++i]; }
    else if (a == "--remember") {
      if (!need("remember")) return false;
      const std::string par = argv[++i];
      const size_t dd = par.rfind(':');
      if (dd != std::string::npos) o.recordarApp = par.substr(0, dd), o.recordarModo = par.substr(dd + 1);
    }
    else if (a == "--remembered") o.recordado = true;
    else if (a == "--converter-standby") enEspera = true;
    else if (a == "--no-smoothing") o.suavizado = false;
    else if (a == "--auto-smoothing") o.suavizadoAuto = true;
    else if (a == "--smooth") {
      /* smoothed split video: one of its two images and the converter's relief */
      o.suave = true;
      o.conver = true;
      o.fmtGiven = true;
    }
    else if (a == "--seconds") { if (!need("seconds")) return false; o.segundos = atoi(argv[++i]); }
    else if (a == "--help" || a == "-h") { std::fputs(kUsage, stdout); exit(0); }
    else if (!a.empty() && a[0] == '-') { std::fprintf(stderr, "opcion desconocida: %s\n", a.c_str()); return false; }
    else if (o.file.empty()) o.file = a;
    else { std::fprintf(stderr, "solo se admite un archivo; ignorando %s\n", a.c_str()); }
  }
  if (o.track && o.trackModel.empty()) o.trackModel = defaultModelPath();
#ifdef HAVE_OPENCV
  facewatch::setModel(o.trackModel.empty() ? defaultModelPath() : o.trackModel);   /* (2.7.9) «Caras con detalle» */
#endif
  /* `--model` and `--alt-model` turn the converter on by themselves (it is what whoever writes them by hand expects). The
     service passes them with split video too, so that the pill's normal video button opens serve.conf's network, and there
     the converter has to wait off. */
  if (enEspera) o.conver = false;
  /* `calib = DIR` in serve.conf with the folder gone is no reason not to start: there are the others */
  if (!findPanelMaps(o.corrDir, o.corrA, o.corrB, !pantallas::monitorOf(o.output)->correctionMaps) && !o.noCorr)
    std::fprintf(stderr, "[correccion] no correction maps: flat ones are used\n");
  if (!o.corrA.empty() && !o.corrB.empty() && !o.noCorr) {
    /* the correction maps are a serial number: saying where they came from is the only way to see whose they are */
    std::printf("[correccion] from %s and %s%s\n", o.corrA.c_str(), o.corrB.c_str(),
                isDefaultCalib(o.corrA.substr(0, o.corrA.rfind('/'))) ? " (the default ones)" : "");
  }
  return true;
}

/* ---------------- the lattice's attributes (to validate the model) ---------------- */

/* ---------------- barra-detect: the player's bar in a split video ----------------- The same the viewer does every four
   frames, but with captures in files: each PNG is reduced to 518 x 518 as the card reduces it (one point per cell,
   interpolated: without averaging) and goes through the detector, in order and with a tenth of a second between one and the
   next, to see the memory too (two analyses to set the band, half a second to remove it). `--rows` shows the residue of
   each row of the top and bottom areas. */
static int cmdBarra(int argc, char **argv) {
  bool filas = false;
  std::vector<std::string> fotos;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--rows") filas = true;
    else if (!a.empty() && a[0] != '-') fotos.push_back(a);
  }
  if (fotos.empty()) {
    std::fprintf(stderr, "usage: spatialhub player-bar-detect [--rows] FRAME.png [OTHER.png ...]\n");
    return 2;
  }
  DetectorBarra detector;
  const int lado = 518;
  std::vector<uint8_t> chica((size_t)lado * lado * 4u);
  double t = 0.0;
  for (const std::string &f : fotos) {
    int w = 0, h = 0;
    std::vector<uint8_t> px;
    if (!pngLoadRGBA(f, w, h, px) || w < 64 || h < 64) {
      std::fprintf(stderr, "no se pudo leer %s\n", f.c_str());
      return 1;
    }
    for (int y = 0; y < lado; y++)
      for (int x = 0; x < lado; x++) {
        const float fx = ((float)x + 0.5f) / (float)lado * (float)w - 0.5f, fy = ((float)y + 0.5f) / (float)lado * (float)h - 0.5f;
        const int x0 = std::max(0, std::min(w - 1, (int)std::floor(fx))), y0 = std::max(0, std::min(h - 1, (int)std::floor(fy)));
        const int x1 = std::min(w - 1, x0 + 1), y1 = std::min(h - 1, y0 + 1);
        const float tx = std::max(0.0f, fx - (float)x0), ty = std::max(0.0f, fy - (float)y0);
        for (int c = 0; c < 4; c++) {
          const float a = (float)px[((size_t)y0 * w + x0) * 4u + c] * (1.0f - tx) + (float)px[((size_t)y0 * w + x1) * 4u + c] * tx;
          const float b = (float)px[((size_t)y1 * w + x0) * 4u + c] * (1.0f - tx) + (float)px[((size_t)y1 * w + x1) * 4u + c] * tx;
          chica[((size_t)y * lado + x) * 4u + c] = (uint8_t)std::lround(a * (1.0f - ty) + b * ty);
        }
      }
    DetectorBarra::Medida med;
    const auto antes = std::chrono::steady_clock::now();
    const Filas2D r = detector.analizar(chica.data(), lado, lado, t, &med);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - antes).count();
    t += 0.1;
    std::printf("%s (%dx%d): %.2f ms · centro %.1f · umbral %.1f · %s · abajo %d filas (max %.0f) · arriba %d filas (max %.0f)"
                "  ->  en 2D: abajo %.1f %% · arriba %.1f %%\n", f.c_str(), w, h, ms, med.centro, med.umbral,
                med.dividido ? "dividido" : "NO dividido", med.filasAbajo, med.maxAbajo, med.filasArriba, med.maxArriba,
                100.0 * r.abajo, 100.0 * r.arriba);
    {
      /* and how far the video itself separates its two images, in millimetres of this panel (59.8 cm) */
      const auto t0 = std::chrono::steady_clock::now();
      const Separacion sp = medirSeparacion(chica.data(), lado, lado);
      const double msSep = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      if (sp.valida)
        std::printf("    separacion del video (%.2f ms, %d bloques): normal %+.1f mm · lo mas cercano %+.1f mm · lo mas "
                    "lejano %+.1f mm\n", msSep, sp.bloques, 598.0 * sp.normal, 598.0 * sp.cerca, 598.0 * sp.lejos);
      else
        std::printf("    separacion del video: sin bloques que casen (%d)\n", sp.bloques);
    }
    if (filas) {
      const std::vector<float> res = residuoPorFila(chica.data(), lado, lado, 4);
      for (int y = 0; y < lado; y++)
        if (res[(size_t)y] >= 0.0f && (y < lado * 16 / 100 || y >= lado * 74 / 100))
          std::printf("  fila %3d (%.1f %%)  %6.1f %s\n", y, 100.0 * y / lado, res[(size_t)y],
                      res[(size_t)y] > med.umbral ? "<--" : "");
    }
  }
  return 0;
}

/* ---------------- texto-detect: adjusting the signs' support without sitting in front ----------- The viewer detects the
   areas that are text to rest them on the screen's plane (so that the subtitles do not slide when the head moves). To see
   what it is detecting, it is given the small photo the viewer itself dumps with --volcado (-chico.ppm) and, if the effect
   is wanted, the map of the same frame (-profundidad.pgm). It writes the detection grid and the rested map. */
static bool leerPpm(const std::string &ruta, int &w, int &h, std::vector<uint8_t> &rgb, std::string *err) {
  FILE *f = std::fopen(ruta.c_str(), "rb");
  if (!f) {
    if (err) *err = "no se pudo abrir " + ruta;
    return false;
  }
  int maxv = 0;
  if (std::fscanf(f, "P6 %d %d %d", &w, &h, &maxv) != 3 || w <= 0 || h <= 0 || maxv != 255) {
    std::fclose(f);
    if (err) *err = "no es un PPM binario (P6) de 8 bits: " + ruta;
    return false;
  }
  std::fgetc(f);   /* the only space that goes after the maximum */
  rgb.assign((size_t)w * (size_t)h * 3, 0);
  const size_t leido = std::fread(rgb.data(), 1, rgb.size(), f);
  std::fclose(f);
  if (leido != rgb.size()) {
    if (err) *err = "el PPM esta truncado: " + ruta;
    return false;
  }
  return true;
}

static bool leerPgm(const std::string &ruta, int &w, int &h, std::vector<uint8_t> &g, std::string *err) {
  FILE *f = std::fopen(ruta.c_str(), "rb");
  if (!f) {
    if (err) *err = "no se pudo abrir " + ruta;
    return false;
  }
  int maxv = 0;
  if (std::fscanf(f, "P5 %d %d %d", &w, &h, &maxv) != 3 || w <= 0 || h <= 0 || maxv != 255) {
    std::fclose(f);
    if (err) *err = "no es un PGM binario (P5) de 8 bits: " + ruta;
    return false;
  }
  std::fgetc(f);
  g.assign((size_t)w * (size_t)h, 0);
  const size_t leido = std::fread(g.data(), 1, g.size(), f);
  std::fclose(f);
  if (leido != g.size()) {
    if (err) *err = "el PGM esta truncado: " + ruta;
    return false;
  }
  return true;
}

static void escribirPgm(const std::string &ruta, int w, int h, const std::vector<uint8_t> &g) {
  FILE *f = std::fopen(ruta.c_str(), "wb");
  if (!f) {
    std::fprintf(stderr, "no se pudo escribir %s\n", ruta.c_str());
    return;
  }
  std::fprintf(f, "P5\n%d %d\n255\n", w, h);
  std::fwrite(g.data(), 1, g.size(), f);
  std::fclose(f);
  std::printf("escrito %s\n", ruta.c_str());
}

/* Looking at the TWO PLANES of a stored depth map, without sitting in front of the panel. The viewer dumps each frame's map
   with `--dump /ruta` (it ends in -profundidad.pgm), so with this it is seen where the background and the foregrounds fall,
   how many points go to each sheet and, if it is given several maps in a row, how much flicker there is from one frame to
   the next (the "change of side": points that in one pass are on the front sheet and in the next go back). The sheets'
   positions are followed here just as in the viewer, so that what is measured looks like what really happens in the
   film. */
static int cmdPlanos(int argc, char **argv) {
  float dureza = 0.6f;
  int muestras = 0;
  bool hist = false;
  std::string out;
  std::vector<std::string> ficheros;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--hardness" && i + 1 < argc) dureza = (float)leerNumero(argv[++i]);
    else if (a == "--samples" && i + 1 < argc) muestras = (int)leerNumero(argv[++i]);
    else if (a == "--out" && i + 1 < argc) out = argv[++i];
    else if (a == "--hist") hist = true;
    else if (a == "--help" || a == "-h") {
      std::printf("spatialhub depth-planes MAP.pgm [MAP2.pgm ...] [--hardness 0,6] [--samples 1] "
                  "[--out lamina.pgm] [--hist]\n");
      return 0;
    } else ficheros.push_back(a);
  }
  if (ficheros.empty()) {
    std::fprintf(stderr, "usage: spatialhub depth-planes MAP.pgm [MAP2.pgm ...] [--hardness 0,6] [--samples 1] "
                         "[--out lamina.pgm] [--hist]\n");
    return 2;
  }
  float pAtras = -1.0f, pDelante = -1.0f;   /* positions followed, as in DepthNet */
  char bufTmp[64];
  std::vector<uint8_t> bandaAnterior;
  int wAnt = 0, hAnt = 0;
  double sumaCambio = 0.0;
  int conCambio = 0;
  for (size_t f = 0; f < ficheros.size(); f++) {
    int w = 0, h = 0;
    std::vector<uint8_t> g;
    std::string err;
    if (!leerPgm(ficheros[f], w, h, g, &err)) {
      std::fprintf(stderr, "%s: %s\n", ficheros[f].c_str(), err.c_str());
      return 1;
    }
    const int n = w * h;
    std::vector<float> m((size_t)n);
    for (int i = 0; i < n; i++) m[(size_t)i] = (float)g[(size_t)i] / 255.0f;
    const Planos visto = buscarPlanos(m.data(), n);
    if (hist) {
      int hist2[32] = {0};
      for (int i = 0; i < n; i++) hist2[(int)(m[(size_t)i] * 31.99f)]++;
      int maximo = 1;
      for (int i = 0; i < 32; i++) maximo = std::max(maximo, hist2[i]);
      for (int i = 0; i < 32; i++) {
        const int barras = (int)(40.0 * (double)hist2[i] / (double)maximo);
        std::printf("  %.2f-%.2f |%.*s %d\n", (float)i / 32.0f, (float)(i + 1) / 32.0f, barras,
                    std::string((size_t)barras, '#').c_str(), hist2[i]);
      }
    }
    if (!visto.valido) {
      std::printf("[planos] %d de %d · %d x %d · un solo plano claro: se deja el relieve continuo\n",
                  (int)f + 1, (int)ficheros.size(), w, h);
      pAtras = -1.0f, pDelante = -1.0f;
      bandaAnterior.clear();
      continue;
    }
    if (pAtras < 0.0f || std::fabs(visto.fondo - pAtras) >= 0.15f ||
        std::fabs(visto.frente - pDelante) >= 0.15f) {
      pAtras = visto.fondo;
      pDelante = visto.frente;
    } else {
      pAtras += (visto.fondo - pAtras) * 0.08f;
      pDelante += (visto.frente - pDelante) * 0.08f;
    }
    /* which sheet each point goes to: the cut falls right in the middle of the two positions, which is also where the soft
       strip of `aplicarPlanos` crosses */
    const float medio = 0.5f * (pAtras + pDelante);
    std::vector<uint8_t> banda((size_t)n);
    for (int i = 0; i < n; i++) banda[(size_t)i] = m[(size_t)i] > medio ? 1 : 0;
    float cambio = 0.0f;
    if (bandaAnterior.size() == banda.size() && w == wAnt && h == hAnt) {
      int flips = 0;
      for (int i = 0; i < n; i++) flips += banda[(size_t)i] != bandaAnterior[(size_t)i];
      cambio = (float)flips / (float)n;
      sumaCambio += cambio;
      conCambio++;
    }
    bandaAnterior = std::move(banda);
    wAnt = w, hAnt = h;
    Planos seguidas;
    seguidas.valido = true;
    seguidas.fondo = pAtras;
    seguidas.frente = pDelante;
    const float fraccion = aplicarPlanos(m.data(), n, seguidas, dureza, muestras);
    std::printf("[planos] %d de %d · %d x %d · atras %.3f · delante %.3f · separacion %.3f · "
                "%.1f%% del cuadro por delante · cambio de bando %.1f%%%s\n",
                (int)f + 1, (int)ficheros.size(), w, h, pAtras, pDelante, pDelante - pAtras,
                100.0f * fraccion, 100.0f * cambio,
                muestras >= 1 ? (char *)(std::snprintf(bufTmp, sizeof bufTmp, " · %d muestra%s "
                                                       "intermedia%s", muestras, muestras > 1 ? "s" : "",
                                        muestras > 1 ? "s" : ""), bufTmp) : "");
    if (hist) {
      /* the histogram AFTER squashing: there the plateaus (the step's peaks) are seen against the continuous ramp, which is
         what `--samples` is asked about */
      int hist2[32] = {0};
      for (int i = 0; i < n; i++) {
        const float v = m[(size_t)i] < 0.0f ? 0.0f : (m[(size_t)i] > 1.0f ? 1.0f : m[(size_t)i]);
        hist2[(int)(v * 31.99f)]++;
      }
      int maximo = 1;
      for (int i = 0; i < 32; i++) maximo = std::max(maximo, hist2[i]);
      std::printf("  despues de aplastar (dureza %.2f, %d muestra%s):\n", dureza, muestras,
                  muestras > 1 ? "s" : "");
      for (int i = 0; i < 32; i++) {
        if (hist2[i] == 0) continue;
        const int barras = (int)(40.0 * (double)hist2[i] / (double)maximo);
        std::printf("  %.2f-%.2f |%.*s %d\n", (float)i / 32.0f, (float)(i + 1) / 32.0f, barras,
                    std::string((size_t)barras, '#').c_str(), hist2[i]);
      }
    }
    if (!out.empty() && f + 1 == ficheros.size()) {
      std::vector<uint8_t> gris((size_t)n);
      for (int i = 0; i < n; i++) {
        const float v = m[(size_t)i] < 0.0f ? 0.0f : (m[(size_t)i] > 1.0f ? 1.0f : m[(size_t)i]);
        gris[(size_t)i] = (uint8_t)(v * 255.0f + 0.5f);
      }
      escribirPgm(out, w, h, gris);
    }
  }
  if (conCambio > 0)
    std::printf("[planos] parpadeo medio de la costura: %.2f%% de los puntos cambian de lamina "
                "cada cuadro (dureza %.2f)\n",
                100.0f * sumaCambio / (float)conCambio, dureza);
  return 0;
}

/* Passing real photos through the depth network and leaving the map in a PGM, without opening the panel. With this the test
   bench of what the converter does with a real film is set up: frames are taken with ffmpeg (`ffmpeg -i pelicula.mkv -vf
   fps=2 cuadro%%04d.png`), they go through here in order and the output is looked at with `spatialhub depth-planes
   cuadro*-mapa.pgm`. The network smooths in time just as in the session, so the sequence behaves as in the film. */
/* Read in glutil.h; it is declared again here so as not to drag the OpenGL headers into this file. Without libpng it
   returns false and that is it. */
bool pngLoadRGBA(const std::string &path, int &w, int &h, std::vector<uint8_t> &rgba);
/* ---- `spatialhub update` (v0.95) ------------------------------------------------------------ Downloads the
   repository's main branch to ~/.local/share/odysseyvk/fuente (git), builds and installs it with the usual install.sh (the
   root part goes through pkexec, which asks for the password in a window), notes down the 3D session there is so that the
   new service reopens it, and restarts the service. It runs apart from it (service::apart: with systemd, in its own unit), so the restart
   does not take it away. Everything it says is left in
   ~/.local/state/odysseyvk/actualizar.log. */
static std::string conCasa(const std::string &ruta) {
  const char *home = std::getenv("HOME");
  return home && *home && ruta.rfind(std::string(home) + "/", 0) == 0 ? "~" + ruta.substr(std::strlen(home)) : ruta;
}
static void avisoEscritorio(const std::string &titulo, const std::string &cuerpo) {
  const pid_t p = ::fork();
  if (p == 0) {
    /* (v1.18) with the current name: SpatialHub, or ShaderHub on a machine without a 3D monitor (marca.h) */
    const bool sin = marca::equipoSin3D();
    ::execlp("notify-send", "notify-send", "-a", marca::nombre(sin), "-i", hubidentity::kAppId, marca::pon(titulo, sin).c_str(),
             marca::pon(cuerpo, sin).c_str(), (char *)nullptr);
    ::_exit(127);
  }
  if (p > 0) {
    int st = 0;
    ::waitpid(p, &st, 0);
  }
}
/* (v1.18) the updater's notices with OdysseyVK's card (Rodolfo: «que la notificación de la app ... también tenga el estilo
   propio»): they are left for the service, which shows them (the «installed» one, the new service on starting). If the
   service is not running or it could not be left, the earlier desktop notification */
static void avisoPropio(const std::string &titulo, const std::vector<std::string> &lineas, int cuenta) {
  const bool sirve = service::active();
  if (sirve && ajuste::pedirAviso(titulo, lineas, cuenta)) return;
  std::string cuerpo;
  for (const std::string &l : lineas) cuerpo += (cuerpo.empty() ? "" : " ") + l;
  avisoEscritorio(titulo, cuerpo);
}
/* (3.0.2) a plugin update that waited because the viewer or a game was using the plugin (plugin_updates.h), installed right
   before the service starts a viewer or `spatialhub game` starts a game: at that moment nothing of theirs maps its folder. No
   network, and nothing when a look is running (it installs it itself) */
static void applyDuePluginUpdates(const char *before) {
  const int held = pluginupdates::lock(false);
  if (held < 0) return;
  for (const pluginupdates::Report &r : pluginupdates::applyDue(ODYSSEYVK_VERSION)) {
    const pluginupdates::State &st = r.state;
    if (r.appliedNow) {
      std::printf("[plugins] %s updated from %s to %s before %s (the previous one is kept: `spatialhub plugin rollback %s`)\n",
                  r.id.c_str(), st.appliedFrom.c_str(), st.applied.c_str(), before, r.id.c_str());
      avisoPropio(idioma::trf("Complemento {} actualizado a {}", {r.id, st.applied}), {}, 8);
    } else if (st.status != "deferred") {
      std::printf("[plugins] %s: the update to %s did not go in before %s: %s %s\n", r.id.c_str(), st.latest.c_str(), before,
                  st.status.c_str(), st.detail.c_str());
    }
  }
  std::fflush(stdout);
  ::close(held);
}
/* (3.0.8) `plugin update ID` while only the viewer holds the plugin: the service is asked to relaunch the viewer
   (pluginupdates::requestViewerRelaunch) and this waits for the answer in update.conf. 0 installed, 3 it waits (no service took
   the request, or a game is on screen), 1 failed */
static int updateThroughViewerRelaunch(const std::string &id) {
  using clock = std::chrono::steady_clock;
  if (!pluginupdates::requestViewerRelaunch(id)) {
    std::printf("[plugins] %s waits for the viewer: could not leave the request for the service\n", id.c_str());
    return 3;
  }
  const std::string request = pluginupdates::relaunchRequestPath();
  const auto start = clock::now();
  bool taken = false;
  for (;;) {
    const double waited = std::chrono::duration<double>(clock::now() - start).count();
    if (!taken && ::access(request.c_str(), F_OK) != 0) {
      taken = true;
      std::printf("[plugins] %s: the service relaunches the viewer to install it\n", id.c_str());
      std::fflush(stdout);
    }
    if (!taken && waited > 8.0) {
      ::unlink(request.c_str());
      std::printf("[plugins] %s waits for the viewer: no service took the request; it is installed when the viewer closes\n", id.c_str());
      return 3;
    }
    if (taken) {
      const pluginupdates::State st = pluginupdates::readState(id);
      if (st.status == "applied") {
        std::printf("[plugins] %s updated from %s to %s (the viewer was relaunched)\n", id.c_str(), st.appliedFrom.c_str(), st.applied.c_str());
        return 0;
      }
      if (st.status == "failed" || st.status == "abi" || st.status == "needs-host") {
        std::printf("[plugins] %s did not update: %s %s\n", id.c_str(), st.status.c_str(), st.detail.c_str());
        return 1;
      }
      if (!st.waitsFor.empty()) {
        std::printf("[plugins] %s waits for the %s to close\n", id.c_str(), st.waitsFor.c_str());
        return 3;
      }
      if (waited > 60.0) {
        std::printf("[plugins] %s: the viewer was not relaunched within a minute; it is installed when it closes\n", id.c_str());
        return 3;
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }
}
/* ---- (v1.18) `spatialhub game -- COMANDO`: the game, with Neural Forge watched ---- Rodolfo: «If a game crashes and
   neural forge is enabled disable it and reslaunch the game». The Integraciones put it in the Steam line of the games with
   Neural Forge (`spatialhub game %command%`): it runs the game and waits for it. If while it ran the card gave an Xid in
   one of its processes (MEASURED on 27 Nov with Stray: Xid 13 «Graphics Exception» and Neural Forge unable to build its
   network, VK_ERROR_DEVICE_LOST, and the game closed after 23 s), it notes Neural Forge as off for that game
   (~/.local/state/odysseyvk/nf-apagado-APPID), says so and opens it again once without it. The next times it goes without
   Neural Forge until it is set again in the game's Integraciones. Other closings (Steam's overlay on leaving, an ordinary
   closing) do not count: only the card's failure, which is what may come from its model */
namespace {
std::string marcaNfApagado(const std::string &appid) { return rutaEstadoOdyssey(("nf-apagado-" + appid).c_str()); }
/* (2.7.2) this launch put both renderers in the game and ours is the one chosen: the launcher hands the game to it (cmdGame's wait) */
static bool g_neuralStartsOurs = false;
void quitarNeuralForge() {
  ::unsetenv("NEURAL_FORGE_ENABLE");
  ::unsetenv("NEURAL_FORGE_TARGET_EXE");
  ::unsetenv("NEURAL_FORGE_OFFLOAD_GPU");
  ::unsetenv("NEURAL_FORGE_OFFLOAD_TRIAL");   /* (2.6.25) goes with the card */
  ::setenv("NEURAL_FORGE_DISABLE", "1", 1);   /* its layer's disable_environment */
}
/* the names (comm, 15 letters as the kernel gives them) of this game's processes: those that carry its SteamAppId */
void nombresDelJuego(const std::string &appid, std::set<std::string> &nombres) {
  /* (1.98) another store's game carries its id in ODYSSEYVK_GAME_ID (stores.h) */
  const std::string marca = (stores::isOther(appid) ? "ODYSSEYVK_GAME_ID=" : "SteamAppId=") + appid;
  DIR *d = ::opendir("/proc");
  if (!d) return;
  while (dirent *e = ::readdir(d)) {
    if (e->d_name[0] < '1' || e->d_name[0] > '9') continue;
    const std::string base = std::string("/proc/") + e->d_name;
    std::string env;
    {
      std::ifstream f(base + "/environ", std::ios::binary);
      env.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
    bool es = false;
    for (size_t i = 0; i < env.size() && !es;) {
      const size_t z = std::min(env.find('\0', i), env.size());
      es = env.compare(i, z - i, marca) == 0;
      i = z + 1;
    }
    if (!es) continue;
    std::string comm;
    if (readSmallFile(base + "/comm", comm)) {
      comm = strTrim(comm);
      if (!comm.empty() && !hubidentity::isProcessName(comm)) nombres.insert(comm);
    }
  }
  ::closedir(d);
}
/* the card's Xid (kernel log) of one of those processes since `desde`; empty if there was none */
std::string xidDelJuego(time_t desde, const std::set<std::string> &nombres) {
  std::string hallado;
  std::stringstream kernel(service::kernelSince((long)(::time(nullptr) - desde) + 1));   /* (v1.95) the journal's, or dmesg's */
  for (std::string l; std::getline(kernel, l);) {
    if (l.find("NVRM: Xid") == std::string::npos) continue;
    for (const std::string &n : nombres)
      if (l.find("name=" + n + ",") != std::string::npos) hallado = strTrim(l);
  }
  return hallado;
}
}  // namespace

/* (3.0.4) the hub's panel is open (its own process): it shows «Cerrar y aplicar» itself */
static bool hubPanelOpen() {
  DIR *d = ::opendir("/proc");
  if (!d) return false;
  bool open = false;
  while (dirent *de = ::readdir(d)) {
    if (de->d_name[0] < '0' || de->d_name[0] > '9') continue;
    std::string comm;
    if (!readSmallFile(std::string("/proc/") + de->d_name + "/comm", comm)) continue;
    comm = strTrim(comm);
    if (comm == "spatialhub-pane" || comm == "odysseyvk-panel") {
      open = true;
      break;
    }
  }
  ::closedir(d);
  return open;
}

/* (v1.25) does this process run inside gamescope? Its environment says so (GAMESCOPE_WAYLAND_DISPLAY) or, if not, one of
   its parents being gamescope (`gamescope ... -- env ... spatialhub game %command%`) */
static bool dentroDeGamescope() {
  if (const char *g = std::getenv("GAMESCOPE_WAYLAND_DISPLAY"); g && *g) return true;
  pid_t p = ::getppid();
  for (int k = 0; k < 8 && p > 1; k++) {
    std::string comm, st;
    if (!readSmallFile("/proc/" + std::to_string((long)p) + "/comm", comm)) break;
    if (strTrim(comm).rfind("gamescope", 0) == 0) return true;
    if (!readSmallFile("/proc/" + std::to_string((long)p) + "/stat", st)) break;
    const size_t fin = st.rfind(')');   /* «pid (comm) state ppid ...»: the name may carry spaces and parentheses */
    long pp = 0;
    char estado = 0;
    if (fin == std::string::npos || std::sscanf(st.c_str() + fin + 1, " %c %ld", &estado, &pp) != 2) break;
    p = (pid_t)pp;
  }
  return false;
}
/* (v1.25) What the Steam line decides about gamescope and MAKO (integ::linea, integ::paraLinea), applied here too, at
   launch: the lines are only written with Steam closed, and the earlier one (gamescope with its WSI layer and with
   ENABLE_MAKO=1 without need) is the one that left Raji and Harold Halibut blank on 29 Nov, with the «pending» mark set
   since 17:55. So it is valid from the game's next start, without closing Steam; and turning the frame generation of a game
   with gamescope on or off is also valid on opening it again */
/* a monitor's size in its own pixels: the mode it has that is nearest to that (KWin says it in the desktop's points and, apart, the scale) */
static gsmode::Size pixelsOf(const std::string &connector, double w, double h) {
  gsmode::Size best{(int)std::lround(w), (int)std::lround(h)};
  std::error_code ec;
  double off = 4.0;
  for (const auto &d : std::filesystem::directory_iterator("/sys/class/drm", ec)) {
    const std::string n = d.path().filename().string();
    const size_t dash = n.find('-');
    std::string modes;
    if (dash == std::string::npos || n.substr(dash + 1) != connector || !readSmallFile(d.path().string() + "/modes", modes)) continue;
    std::istringstream in(modes);
    std::string m;
    while (in >> m) {
      gsmode::Size s;
      if (std::sscanf(m.c_str(), "%dx%d", &s.w, &s.h) != 2) continue;
      for (const gsmode::Size t : {s, gsmode::Size{s.h, s.w}})   /* and turned */
        if (const double d2 = std::max(std::fabs(t.w - w), std::fabs(t.h - h)); d2 < off) off = d2, best = t;
    }
  }
  return best;
}
/* (v1.27) The refresh of the screen the launched game goes to, or 0 if unknown (Rodolfo: «siempre considera el max de cada
   monitor», «en un monitor moderno no me afecta pero en un crt si»). The screen: the one the panel noted when launching it
   (`lanzado-en`, up to 3 minutes before) or, if not, KWin's active one, which is where it opens new windows. Its refresh:
   the one KWin says (over D-Bus, which works inside gamescope too, where there is no other way to ask) */
static double refrescoDeLaPantallaDelJuego(const std::string &appid, std::string *cual, bool *es43, gsmode::Size *size = nullptr, bool pixels = false) {
  std::string conector;
  if (const auto target = handover::launchTarget(); target && target.game == appid)
    conector = target.outputIdentity.empty() ? target.output :
        pantallas::resolveGameDisplay(target.output, target.outputIdentity, pantallas::lista());
  const char *qd = "qdbus6";
  std::string out;
  if (runCapture("command -v qdbus6 >/dev/null 2>&1 && echo si || echo no", out) != 0 || strTrim(out) != "si") qd = "qdbus";
  /* (2.6.12) with SpatialHub's KWin rule (integ::gamescopePlacementRule), gamescope opens on the monitor chosen for games,
     wherever KWin's active output is: its size is that one's */
  if (conector.empty()) {
    out.clear();
    if (runCapture("kreadconfig6 --file kwinrulesrc --group spatialhub-gamescope --key positionrule 2>/dev/null", out) == 0 &&
        strTrim(out) == "3")
      conector = integ::gameDisplayConnector();
  }
  if (conector.empty()) {
    out.clear();
    if (runCapture(std::string(qd) + " org.kde.KWin /KWin org.kde.KWin.activeOutputName 2>/dev/null", out) == 0) conector = strTrim(out);
  }
  if (conector.empty()) return 0.0;
  out.clear();
  if (runCapture(std::string(qd) + " org.kde.KWin /KWin org.kde.KWin.supportInformation 2>/dev/null", out) != 0) return 0.0;
  /* «Name: DP-7» and, some lines later, «Refresh Rate: 74959» (millihertz) */
  std::istringstream in(out);
  std::string l;
  bool esta = false;
  int logicalW = 0, logicalH = 0;
  while (std::getline(in, l)) {
    l = strTrim(l);
    if (l.rfind("Name:", 0) == 0) esta = strTrim(l.substr(5)) == conector;
    else if (esta && l.rfind("Geometry:", 0) == 0) {   /* «Geometry: 2560,0,2048x1536»: its aspect ratio */
      int gx = 0, gy = 0, gw = 0, gh = 0;
      if (std::sscanf(l.c_str() + 9, " %d,%d,%dx%d", &gx, &gy, &gw, &gh) == 4 && gh > 0) {
        if (es43) *es43 = gw * 10 < gh * 15;
        logicalW = gw, logicalH = gh;
        if (size) *size = {gw, gh};
      }
    } else if (esta && size && pixels && logicalW > 0 && l.rfind("Scale:", 0) == 0) {   /* only a native line goes in pixels: the service does the rest in points */
      if (const double k = std::atof(l.c_str() + 6); k > 0.2) *size = pixelsOf(conector, logicalW * k, logicalH * k);
    } else if (esta && l.rfind("Refresh Rate:", 0) == 0) {
      if (cual) *cual = conector;
      return std::atof(l.c_str() + 13) / 1000.0;
    }
  }
  return 0.0;
}

static void arreglarEntornoDelJuego(const std::string &appid, char *const *argv) {
  const bool gs = dentroDeGamescope();
  const integ::Estado e = integ::cargar();
  /* (v1.49) frame generation as this game was left, off until it is turned on in it (fg_memory.h), before the game starts:
     from its first frame and, with gamescope, so that MAKO only goes in with it on (further below) */
  std::string exeFg = appid.empty() ? std::string() : mako::exeDeJuego(appid, integ::exeDe(e, appid));
  if (exeFg.empty()) exeFg = fgmem::exeOfCommand(argv);
  /* (3.1.2) the game's own executable, so the layer tells it from the launchers and helpers the same line starts
     (capa/process_role.h). Not when what was found is itself a launcher (the command's first program may be one) */
  const bool exeIsGame = !exeFg.empty() && !procrole::classify({exeFg}, "").helper;
  if (exeIsGame && !std::getenv("SPATIALHUB_GAME_EXE")) ::setenv("SPATIALHUB_GAME_EXE", procrole::baseName(exeFg).c_str(), 1);
  /* (v1.53) x0: its profile, ready before it starts (not in a game with an anticheat); ODYSSEYVK_MAKO_X0=0, as before */
  const char *x0e = std::getenv("ODYSSEYVK_MAKO_X0");
  /* (2.6.17) with Weft as this game's model (weft_profile.h) the frames are generated in the viewer, and MAKO does not go into
     the game at all, not even asleep in x0: what MAKO's layer does to a game's swapchain under gamescope (its clash with
     gamescope's WSI layer and with explicit sync) cannot happen where it is not loaded */
  /* (2.7.5) a game with no Weft line of its own gets Weft in x0; (3.0.12) or the games' default model (fg_defaults.h) */
  const bool weftGame = weftprofile::makoStaysOut(exeFg);
  /* (2.6.17) ONE decision for everything below (launch_decision.h, the one the Steam line is made with): whether MAKO goes in,
     generating or asleep, and which way the game presents inside gamescope. With what is in effect NOW, as the line is only
     written with Steam closed: who generates this game's frames as it was left (Weft's choice; MAKO's, fg_memory.h, which is
     what its profile is about to say), Neural Forge as it will really go (not after a crash turned it off), gamescope's HDR,
     and what the game's own variables say about gamescope's layer, which rules */
  const bool installed = mako::instalado();
  const integ::Ajustes settings = integ::efectivo(e, appid);
  const auto setting = [&](const char *k) { const auto it = settings.find(k); return it == settings.end() ? std::string() : it->second; };
  /* (3.0.6) options of this game that break each other (option_conflicts.h): what this launch keeps is the side the runtime always
     kept; said here, as the hub greys the other one */
  {
    optconflict::State s = optconflict::gameState(e, appid);
    for (const optconflict::Clash &c : optconflict::resolve(s))
      if (c.rule->kind == optconflict::kExcludes || c.inactive == optconflict::kLegacyCard)
        std::fprintf(stderr, "[conflicts] Game %s: %s and %s break each other (%s); %s is kept and %s is inactive\n", appid.c_str(),
                     optconflict::nameOf(c.kept), optconflict::nameOf(c.inactive), c.rule->id, optconflict::nameOf(c.kept), optconflict::nameOf(c.inactive));
  }
  /* (2.6.31) SpatialHub's own neural rendering in this game (launch_decision.h, ownNeural), as Efectos › Renderizado neuronal
     says NOW (the line is only written with Steam closed): its variables go in and Neural Forge's switch comes out, never
     both in one game. It needs our layer in the game (ODYSSEYVK=1) and the plugin installed; where it cannot run, the launch
     stays as it was. Before the decision below, which asks whether Neural Forge goes in */
  {
    const char *nf = std::getenv("NEURAL_FORGE_ENABLE"), *layer = std::getenv("ODYSSEYVK"), *layerOff = std::getenv("ODYSSEYVK_DISABLE");
    const std::string library = neuralown::installedLibrary();
    launchdecision::OwnNeuralInput own;
    own.pluginInstalled = !library.empty() && layer && std::strcmp(layer, "1") == 0 && !(layerOff && std::strcmp(layerOff, "1") == 0);
    own.chosen = neuralown::read(appid).enabled;
    own.anticheat = !integ::sinCapa(appid).empty();
    own.neuralForge = (nf && std::strcmp(nf, "1") == 0) || neuralown::read(appid).forge;   /* (2.7.2) or chosen through the live switch */
    /* (2.7.2) both in the game, to switch between them while it runs (neural_switch.h): where both are installed and the
       game uses either, unless `neural_live_switch = no`, or Neural Forge was taken out of this game after a crash */
    {
      const auto conf = ajuste::leerServeConf();
      const auto it = conf.find("neural_live_switch");
      own.liveSwitch = it == conf.end() || it->second != "no";
      own.forgeInstalled = !nfctl::cli().empty();   /* its command line is how it is switched, and comes with its layer */
      own.forgeBlocked = !appid.empty() && fileExists(marcaNfApagado(appid));
    }
    const launchdecision::OwnNeuralDecision d = launchdecision::ownNeural(own);
    g_neuralStartsOurs = d.both && d.startsOurs;
    if (d.both) {
      ::setenv(launchdecision::ownNeuralVariable(), "1", 1);
      ::setenv(launchdecision::ownNeuralSwitchVariable(), "1", 1);
      ::setenv("NEURAL_FORGE_ENABLE", "1", 1);
      /* (3.1.2) Neural Forge's layer leaves every process but its target out of its session: without a target named, the
         game's launcher (REDlauncher.exe) had its instance raised to Vulkan 1.3 and the layer active. Its own target first */
      if (const char *t = std::getenv("NEURAL_FORGE_TARGET_EXE"); !(t && *t)) {
        std::string target = appid.empty() ? std::string() : integ::exeDe(e, appid);
        if (target.empty() && exeIsGame) target = procrole::baseName(exeFg);
        if (!target.empty()) {
          ::setenv("NEURAL_FORGE_TARGET_EXE", target.c_str(), 1);
          std::fprintf(stderr, "[spatialhub] Game %s: Neural Forge's target is %s, so its layer leaves the launchers out\n", appid.c_str(), target.c_str());
        }
      }
      std::fprintf(stderr, "[spatialhub] Game %s: Neural Forge and SpatialHub's own neural rendering both go in, one acting at a time (%s starts; "
                           "switched while the game runs from Efectos, or `spatialhub neural switch`)\n",
                   appid.c_str(), d.startsOurs ? "SpatialHub's" : "Neural Forge");
    } else if (d.on) {
      ::setenv(launchdecision::ownNeuralVariable(), "1", 1);
      if (d.neuralForgeOut) ::unsetenv("NEURAL_FORGE_ENABLE");
      std::fprintf(stderr, "[spatialhub] Game %s: SpatialHub's own neural rendering goes in%s (%s; settings %s)%s\n", appid.c_str(),
                   d.armed ? ", armed with its model off (turned on live from Efectos)" : "", library.c_str(), neuralown::configPath().c_str(),
                   d.neuralForgeOut ? "; Neural Forge stays out of this game, never both" : "");
    }
    /* (2.7.9) «Detalle donde miras» following the head: somebody must measure it while the game runs. A 3D session's viewer does
       (it writes the headshare); else `headstream --share`, which lets the camera go as soon as a viewer wants it, and ends with this
       launcher. The 3D monitor's camera where there is one, else the webcam the user allowed (the panel writes `head` only then) */
    /* (2.7.9) the monitor the game goes to, for its own foveation (neural_fovea.h): the one the panel noted when launching it,
       else the monitor chosen for games, else the 3D monitor. SpatialHub's layer reads [default@KEY] and [<appid>@KEY] by it */
    std::string screenKey, connector;
    std::vector<pantallas::Pantalla> displays;
    if (d.on || d.both) {
      displays = pantallas::lista();
      if (const auto target = handover::launchTarget(); target && target.game == appid)
        connector = target.outputIdentity.empty() ? target.output : pantallas::resolveGameDisplay(target.output, target.outputIdentity, displays);
      if (connector.empty()) connector = integ::gameDisplayConnector();
      if (!connector.empty()) screenKey = pantallas::keyOf(connector, displays);
      if (!screenKey.empty()) {
        std::string fallback = screenKey;
        for (const pantallas::Pantalla &p : displays)
          if (p.clase == pantallas::Con3D) {
            fallback = pantallas::keyOf(p.conector, displays);
            break;
          }
        neuralfovea::migrate(fallback);
        ::setenv("SPATIALHUB_SCREEN", screenKey.c_str(), 1);
        std::fprintf(stderr, "[spatialhub] Game %s: goes to monitor %s (%s): its foveation is that monitor's\n", appid.c_str(), connector.c_str(), screenKey.c_str());
      }
      /* (3.0) the card that monitor hangs from (neural_offload.h): with the game drawn on another one («Tarjeta de render»), the
         plugin's Automatic leaves the network to the viewer on this card, where the frame arrives anyway. Only where the viewer
         has the plugin's module to take it */
      if (const std::string display = pciDeConector(connector); !display.empty() && !neuralviewer::installedModule().empty()) {
        ::setenv("SPATIALHUB_DISPLAY_PCI", display.c_str(), 1);
        const integ::Estado e = integ::cargar();
        const std::string drawn = integ::renderCard(integ::efectivo(e, appid));
        if (!drawn.empty() && drawn != display)
          std::fprintf(stderr, "[spatialhub] Game %s: drawn on %s and shown by %s: its neural rendering on Automatic goes to the viewer there\n", appid.c_str(),
                       drawn.c_str(), display.c_str());
      }
    }
    /* (3.0.6) «Tu cabeza» only where a camera can follow it, as the hub shows it (foveaCamera: the 3D monitor's own, or a webcam the
       user allowed for this screen). Without one the area follows the motion (neuralfovea::followOf) and no headstream is started:
       before, a stored «Tu cabeza» started one that found no camera */
    /* (3.0.22) the game's own screen: on the 3D monitor its camera (a webcam stands in when it does not answer, as in the
       viewer); on any other screen only the webcam the user allowed there, whose geometry is that screen's */
    const pantallas::Pantalla *gameScreen = nullptr;
    for (const pantallas::Pantalla &p : displays)
      if (!connector.empty() && p.conector == connector) gameScreen = &p;
    const bool onThe3D = gameScreen ? gameScreen->clase == pantallas::Con3D : pantallas::hay3D(displays.empty() ? pantallas::lista() : displays);
    const neuralfovea::Settings gameFovea = neuralfovea::readScope("app:" + appid, screenKey);
    const bool headCamera = onThe3D || gameFovea.webcam;
    if ((d.on || d.both) && neuralfovea::wantsHead(appid, screenKey) && !headCamera)
      std::fprintf(stderr, "[spatialhub] Game %s: «Detalle donde miras» follows the motion: no 3D monitor and no webcam allowed, so no headstream\n",
                   appid.c_str());
    if ((d.on || d.both) && headCamera && neuralfovea::wantsHead(appid, screenKey)) {
      std::string panel;
      {
        std::string text;
        neuralown::readFile(neuralown::configPath(), &text);
        for (const std::string &name : {std::string("default"), neuralfovea::onMonitor("default", screenKey), appid, neuralfovea::onMonitor(appid, screenKey)})
          for (const neuralown::Section &sec : neuralown::sections(text))
            if (sec.name == name)
              for (const auto &[k, v] : sec.lines)
                if (k == "foveated_panel_cm") panel = v;
      }
      const bool webcam = !onThe3D;
      float w = 0.0f, h = 0.0f;
      std::sscanf(panel.c_str(), "%f %f", &w, &h);
      if (!(w > 0.0f && h > 0.0f) && gameScreen) {   /* (3.0.22) never set: the screen's own size, as the panel shows it */
        const double pitch = gameScreen->edidPitch > 0.0 ? gameScreen->edidPitch : gameScreen->row ? gameScreen->row->pxPcm : 0.0;
        w = (float)(pitch * gameScreen->ancho), h = (float)(pitch * gameScreen->alto);
      }
      /* (3.0.22) the webcam chosen for this screen (Avanzado › «Webcam»), else the first one */
      const std::string device = webcam ? Camera::webcamByName(gameFovea.webcamName) : std::string();
      const pid_t head = ::fork();
      if (head == 0) {
        const std::string self = rutaProgramaPrincipal();
        const std::string ws = std::to_string(w), hs = std::to_string(h);
        const int null = ::open("/dev/null", O_RDWR);
        if (null >= 0) ::dup2(null, 0), ::dup2(null, 1);
        std::vector<const char *> args = {self.c_str(), "headstream", "--share", "--panel-cm", ws.c_str(), hs.c_str()};
        if (webcam) args.push_back("--webcam");
        if (!device.empty()) args.push_back("--dev"), args.push_back(device.c_str());
        args.push_back(nullptr);
        ::execv(self.c_str(), (char *const *)args.data());
        ::_exit(127);
      }
      std::fprintf(stderr, "[spatialhub] Game %s: «Detalle donde miras» follows the head: headstream --share (%s) measures it while no viewer does\n",
                   appid.c_str(), webcam ? (device.empty() ? "a webcam" : device.c_str()) : "the monitor's camera, a webcam if it does not answer");
    } else if (own.chosen && !(d.on || d.both)) {
      std::fprintf(stderr, "[spatialhub] Game %s: SpatialHub's own neural rendering is chosen but does not go in: %s\n", appid.c_str(),
                   own.anticheat ? "the game has an anticheat" : library.empty() ? "its plugin is not installed" : "SpatialHub's layer is off for this game");
    }
  }
  launchdecision::Input in;
  {
    const mako::Perfil p = installed && !exeFg.empty() ? mako::leer(exeFg) : mako::Perfil{};
    const char *nf = std::getenv("NEURAL_FORGE_ENABLE");
    in.generator = launchdecision::generatorOf(weftGame, installed, !appid.empty() && fgmem::choiceOf(exeFg) == 1, p.modelo == "lossless-scaling");
    in.insideGamescope = gs;
    in.hdrGamescope = gs && setting("hdr_gamescope") == "1";
    in.neuralForge = nf && std::strcmp(nf, "1") == 0 && !(!appid.empty() && fileExists(marcaNfApagado(appid)));
    in.anticheat = !integ::sinCapa(appid).empty();
    in.makoInstalled = installed;
    in.asleepAllowed = !(x0e && x0e[0] == '0');
    in.said = gs ? integ::wsiSaid(settings) : launchdecision::Said::Nothing;
    /* (3.0.4) lsfg-vk turned on by the game's own variables, in what is kept or in what the Steam line carried */
    const char *lsfgOn = std::getenv("ENABLE_LSFG"), *lsfgProcess = std::getenv("LSFG_PROCESS");
    in.lsfgVk = integ::ownLsfgVk(settings) || (lsfgOn && launchdecision::enablesLsfgVk("ENABLE_LSFG", lsfgOn)) ||
                (lsfgProcess && launchdecision::enablesLsfgVk("LSFG_PROCESS", lsfgProcess));
  }
  const launchdecision::Decision d = launchdecision::decide(in);
  /* (3.0.4) the WSI variables only where MAKO or lsfg-vk generates in the game (launchdecision::wsiWordKept). A Steam line
     written before (they are only rewritten with Steam closed) is mended here. MEASURED on 6 Dec 2026: NINJA GAIDEN 2 Black
     outside gamescope with ENABLE_GAMESCOPE_WSI=1 got zenity's «Gamescope WSI Layer Error» and a white window at 0 fps */
  if (!gs)
    for (const char *name : {"ENABLE_GAMESCOPE_WSI", "DISABLE_GAMESCOPE_WSI", "__NV_DISABLE_EXPLICIT_SYNC"})
      if (std::getenv(name) && !launchdecision::wsiWordKept(d, false, name)) {
        std::fprintf(stderr, "[launch] Game %s: %s left out: outside gamescope, and gamescope's WSI variables only go with MAKO or lsfg-vk generating in the game\n",
                     appid.c_str(), name);
        ::unsetenv(name);
        integ::ponerMarca();   /* its Steam line is written again when Steam closes */
      }
  std::fprintf(stderr, "[spatialhub] Game %s (%s): frames generated by %s; MAKO %s%s\n", appid.c_str(), exeFg.c_str(), launchdecision::name(in.generator),
               d.makoLoaded ? (d.x0 ? "loaded, asleep (x0)" : "loaded") : "stays out",
               !gs ? "" : d.path == launchdecision::Path::Wsi ? "; through gamescope's WSI layer" : "; through gamescope's Xwayland");
  if (installed && !appid.empty()) {
    const std::string exe = exeFg;
    std::string errP;
    if (d.makoLoaded && in.asleepAllowed && !in.anticheat && fgmem::provision(exe, &errP))
      std::fprintf(stderr, "[spatialhub] Game %s (%s): its MAKO profile is ready, in x0\n", appid.c_str(), exe.c_str());
    else if (!errP.empty()) std::fprintf(stderr, "[spatialhub] Game %s (%s): MAKO did not take its profile: %s\n", appid.c_str(), exe.c_str(), errP.c_str());
    const fgmem::Applied a = fgmem::apply(exe);
    if (a.changed)
      std::fprintf(stderr, "[spatialhub] Game %s (%s): frame generation %s, %s\n", appid.c_str(), exe.c_str(), a.on ? "on" : "off",
                   a.choice < 0 ? "nothing was chosen in it and off is the default" : "as it was left");
    else if (!a.err.empty())
      std::fprintf(stderr, "[spatialhub] Game %s (%s): MAKO did not take the frame generation it was left with: %s\n", appid.c_str(), exe.c_str(), a.err.c_str());
  }
  /* Which way the game presents inside gamescope, with its variable (the history of each is in integ::recipe and in
     launch_decision.h). What the Steam line carried for the way it was written for is replaced: (v1.26) gamescope itself sets
     ENABLE_GAMESCOPE_WSI=1 for what it launches, so its being in the environment says nothing; the off variable rules over the
     on one (the layer's disable_environment), so going back to the layer means taking it out */
  if (gs) {
    if (in.said != launchdecision::Said::Nothing && d.ownWsiKept) {
      std::fprintf(stderr, "[spatialhub] Gamescope: keeping the WSI settings from the launch options\n");
    } else if (d.path == launchdecision::Path::Wsi) {
      /* (2.6.32) the game's own way to Xwayland, overruled by Weft or Neural Forge (launch_decision.h): a Steam line written
         before is mended here too. Gamescope sets ENABLE_GAMESCOPE_WSI=1 for what it launches: anything else was the game's */
      if (in.said != launchdecision::Said::Nothing) {
        std::fprintf(stderr, "[launch] Game %s: its own DISABLE_GAMESCOPE_WSI or ENABLE_GAMESCOPE_WSI is ignored: only MAKO or lsfg-vk generating in "
                             "the game takes it through gamescope's Xwayland\n", appid.c_str());
        if (const char *on = std::getenv("ENABLE_GAMESCOPE_WSI"); on && std::strcmp(on, "1") != 0) ::setenv("ENABLE_GAMESCOPE_WSI", "1", 1);
      }
      std::fprintf(stderr, "[spatialhub] Gamescope: the game presents through gamescope's WSI layer with __NV_DISABLE_EXPLICIT_SYNC=1 (%s)\n",
                   in.generator == launchdecision::Generator::Weft ? "Weft generates from the capture" : in.neuralForge ? "Neural Forge"
                   : in.hdrGamescope ? "gamescope's HDR" : "nothing generates in the game");
      ::unsetenv("DISABLE_GAMESCOPE_WSI");
      ::setenv("__NV_DISABLE_EXPLICIT_SYNC", "1", 1);
    } else {
      std::fprintf(stderr, "[spatialhub] Gamescope: the game presents through Xwayland with DISABLE_GAMESCOPE_WSI=1%s\n",
                   launchdecision::generatesInGame(in) ? " (MAKO or lsfg-vk generates in it, and never goes with gamescope's WSI layer)" : "");
      ::setenv("DISABLE_GAMESCOPE_WSI", "1", 1);
    }
    if (d.notes & launchdecision::kNeuralForgeStarvedOnXwayland)
      std::fprintf(stderr, "[spatialhub] Gamescope: Neural Forge through Xwayland was measured at 2-3 captured frames per second in one game. "
                           "Weft generates in the viewer and keeps the WSI layer\n");
    if (d.notes & launchdecision::kHdrLostOnXwayland)
      std::fprintf(stderr, "[spatialhub] Gamescope: its HDR needs the WSI layer, so this game goes without it while frames are generated in the game\n");
  }
  /* (3.0.4) the game on the card that shows it, said even when it is the default one, if the computer has another GPU that
     SpatialHub does not offer for games (the processor's). MEASURED on 6 Dec 2026 with NINJA GAIDEN 2 Black (Unreal Engine 5.4,
     D3D12 through vkd3d-proton) outside gamescope: with nothing in its line it tried the RTX 4090, the RTX 5080 and the
     Radeon 610M of the Ryzen 9950X3D and kept the Radeon (SpatialHub's layer log: its last device), drew a white window at
     0 fps and, after about 80 s, amdgpu reset that GPU («ring gfx_0.0.0 timeout ... Process GameThread») and the game
     reported a GPU crash. Raji (Unreal Engine 4) keeps the RTX 4090 with the same three. What the line or the game's own
     variables already say about the card rules */
  if (!std::getenv("DXVK_FILTER_DEVICE_NAME") && !std::getenv("VKD3D_FILTER_DEVICE_NAME") && !std::getenv("MESA_VK_DEVICE_SELECT")) {
    const std::string card = !integ::renderCard(settings).empty() ? integ::renderCard(settings) : integ::pciJuego();
    size_t gpus = 0;
    if (DIR *d = ::opendir("/sys/bus/pci/devices")) {
      while (dirent *de = ::readdir(d)) {
        std::string cls;
        if (de->d_name[0] != '.' && readSmallFile(std::string("/sys/bus/pci/devices/") + de->d_name + "/class", cls) && cls.rfind("0x03", 0) == 0) gpus++;
      }
      ::closedir(d);
    }
    const auto &cards = integ::tarjetasParaJuego();
    if (!card.empty() && gpus > cards.size())
      for (const integ::TarjetaJuego &tj : cards)
        if (tj.pci == card) {
          if (!tj.filtro.empty()) ::setenv("DXVK_FILTER_DEVICE_NAME", tj.filtro.c_str(), 1), ::setenv("VKD3D_FILTER_DEVICE_NAME", tj.filtro.c_str(), 1);
          ::setenv("MESA_VK_DEVICE_SELECT", tj.ids.c_str(), 1);
          std::fprintf(stderr, "[launch] Game %s: on the %s (%s), said outright: this computer has %zu GPUs and a game may take one SpatialHub does not offer\n",
                       appid.c_str(), tj.nombre.c_str(), tj.pci.c_str(), gpus);
          break;
        }
  }
  /* (v1.57) to a 4:3 monitor: the shape that is due inside gamescope (aspect.h), before the game starts, so that it already sees it.
     And, on any, the monitor's resolution if the line says none (integ::isNative) */
  if (gs) {
    const long g = gsmode::gamescopeAbove((long)::getppid());
    const char *display = std::getenv("DISPLAY");
    const bool native = g > 0 && gsmode::lineOfPid(g).native;
    gsmode::Size out, now;
    std::string where;
    if (g > 0 && display && (native || (!appid.empty() && aspect::enabled()))) {
      const bool said = refrescoDeLaPantallaDelJuego(appid, &where, nullptr, &out, native) > 0.0 && out.valid();
      if (!said && native) {   /* without KWin: the biggest there is, rather than gamescope's 1280x720 */
        out = {};
        for (const pantallas::Pantalla &p : pantallas::lista())
          if ((long)p.ancho * p.alto > (long)out.w * out.h) out = {p.ancho, p.alto}, where = p.conector;
      }
      if (out.valid() && aspect::fit(g, display, out.w, out.h, aspect::of(appid), &now, true) == 1) {
        std::fprintf(stderr, "[spatialhub] Game %s goes to %s (%dx%d): gamescope gives it %dx%d\n", appid.c_str(), where.c_str(), out.w, out.h, now.w, now.h);
        for (int k = 0; k < 30 && gsmode::get(display) != now; k++) ::usleep(50000);   /* it takes a moment: a fast game would still see the earlier size */
      }
    }
  }
  /* (2.6.20) where this game's ReShade effects run, as the Efectos menu says NOW (the line is only written with Steam closed):
     inside the game, their config is written for the layer (efectos::textoCapa) and the layer goes in with it; in the viewer,
     a config of ours left by an earlier line is taken out, with the enable variable that came only with it */
  if (!appid.empty()) {
    const launchdecision::EffectsDecision fx = integ::effectsOf(settings);
    for (const launchdecision::EffectsLayer layer : {launchdecision::EffectsLayer::VkDaedalus, launchdecision::EffectsLayer::VkBasalt}) {
      const char *config = std::getenv(launchdecision::configVariable(layer));
      if (layer == fx.layer || !config || !launchdecision::isEffectsLayerConfig(config)) continue;
      ::unsetenv(launchdecision::configVariable(layer));
      const bool ownSwitch = layer == launchdecision::EffectsLayer::VkDaedalus ? setting("vkdaedalus") == "1" || setting("vkdaedalus_run") == "1"
                                                                            : setting("vkbasalt") == "1";
      if (!ownSwitch) ::unsetenv(launchdecision::enableVariable(layer));
      std::fprintf(stderr, "[spatialhub] Game %s: its effects run in the viewer; %s left out of it\n", appid.c_str(), launchdecision::name(layer));
    }
    if (fx.layer != launchdecision::EffectsLayer::None) {
      const std::string path = integ::rutaCapaEfectos(appid);
      std::string err;
      if (efectos::escribirCapa(appid, path, fx.layer == launchdecision::EffectsLayer::VkDaedalus, &err)) {
        ::setenv(launchdecision::configVariable(fx.layer), path.c_str(), 1);
        if (fx.addEnable) ::setenv(launchdecision::enableVariable(fx.layer), "1", 1);
        std::fprintf(stderr, "[spatialhub] Game %s: its effects run inside it, in %s (%s)\n", appid.c_str(), launchdecision::name(fx.layer), path.c_str());
      } else {
        /* without the config the layer would run its own effects: neither goes in, and the viewer applies them */
        ::unsetenv(launchdecision::configVariable(fx.layer));
        if (fx.addEnable) ::unsetenv(launchdecision::enableVariable(fx.layer));
        std::fprintf(stderr, "[spatialhub] Game %s: the effects config for %s could not be written, so they run in the viewer: %s\n", appid.c_str(),
                     launchdecision::name(fx.layer), err.c_str());
      }
    } else if (setting("efectos_juego") == "1") {
      std::fprintf(stderr, "[spatialhub] Game %s: its effects were chosen inside it, but neither vkDaedalus nor vkBasalt is installed: they run in the viewer\n",
                   appid.c_str());
    }
  }
  /* (v1.27) this game's FPS limit (Integraciones), for the layer: the one it says now, not the line's */
  if (!appid.empty()) {
    const integ::Ajustes a = integ::efectivo(e, appid);
    const auto f = a.find("fps");
    const std::string v = f == a.end() ? std::string() : f->second;
    const int n = std::atoi(v.c_str());
    /* (v1.27) Rodolfo: «lsfg no soporta fifo sin VKD3D_SWAPCHAIN_PRESENT_MODE=MAILBOX». With the Lossless Scaling model on
       in this game's MAKO profile: the game goes with that variable (if its line does not already say something else) and
       FIFO is NOT forced; the numeric limit, which does not depend on the present mode, is still valid */
    bool lsfg = false;
    if (mako::instalado()) {
      const std::string exe = mako::exeDeJuego(appid, integ::exeDe(e, appid));
      const mako::Perfil p = exe.empty() ? mako::Perfil{} : mako::leer(exe);
      lsfg = p.existe && p.puesta && p.modelo == "lossless-scaling";
    }
    if (lsfg) {
      if (!std::getenv("VKD3D_SWAPCHAIN_PRESENT_MODE")) ::setenv("VKD3D_SWAPCHAIN_PRESENT_MODE", "MAILBOX", 1);
      std::fprintf(stderr, "[spatialhub] Game %s uses LSFG with VKD3D_SWAPCHAIN_PRESENT_MODE=%s and no forced FIFO\n", appid.c_str(),
                   std::getenv("VKD3D_SWAPCHAIN_PRESENT_MODE"));
      ::unsetenv("ODYSSEYVK_FIFO");
      if (n >= 10) ::setenv("ODYSSEYVK_FPS", std::to_string(n).c_str(), 1);
      else ::unsetenv("ODYSSEYVK_FPS");
    } else if (n >= 10 || v == "pantalla") {
      std::fprintf(stderr, "[spatialhub] Game %s presents in sync with its display (FIFO)%s\n", appid.c_str(),
                   n >= 10 ? (", capped at " + std::to_string(n) + " frames per second").c_str() : "");
      ::setenv("ODYSSEYVK_FIFO", "1", 1);
      if (n >= 10) ::setenv("ODYSSEYVK_FPS", std::to_string(n).c_str(), 1);
      else ::unsetenv("ODYSSEYVK_FPS");
    } else if (v == "0") {
      ::unsetenv("ODYSSEYVK_FPS");
      ::setenv("ODYSSEYVK_FIFO", "0", 1);
    } else {
      /* «auto», the factory one: FIFO only where it is needed, on a CRT (a frame out of its refresh is seen in jumps); on a
         modern monitor the game presents as it likes. The CRT is recognised (Rodolfo: «nota el crt por las resoluciones»,
         «son 4:3 o mi upscale a 16:10») by the screen the game goes to, if it is 4:3 or under 100 Hz, or because the game
         goes with gamescope in 16:10 with a 4:3 screen connected (the ratio that is set for it) */
      std::string cual;
      bool es43 = false;
      const double hz = refrescoDeLaPantallaDelJuego(appid, &cual, &es43);
      bool para43 = false;
      {
        const auto de = [&](const char *k) { const auto it = a.find(k); return it == a.end() ? std::string() : it->second; };
        const auto es1610 = [](const std::string &m) {
          int w = 0, h = 0;
          return std::sscanf(m.c_str(), "%dx%d", &w, &h) == 2 && h > 0 && w * 10 == h * 16;
        };
        if (de("gamescope") == "1" && (es1610(de("render")) || es1610(de("salida"))))
          for (const pantallas::Pantalla &pq : pantallas::lista())
            if (pq.alto > 0 && pq.ancho * 10 < pq.alto * 15) para43 = true;
      }
      ::unsetenv("ODYSSEYVK_FPS");
      if (es43 || para43 || (hz > 10.0 && hz < 100.0)) {
        std::fprintf(stderr, "[spatialhub] Game %s presents in sync with the CRT (%s%s%s) using FIFO\n", appid.c_str(),
                     cual.empty() ? "" : (cual + ", ").c_str(), es43 ? "4:3" : para43 ? "16:10 Gamescope on a 4:3 display" : "",
                     hz > 10.0 ? ((es43 || para43 ? ", " : "") + std::to_string((int)std::lround(hz)) + " Hz").c_str() : "");
        ::setenv("ODYSSEYVK_FIFO", "1", 1);
      } else {
        if (hz > 10.0) std::fprintf(stderr, "[spatialhub] Game %s uses its own present mode on %s at %.0f Hz\n", appid.c_str(), cual.c_str(), hz);
        ::unsetenv("ODYSSEYVK_FIFO");
      }
    }
  }
  /* MAKO, as launch_decision.h decides it (the Steam line carries the same, integ::paraLinea): generating, asleep in x0 so that
     it can be turned on with the game open, or out. And inside gamescope, without its upscaling (a profile that had it set is
     left without it) */
  if (!installed || appid.empty()) return;
  const bool quiere = d.makoLoaded;
  if (gs) {
    const std::string exe = exeFg;
    const mako::Perfil p = exe.empty() ? mako::Perfil{} : mako::leer(exe);
    if (p.existe && p.escala) {
      std::string err;
      if (mako::fijar(exe, {{"scaling_enabled", "false"}}, &err))
        std::fprintf(stderr, "[spatialhub] Gamescope: disabled MAKO upscaling for %s\n", exe.c_str());
    }
  }
  const char *mk = std::getenv("ENABLE_MAKO");
  const bool puesto = mk && std::strcmp(mk, "1") == 0;
  if (quiere && !puesto) {
    std::fprintf(stderr, "[spatialhub] Game %s launches with MAKO (ENABLE_MAKO=1)\n", appid.c_str());
    ::setenv("ENABLE_MAKO", "1", 1);
    ::unsetenv("DISABLE_MAKO");
    if (!std::getenv("MAKO_FG_HOST"))
      if (const std::string host = mako::hostParaJuegos(); !host.empty()) ::setenv("MAKO_FG_HOST", host.c_str(), 1);
    const char *oc = std::getenv("ODYSSEYVK"), *nf = std::getenv("NEURAL_FORGE_ENABLE");
    if (oc && std::strcmp(oc, "1") == 0 && !(nf && std::strcmp(nf, "1") == 0)) ::setenv("ODYSSEYVK_CONTAR_MAKO", "1", 1);
    if (!std::getenv("DISABLE_LSFGVK") && mako::lsfgVkInstalado()) ::setenv("DISABLE_LSFGVK", "1", 1);
  } else if (!quiere) {
    std::fprintf(stderr, "[spatialhub] Game %s (%s) launches without MAKO: %s\n", appid.c_str(), exeFg.c_str(),
                 weftGame ? "Weft generates its frames, in the viewer"
                 : d.path == launchdecision::Path::Wsi ? "it presents through gamescope's WSI layer, where MAKO never goes"
                                                       : "it has an anticheat, or x0 is off, and nothing generates in it");
    ::unsetenv("ENABLE_MAKO");
    ::unsetenv("ODYSSEYVK_CONTAR_MAKO");
    ::setenv("DISABLE_MAKO", "1", 1);   /* its layer's disable_environment */
  }
}

/* (2.7.0) Neural Forge's app, opened in the background when this game runs with Neural Forge and the app is not running
   (neural_forge_app.h has why and how). Returns when its KWin rule was put (monotonic seconds), to take it off later; 0 if
   none was */
static double openNeuralForgeApp() {
  const char *nf = std::getenv("NEURAL_FORGE_ENABLE");
  if (!nf || std::strcmp(nf, "1") != 0) return 0.0;
  const std::map<std::string, std::string> conf = ajuste::leerServeConf();
  if (const auto it = conf.find(nfapp::kSetting); it != conf.end() && strTrim(it->second) == "0") {
    std::fprintf(stderr, "[neural-forge] its app is not opened for the game: turned off in Integraciones\n");
    return 0.0;
  }
  if (nfapp::running()) {
    std::fprintf(stderr, "[neural-forge] its app is already running\n");
    return 0.0;
  }
  /* another game's launch started it a moment ago, and it is still coming up under another name */
  const std::string stamp = rutaEstadoOdyssey("neural-forge-app");
  struct stat st{};
  if (::stat(stamp.c_str(), &st) == 0 && std::labs((long)(::time(nullptr) - st.st_mtime)) < 20) return 0.0;
  std::string from;
  const std::vector<std::string> words = nfapp::command(&from);
  if (words.empty()) {
    std::fprintf(stderr, "[neural-forge] its app was not found (no desktop entry, ~/.local/share/neural-forge/bin/neural-forge or neural-forge in PATH)\n");
    return 0.0;
  }
  const bool rule = nfapp::kde() && nfapp::putRule();
  std::string how;
  if (!nfapp::start(words, &how)) {
    if (rule) nfapp::removeRule();
    std::fprintf(stderr, "[neural-forge] its app could not be started (%s)\n", from.c_str());
    return 0.0;
  }
  if (FILE *f = std::fopen(stamp.c_str(), "we")) std::fprintf(f, "%ld\n", (long)::time(nullptr)), std::fclose(f);
  std::fprintf(stderr, "[neural-forge] started its app in the background (%s, %s; %s)\n", from.c_str(), how.c_str(),
               rule ? "a KWin rule opens its window minimized, without the focus" : "no KWin rule outside KDE");
  return rule ? monotonicSeconds() : 0.0;
}

/* (3.0.56) Smoke's watch over a running game (crash_report.h): the launch and the game's options in its timeline, the 3D session
   changing mode, the picture standing still; and at the end, whether it died, and asking about it */
struct CrashWatch {
  crashreport::Run run;
  bool on = false;
  std::string sessionMode;
  double lookedHub = 0.0, lookedBeat = 0.0;
  std::map<long, double> stalledSince;   /* game pid -> when its picture stopped (wall time of its last frame) */

  void start(const std::string &appid, char **orden, const std::string &exe) {
    const char *off = std::getenv("SPATIALHUB_SMOKE");
    if (appid.empty() || (off && off[0] == '0')) return;
    on = true;
    run.appid = appid, run.session = std::to_string((long)::getpid()), run.launchedAt = crashline::wallNow();
    std::string folder = anticheat::carpetaDeJuego(appid);
    run.game = !folder.empty() ? folder.substr(folder.rfind('/') + 1) : exe.substr(exe.rfind('/') == std::string::npos ? 0 : exe.rfind('/') + 1);
    std::remove(crashline::timelinePath(run.session).c_str());
    crashline::note(run.session, "launch", (run.game.empty() ? std::string("the game") : run.game) + " (app " + appid + ")");
    /* what is on for it: its settings (option_conflicts_state.h) and what its environment brings */
    const integ::Estado integState = integ::cargar();
    optconflict::State st = optconflict::gameState(integState, appid);
    if (optconflict::exeOfGame(integState, appid).empty()) optconflict::addFrameGeneration(st, exe);   /* the launcher's own exe */
    std::string opts;
    for (int k = 0; k < optconflict::kCount; k++)
      if (st[(optconflict::Opt)k] && k != optconflict::kRenderCard) opts += std::string(opts.empty() ? "" : ", ") + optconflict::nameOf((optconflict::Opt)k);
    auto envOn = [](const char *v) {
      const char *e = std::getenv(v);
      return e && *e && std::strcmp(e, "0") != 0;
    };
    if (envOn("ENABLE_MAKO") && opts.find("mako") == std::string::npos) opts += std::string(opts.empty() ? "" : ", ") + "mako";
    if (envOn("ENABLE_GAMESCOPE_WSI") && opts.find("gamescope-wsi") == std::string::npos) opts += std::string(opts.empty() ? "" : ", ") + "gamescope-wsi";
    for (char **a = orden; *a; a++)
      if (std::strstr(*a, "gamescope") && opts.find("gamescope") == std::string::npos) opts += std::string(opts.empty() ? "" : ", ") + "gamescope";
    if (!opts.empty()) crashline::note(run.session, "options", opts);
    sessionMode = ajuste::leerEstadoHub()["sesion"];
  }
  /* once the game is starting (the kernel's log read while the game loads, not before it) */
  void started() {
    if (on) run.kernelAtLaunch = crashreport::kernelGpuNow();
  }
  void step(double now) {
    if (!on) return;
    if (now - lookedHub >= 2.0) {
      lookedHub = now;
      const std::string m = ajuste::leerEstadoHub()["sesion"];
      if (m != sessionMode) crashline::note(run.session, "session", (sessionMode.empty() ? "none" : sessionMode) + " -> " + (m.empty() ? "none" : m)), sessionMode = m;
    }
    if (now - lookedBeat < 1.0) return;
    lookedBeat = now;
    const std::string prefix = crashline::heartbeatPrefix(run.session);
    DIR *d = ::opendir(crashline::dir().c_str());
    if (!d) return;
    const double wall = crashline::wallNow();
    while (const dirent *e = ::readdir(d)) {
      const std::string n = e->d_name;
      if (n.rfind(prefix, 0) != 0) continue;
      const long pid = std::atol(n.c_str() + prefix.size());
      if (pid <= 1 || ::kill((pid_t)pid, 0) != 0) continue;   /* gone: its last state stays */
      const double beat = crashline::readHeartbeat(crashline::dir() + "/" + n);
      if (beat <= 0.0) continue;
      const double age = wall - beat;
      auto it = stalledSince.find(pid);
      char t[32];
      if (age >= crashreport::kStallSeconds && it == stalledSince.end()) {
        stalledSince[pid] = beat;
        std::snprintf(t, sizeof t, "%.0f s", age);
        crashline::noteAt(crashline::timelinePath(run.session), wall, pid, "stall", t);
        std::fprintf(stderr, "[smoke] Game %s: no frame for %.0f s while the game (pid %ld) runs\n", run.appid.c_str(), age, pid);
      } else if (age < 2.0 && it != stalledSince.end()) {
        std::snprintf(t, sizeof t, "%.0f s", beat - it->second);
        crashline::noteAt(crashline::timelinePath(run.session), wall, pid, "resume", t);
        stalledSince.erase(it);
      }
    }
    ::closedir(d);
  }
  void end(int st, double seconds) {
    if (!on) return;
    const double wall = crashline::wallNow();
    for (const auto &[pid, since] : stalledSince) {   /* still frozen at the end: how long in all */
      char t[32];
      std::snprintf(t, sizeof t, "%.0f s", wall - since);
      crashline::noteAt(crashline::timelinePath(run.session), wall, pid, "frozen", t);
    }
    crashreport::Exit x;
    x.signaled = WIFSIGNALED(st), x.signal = WIFSIGNALED(st) ? WTERMSIG(st) : 0, x.code = WIFEXITED(st) ? WEXITSTATUS(st) : 0, x.seconds = seconds;
    std::string why;
    const std::string id = crashreport::onGameEnd(run, x, &why);
    std::fprintf(stderr, "[smoke] Game %s %s%s\n", run.appid.c_str(), why.c_str(), id.empty() ? "" : (" (kept as " + crashreport::recordPath(id) + ")").c_str());
    /* the timeline and the heartbeats were copied into the session log: gone from /tmp */
    std::remove(crashline::timelinePath(run.session).c_str());
    if (DIR *d = ::opendir(crashline::dir().c_str())) {
      const std::string prefix = crashline::heartbeatPrefix(run.session);
      while (const dirent *e = ::readdir(d))
        if (std::string(e->d_name).rfind(prefix, 0) == 0) std::remove((crashline::dir() + "/" + e->d_name).c_str());
      ::closedir(d);
    }
    if (id.empty()) return;
    /* ASK FIRST (Rodolfo: «sólo que primero pregunta»): the service asks with Sí / Ver detalles / No. Without the service, one plain
       notice that says where to look; nothing is opened */
    if (!service::active()) {
      const std::string game = run.game.empty() ? run.appid : run.game;
      avisoEscritorio(idioma::trf("{} se cerró por un fallo", {game}),
                      idioma::tr("Smoke (monitor anticrasheo) guardó qué pasó. Míralo en Ajustes › Informar de un error: ahí puedes preparar un reporte para GitHub."));
    }
  }
};

static int cmdJuego(int argc, char **argv) {
  int i0 = argc > 0 && std::strcmp(argv[0], "--") == 0 ? 1 : 0;
  if (argc - i0 <= 0) {
    std::fprintf(stderr, "usage: spatialhub game [--] COMMAND ...\n");
    return 2;
  }
  std::vector<char *> orden(argv + i0, argv + argc);
  orden.push_back(nullptr);
  idioma::cargar();   /* for the notice: we get here before main loads it */
  const char *ap = std::getenv("SteamAppId");
  /* (1.98) another store's game: Integraciones gives it its id (Heroic, Lutris and Faugus give nothing of the sort before the game) */
  if (!ap || !*ap) ap = std::getenv("ODYSSEYVK_GAME_ID");
  const std::string appid = ap ? ap : "";
  arreglarEntornoDelJuego(appid, orden.data());   /* (v1.25) gamescope and MAKO */
  /* (3.0) one game per launch: a launcher that starts the game again while it runs (game_copies.h) */
  std::string copiesExe;
  if (!appid.empty()) {
    copiesExe = mako::exeDeJuego(appid, integ::exeDe(integ::cargar(), appid));
    if (copiesExe.empty()) copiesExe = fgmem::exeOfCommand(orden.data());
    ::setenv(gamecopies::kSessionVar, std::to_string(::getpid()).c_str(), 1);
  }
  gamecopies::Guard copies(copiesExe, appid.empty() ? std::string() : std::to_string(::getpid()));
  applyDuePluginUpdates("the game");   /* (3.0.2) before its layer loads */
  if (!appid.empty() && fileExists(marcaNfApagado(appid))) {
    quitarNeuralForge();
    std::fprintf(stderr, "[spatialhub] Neural Forge is disabled for game %s after an earlier crash (%s)\n", appid.c_str(),
                 marcaNfApagado(appid).c_str());
  }
  double nfRule = openNeuralForgeApp();
  const auto dropNfRule = [&nfRule] {
    if (nfRule > 0.0 && nfapp::removeRule()) std::fprintf(stderr, "[neural-forge] took off the KWin rule for its app's window\n");
    nfRule = 0.0;
  };
  int rc = 0;
  for (int vez = 0; vez < 2; vez++) {
    const char *nf = std::getenv("NEURAL_FORGE_ENABLE");
    const bool conNf = nf && std::strcmp(nf, "1") == 0 && !appid.empty();
    const time_t desde = ::time(nullptr);
    const pid_t p = ::fork();
    if (p < 0) return 1;
    if (p == 0) {
      ::execvp(orden[0], orden.data());
      std::perror(orden[0]);
      ::_exit(127);
    }
    std::set<std::string> nombres;
    double ultima = -10.0;
    int st = 0;
    bool handed = !g_neuralStartsOurs;
    CrashWatch crash;   /* (3.0.56) Smoke when the game dies */
    crash.start(appid, orden.data(), copiesExe);
    crash.started();
    /* (3.0.24) Smoke, the layer's crash monitor (capa/feature_guard.h) writes what it switches off in this game; one notice for each */
    const long guardSince = (long)::time(nullptr) - 5;
    std::set<std::string> guardTold;
    double guardLook = 0.0;
    for (;;) {
      const pid_t r = ::waitpid(p, &st, WNOHANG);
      if (r == p || (r < 0 && errno != EINTR)) break;
      const double t = (double)::time(nullptr);
      /* (2.7.2) both renderers went in and ours is the one chosen: it waits in the game, standing aside, until Neural
         Forge is seen to be off (neural_switch.h). Once its plugin says it is there, the game is handed to it */
      if (!handed) {
        const neuralswitch::Plugin plugin = neuralswitch::pluginOf(appid);
        if (plugin.found && neuralswitch::loadedIn(plugin.pid).both) {
          const neuralswitch::Done done = neuralswitch::toOurs(plugin);
          handed = done.ok;
          if (done.ok) std::fprintf(stderr, "[spatialhub] Game %s: handed to SpatialHub's own neural rendering in %.2f s (Neural Forge stands aside)\n", appid.c_str(), done.seconds);
          else std::fprintf(stderr, "[spatialhub] Game %s: not handed to SpatialHub's own neural rendering yet: %s\n", appid.c_str(), done.why.c_str());
        }
      }
      for (const long copy : copies.step())
        std::fprintf(stderr, "[spatialhub] Game %s: a second %s (pid %ld) started while the first one runs, most likely from its launcher; stopped it\n",
                     appid.c_str(), copiesExe.c_str(), copy);
      if (conNf && t - ultima >= 2.0) ultima = t, nombresDelJuego(appid, nombres);
      reportcapture::answerThreadRequest((long)::getpid());   /* (3.0.14) a bug report asks where the game's threads wait */
      if (!appid.empty() && t - guardLook >= 2.0) {
        guardLook = t;
        for (const fguard::Record &r : fguard::readStore(fguard::storePath())) {
          if (r.app != appid || r.level == "kept" || r.when < guardSince || !guardTold.insert(r.feature + " " + r.level).second) continue;
          const bool reduced = r.level == "reduced";
          std::fprintf(stderr, "[spatialhub] Game %s: Smoke %s %s because it slowed the game (%s); `spatialhub smoke on %s %s` gives it back\n",
                       appid.c_str(), reduced ? "reduced" : "switched off", r.feature.c_str(), r.why.c_str(), appid.c_str(), r.feature.c_str());
          const std::string what = r.feature == "depth-copy" ? idioma::tr("la profundidad del juego") : idioma::tr("la máscara del HUD");
          /* (3.0.24) the depth says which step the 3D is at: reduced (fewer copies of the game's) or estimated (the network) */
          const std::string title = r.feature == "depth-copy"
                                        ? (reduced ? idioma::tr("Smoke (monitor anticrasheo) usa profundidad reducida en este juego porque la completa lo frenaba")
                                                   : idioma::tr("Smoke (monitor anticrasheo) usa profundidad estimada en este juego porque la del juego lo frenaba"))
                                        : (reduced ? idioma::trf("Smoke (monitor anticrasheo) redujo {} en este juego porque lo frenaba", {what})
                                                   : idioma::trf("Smoke (monitor anticrasheo) apagó {} en este juego porque lo frenaba", {what}));
          avisoPropio(title, {idioma::trf("Se puede volver a encender con «spatialhub smoke on {} {}».", {appid, r.feature})}, 12);
        }
      }
      if (nfRule > 0.0 && monotonicSeconds() - nfRule >= nfapp::kRuleSeconds) dropNfRule();
      crash.step(t);
      ::usleep(500000);
    }
    dropNfRule();
    crash.end(st, (double)(::time(nullptr) - desde));
    rc = WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    if (!conNf || vez == 1) break;
    const std::string xid = xidDelJuego(desde, nombres);
    if (xid.empty()) break;
    /* the card crashed with Neural Forge: off for this game and again */
    if (FILE *f = std::fopen(marcaNfApagado(appid).c_str(), "we")) {
      std::fprintf(f, "# SpatialHub disabled Neural Forge for this game after a GPU crash\nhora = %ld\nxid = %s\n",
                   (long)::time(nullptr), xid.c_str());
      std::fclose(f);
    }
    std::fprintf(stderr, "[spatialhub] Game %s crashed with Neural Forge (%s). Restarting it with Neural Forge disabled\n", appid.c_str(), xid.c_str());
    avisoPropio(idioma::tr("El juego se cerró con Neural Forge"),
                {idioma::tr("La tarjeta dio un fallo (Xid). Se vuelve a abrir sin Neural Forge; en Integraciones se puede volver a poner.")}, 0);
    quitarNeuralForge();
    ::sleep(2);
  }
  return rc;
}

static std::string comilla(const std::string &s) {
  std::string o = "'";
  for (char c : s) o += (c == '\'') ? std::string("'\\''") : std::string(1, c);
  return o + "'";
}
static std::string selfPath();
/* ---- `spatialhub service` (v1.95, service.h) ---- */
static int cmdService(int argc, char **argv) {
  const std::string what = argc > 0 ? argv[0] : "status";
  std::string err;
  auto said = [&](bool ok, const char *done) {
    if (ok) std::printf("%s\n", done);
    else std::fprintf(stderr, "could not be done%s%s\n", err.empty() ? "" : ": ", err.c_str());
    return ok ? 0 : 1;
  };
  if (what == "run") return service::run(selfPath());
  if (what == "start") return said(service::start(&err), "running");
  if (what == "stop") return said(service::stop(), "stopped");
  if (what == "restart") return said(service::restart(&err), "running");
  if (what == "enable") return said(service::enable(true, &err), "it starts with the session");
  if (what == "disable") return said(service::enable(false, &err), "it does not start with the session");
  if (what == "remove") {
    service::removeFiles();
    return 0;
  }
  if (what == "install") {   /* install.sh: `install --unit FILE` (the unit's template, for systemd) */
    std::string unit;
    for (int i = 1; i + 1 < argc; i++)
      if (std::string(argv[i]) == "--unit") unit = argv[i + 1];
    const std::string exe = selfPath();
    return said(service::install(exe.substr(0, exe.rfind('/')), unit, &err), service::kind() == service::Kind::Systemd ? "systemd unit" : "with the desktop's session");
  }
  if (what == "log") {
    const bool follow = argc > 1 && std::string(argv[1]) == "-f";
    return std::system(service::logCommand(follow ? 40 : 200, follow).c_str()) == 0 ? 0 : 1;
  }
  if (what == "status") {
    std::printf("init      %s\n", service::initNow().c_str());
    std::printf("started   %s\n", service::kind() == service::Kind::Systemd ? "by systemd (--user)" : "by the desktop's session (autostart), which keeps it running");
    std::printf("running   %s\n", service::active() ? "yes" : "no");
    std::printf("enabled   %s\n", service::enabled() ? "yes" : "no");
    return service::active() ? 0 : 3;
  }
  std::fprintf(stderr, "usage: spatialhub service status|start|stop|restart|enable|disable|log [-f]\n");
  return 2;
}

/* ---- (2.8.5) `spatialhub play FILE`: the file goes to mpv, and the service shows its window in 3D ----
   Rodolfo's decision: the in-process libmpv/OpenGL player is gone, so the core no longer links libmpv. The service already
   captures any full-screen video window; this command starts it if needed, opens mpv full screen on the 3D monitor and
   claims that window (play_claim.h), so it goes to 3D at once, with the video settings (depth, relief, Weft), as if the
   user had opened the video. It is also the «Open with» handler (odysseyvk-play.desktop). It returns when mpv exits. */
static pid_t g_playChild = -1;
static void forwardToPlayer(int sig) {
  if (g_playChild > 0) ::kill(g_playChild, sig);
}

/* the 3D monitor's connector: the service's choice, else the first confirmed 3D display */
static std::string playOutput() {
  if (service::active()) {
    const auto hub = ajuste::leerEstadoHub();
    const auto at = hub.find("pantalla");
    if (at != hub.end() && !at->second.empty() && at->second.front() != '(') return at->second;
  }
  for (const pantallas::Pantalla &p : pantallas::lista())
    if (p.clase == pantallas::Con3D && !p.conector.empty()) return p.conector;
  return {};
}

static int cmdPlay(int argc, char **argv, char *self) {
  std::string file, output, hwdec, mode;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    auto value = [&](std::string &into) {
      if (i + 1 >= argc) return false;
      into = argv[++i];
      return true;
    };
    if (a == "--output") {
      if (!value(output)) return 2;
    } else if (a == "--hwdec") {
      if (!value(hwdec)) return 2;
    } else if (a == "--sbs") mode = "sbs";
    else if (a == "--tb") mode = "tb";
    else if (a == "--legacy") {
      std::fprintf(stderr, "%s\n", idioma::tr("play ya no lleva --legacy: el modo heredado se pone en Ajustes › General o con «spatialhub ctl legacy on»."));
      return 2;
    } else if (a == "--") {
      if (i + 1 < argc) file = argv[++i];
    } else if (!a.empty() && a[0] == '-') {
      std::fprintf(stderr, "usage: spatialhub play [--sbs|--tb] [--output OUTPUT] [--hwdec MODE] FILE\n");
      return 2;
    } else file = a;
  }
  if (file.empty()) {
    /* without a file (the launcher pinned in the task bar, v1.05): the settings panel */
    std::fprintf(stderr, "Opening Settings. To play a video, use `spatialhub play FILE`\n");
    char *args[] = {self, (char *)"settings", nullptr};
    return cmdAjustes(0, args + 2);
  }
  /* a URL (file:// from some file managers) goes to mpv as it is; a path has to exist */
  const bool url = file.find("://") != std::string::npos;
  if (!url && ::access(file.c_str(), R_OK) != 0) {
    std::fprintf(stderr, "%s\n", idioma::trf("No se encuentra el archivo {}", {file}).c_str());
    return 1;
  }
  if (!plugins::inPath("mpv")) {
    const std::string title = idioma::tr("Para reproducir vídeos hace falta mpv");
    const std::string body = idioma::tr("Instálalo con el gestor de paquetes de tu distribución (por ejemplo, pacman -S mpv, apt install mpv o dnf install mpv) y vuelve a abrir el vídeo.");
    std::fprintf(stderr, "%s. %s\n", title.c_str(), body.c_str());
    avisoPropio(title, {body}, 0);   /* opened from the file manager there is no terminal to read it */
    return 1;
  }

  if (!service::active()) {
    std::printf("[play] starting the service\n");
    std::fflush(stdout);
    std::string err;
    bool started = service::start(&err);
    if (!started && service::kind() == service::Kind::Systemd) {
      /* no unit (a build run from its folder): the service runs on its own, as without systemd */
      ::setenv("ODYSSEYVK_SERVICE", "own", 1);
      started = service::start(&err);
    }
    if (!started) {
      const std::string why = idioma::trf("El servicio no arrancó: el vídeo se ve en 2D ({})", {err});
      std::fprintf(stderr, "%s\n", why.c_str());
      avisoPropio(why, {}, 8);
    }
  }
  if (output.empty()) output = playOutput();
  if (hwdec.empty())
    if (const char *e = std::getenv("ODYSSEY_HWDEC"); e && *e) hwdec = e;

  std::vector<std::string> args = {"mpv", "--fs", "--no-border", "--force-window=immediate", "--hwdec=" + (hwdec.empty() ? std::string("auto-safe") : hwdec)};
  if (!output.empty()) args.push_back("--fs-screen-name=" + output), args.push_back("--screen-name=" + output);
  /* HDR passthrough where this mpv can do it (0.40 and later: gpu-next tells the compositor the video's colour space) */
  std::string hints;
  runCapture("mpv --no-config --target-colorspace-hint=help 2>&1", hints);
  if (hints.find("\n    auto") != std::string::npos)
    args.push_back("--vo=gpu-next"), args.push_back("--target-colorspace-hint=auto");
  args.push_back("--");
  args.push_back(file);

  const pid_t child = ::fork();
  if (child < 0) {
    std::fprintf(stderr, "[play] cannot start mpv: %s\n", std::strerror(errno));
    return 1;
  }
  if (child == 0) {
    std::vector<char *> v;
    for (std::string &a : args) v.push_back(a.data());
    v.push_back(nullptr);
    ::execvp(v[0], v.data());
    std::fprintf(stderr, "[play] cannot run mpv: %s\n", std::strerror(errno));
    ::_exit(127);
  }
  g_playChild = child;
  std::signal(SIGTERM, forwardToPlayer);
  std::signal(SIGHUP, forwardToPlayer);
  std::signal(SIGINT, SIG_IGN);   /* Ctrl+C reaches mpv too: wait for it to close, then remove the claim */
  const std::string claimPath = rutaEstadoOdyssey("play-claim");
  if (!playclaim::write(claimPath, {(long)child, mode}))
    std::fprintf(stderr, "[play] cannot write %s: the service will treat mpv as any other video\n", claimPath.c_str());
  std::printf("[play] mpv (PID %ld) on %s%s%s\n", (long)child, output.empty() ? "the current display" : output.c_str(),
              mode.empty() ? "" : ", ", mode.c_str());
  std::fflush(stdout);
  int status = 0;
  while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {}
  playclaim::clear(claimPath, (long)child);
  g_playChild = -1;
  return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

/* (2.0) the prebuilt package of the commit just downloaded (tools/paquete.sh, in GitHub's «paquetes» release), unpacked and checked; ""
   (and why) when it cannot be used, and then it is built from the source as always. Rodolfo: «que solo use compilado si no halla el
   paquete», «uno por push». It is used when it is that commit's, its checksum holds, every library its programs ask for is on this
   computer (ldconfig) and its odysseyvk answers with its version. ODYSSEYVK_COMPILAR=1: always build. ODYSSEYVK_PAQUETES_URL: another
   place to look for them (tests: file:///folder) */
/* (2.0) the graphics card's maker, by its PCI vendor: "nvidia", "amd", or "" */
static std::string gpuMaker() {
  std::string out;
  for (int k = 0; k < 8; k++) {
    std::string v;
    readSmallFile("/sys/class/drm/card" + std::to_string(k) + "/device/vendor", v);
    v = strTrim(v);
    if (v == "0x10de") return "nvidia";
    if (v == "0x1002") out = "amd";
  }
  return out;
}
/* (2.0) a pacman package name, and nothing else (it goes into a root command line) */
static bool packageName(const std::string &p) {
  if (p.empty() || p.size() > 64) return false;
  for (char c : p)
    if (!std::isalnum((unsigned char)c) && c != '-' && c != '_' && c != '.' && c != '+') return false;
  return true;
}

static bool writeWorkshopFallback(const std::string &path) {
  // Replace the optional Qt executable in the extracted package. Its command alias keeps pointing at this file.
  std::error_code error;
  if (std::filesystem::symlink_status(path, error).type() != std::filesystem::file_type::regular) return false;
  std::ofstream script(path, std::ios::trunc);
  script << R"sh(#!/bin/sh
printf '%s\n' 'SpatialHub Workshop requires the optional Qt 6 runtime.' >&2
exit 1
)sh";
  script.close();
  return script.good() && ::access(path.c_str(), X_OK) == 0;
}

static std::string prebuiltPackage(const std::string &fuente, std::string *why, std::vector<std::string> *install = nullptr) {
  auto no = [&](const std::string &w) {
    if (why) *why = w;
    return std::string();
  };
  if (const char *c = std::getenv("ODYSSEYVK_COMPILAR"); c && *c && *c != '0') return no("ODYSSEYVK_COMPILAR");
  std::string commit, version;
  if (runCapture("git -C " + comilla(fuente) + " rev-parse HEAD 2>/dev/null", commit) != 0) return no("the source has no commit");
  commit = strTrim(commit);
  readSmallFile(fuente + "/VERSION", version);
  version = strTrim(version);
  struct utsname u {};
  ::uname(&u);
  /* (2.0) the package of this distribution (tools/distro-tag.sh, from the source just downloaded: arch, fedora-45, debian-13...), which
     GitHub builds on every push. Rodolfo: «que el updater busque el archivo por distro, y si no hay ya haga el build en la pc del usuario» */
  std::string distro;
  runCapture("sh " + comilla(fuente + "/tools/distro-tag.sh") + " 2>/dev/null", distro);
  distro = strTrim(distro);
  if (distro.empty() || distro.find_first_of(" /'\"") != std::string::npos) return no("this distribution is not known");
  const std::string name = "spatialhub-" + version + "-" + commit.substr(0, 12) + "-" + distro + "-" + u.machine + ".tar.zst";
  const char *base = std::getenv("ODYSSEYVK_PAQUETES_URL");
  const std::string url = std::string(base && *base ? base : "https://github.com/the-cave-dweller/SpatialHub/releases/download/paquetes") + "/" + name;
  const std::string dir = fuente.substr(0, fuente.rfind('/')) + "/paquete", out = dir + "/x";
  std::string said;
  runCapture("rm -rf " + comilla(dir) + " && mkdir -p " + comilla(out), said);
  for (const std::string &f : {name, name + ".sha256"})
    if (runCapture("curl -fsSL --proto =https,file --max-time 300 -o " + comilla(dir + "/" + f) + " " + comilla(url.substr(0, url.rfind('/') + 1) + f) + " 2>&1", said) != 0)
      return no("there is no package of " + distro + " for " + commit.substr(0, 12) + " (" + strTrim(said) + ")");
  if (runCapture("cd " + comilla(dir) + " && sha256sum -c --quiet " + comilla(name + ".sha256") + " 2>&1", said) != 0) return no("its checksum does not hold");
  if (runCapture("tar --zstd -xf " + comilla(dir + "/" + name) + " -C " + comilla(out) + " 2>&1", said) != 0) return no("it does not unpack: " + strTrim(said));
  std::string manifest, prefix;
  readSmallFile(out + "/manifest", manifest);
  readSmallFile(out + "/prefix", prefix);
  prefix = strTrim(prefix);
  if (manifest.find("commit " + commit + "\n") == std::string::npos || prefix.empty()) return no("its manifest is not of this commit");
  /* each library its programs ask for, among those the loader knows. (2.0) What is missing is installed with pacman in the same password
     step, from the package the manifest says it comes from (Rodolfo: «sí, que lo instale»): onnxruntime in the flavour of this computer's
     card, and only what pacman has. Without pacman, or with a library of no known package, it is built from the source */
  std::string known;
  runCapture("ldconfig -p 2>/dev/null", known);
  std::map<std::string, std::string> from;   /* library -> the package it came from where the package was made */
  {
    std::istringstream lines(manifest);
    for (std::string line; std::getline(lines, line);)
      if (line.rfind("from ", 0) == 0) {
        std::istringstream words(line.substr(5));
        std::string lib, pkg;
        if (words >> lib >> pkg) from[lib] = pkg;
      }
  }
  std::vector<std::string> wanted;
  std::istringstream lines(manifest);
  for (std::string line; std::getline(lines, line);) {
    if (line.rfind("needs ", 0) != 0) continue;
    std::istringstream words(line.substr(6));
    std::string program, lib;
    words >> program;
    while (words >> lib)
      if (known.find("\t" + lib + " ") == std::string::npos) {
        if (hubidentity::isWorkshop(hubidentity::basename(program))) {
          if (!writeWorkshopFallback(out + "/raiz" + program)) return no("could not prepare the workshop launcher");
          std::printf("[actualizar] the workshop is unavailable (%s is missing)\n", lib.c_str());
          break;
        }
        const auto f = from.find(lib);
        if (f == from.end() || !install) return no(program + " needs " + lib + ", which is not on this computer");
        std::string pkg = f->second;
        if (pkg.rfind("onnxruntime-", 0) == 0 && distro == "arch") {   /* Arch's come in flavours: the one of this card */
          const std::string maker = gpuMaker();
          pkg = maker == "nvidia" ? "onnxruntime-cuda" : maker == "amd" ? "onnxruntime-rocm" : "onnxruntime-cpu";
        }
        if (std::find(wanted.begin(), wanted.end(), pkg) == wanted.end()) wanted.push_back(pkg);
      }
  }
  if (!wanted.empty()) {
    /* (2.0) with the distribution's own manager, not only pacman («que los paquetes preconstruidos de github instalen solos las dependencias») */
    std::string said, manager;
    for (const char *m : {"pacman", "apt-get", "dnf", "zypper"})
      if (manager.empty() && runCapture(std::string("command -v ") + m + " 2>&1", said) == 0) manager = m;
    if (manager.empty()) return no("missing libraries, and no package manager to install them");
    const std::string has = manager == "pacman" ? "pacman -Si " : manager == "apt-get" ? "apt-cache show " : manager == "dnf" ? "dnf -q info " : "zypper -q info ";
    for (const std::string &pkg : wanted)
      if (!packageName(pkg) || runCapture(has + pkg + " > /dev/null 2>&1", said) != 0) return no("missing libraries, and " + manager + " has no " + pkg);
    *install = wanted;
  }
  std::string answer;   /* (with libraries still to install it cannot start yet: what the loader knows was checked above) */
  const std::string mainProgram = hubidentity::mainProgramIn(out + "/raiz" + prefix + "/bin");
  if (wanted.empty() && (runCapture(comilla(mainProgram) + " --version 2>&1", answer) != 0 || answer.find(version) == std::string::npos))
    return no("the packaged SpatialHub command does not start here: " + strTrim(answer));
  return out;
}

static void rememberVideoForUpdate() {
  const std::map<std::string, std::string> hub = ajuste::leerEstadoHub();
  const auto ses = hub.find("sesion"), ven = hub.find("ventana"), md = hub.find("sesion_modo");
  if (ses == hub.end() || ses->second != "video" || ven == hub.end() || md == hub.end() || md->second == "-") return;
  if (FILE *f = std::fopen(rutaEstadoOdyssey("reabrir").c_str(), "we")) {
    std::fprintf(f, "%s\n%s\n%ld\n", ven->second.c_str(), md->second.c_str(), (long)std::time(nullptr));
    std::fclose(f);
    std::printf("[update] reopening %s in %s\n", ven->second.c_str(), md->second.c_str());
  }
}

static int updateNativePackage(bool downloadOnly, const std::string &log) {
  auto fail = [&](const char *reason) {
    std::fprintf(stderr, "[update] %s\n", reason);
    if (!downloadOnly) avisoPropio(idioma::tr("La actualización falló"), {idioma::trf("Detalle en {}", {conCasa(log)})}, 0);
    return 1;
  };
  auto hex = [](const std::string &value, size_t size) {
    return value.size() == size && value.find_first_not_of("0123456789abcdef") == std::string::npos;
  };
  const auto prefix = std::filesystem::path(selfPath()).parent_path().parent_path();
  const std::string installer = "sh " + comilla((prefix / "lib/odysseyvk/install-native.sh").string());
  std::string info, distro, extension;
  struct utsname host {};
  if (::uname(&host) != 0 || runCapture(installer + " --info", info) != 0 ||
      !(std::istringstream(info) >> distro >> extension) || !packageName(distro) || !packageName(extension))
    return fail("No native package format for this distribution");

  const std::string curl = "curl -q -fsSL --proto =https --proto-redir =https";
  std::string response;
  json::Value release;
  if (runCapture(curl + " --max-time 30 " + comilla(prefs::kUrlLatestRelease), response) != 0 || !json::parse(response, release))
    return fail("Could not read the latest GitHub release");
  const std::string version = prefs::versionFromReleaseTag(release.text("tag_name"));
  const auto *assets = release.get("assets");
  if (version.empty() || !assets || !assets->isArray()) return fail("Invalid GitHub release metadata");
  if (!prefs::versionMasNueva(version, ODYSSEYVK_VERSION) && !downloadOnly) {
    std::printf("[update] %s is already current\n", ODYSSEYVK_VERSION);
    return 0;
  }

  const std::string start = "spatialhub-" + version + "-";
  const std::string end = "-" + distro + "-" + host.machine + "." + extension;
  std::string name, digest;
  for (const auto &asset : assets->items) {
    const std::string candidate = asset.text("name");
    if (candidate.size() != start.size() + 12 + end.size() || candidate.compare(0, start.size(), start) != 0 ||
        !hex(candidate.substr(start.size(), 12), 12) || candidate.compare(start.size() + 12, end.size(), end) != 0) continue;
    if (!name.empty()) return fail("More than one native package matches this distribution");
    name = candidate;
    digest = asset.text("digest");
  }
  if (name.empty()) return fail("The latest release has no native package for this distribution and architecture");
  if (digest.compare(0, 7, "sha256:") != 0 || !hex(digest.substr(7), 64)) return fail("The native package has no valid SHA-256 digest");

  char temporary[] = "/tmp/spatialhub-update.XXXXXX";
  if (!::mkdtemp(temporary)) return fail("Could not create a private package directory");
  struct Cleanup {
    const char *path;
    ~Cleanup() { std::error_code err; std::filesystem::remove_all(path, err); }
  } cleanup{temporary};
  const std::string path = std::string(temporary) + "/" + name;
  const std::string url = std::string(prefs::kRepoGitHub) + "/releases/download/v" + version + "/" + name;
  if (std::system((curl + " --max-time 300 -o " + comilla(path) + " " + comilla(url)).c_str()) != 0)
    return fail("Could not download the native package");
  std::string sum;
  if (runCapture("sha256sum -- " + comilla(path), sum) != 0 || sum.substr(0, 64) != digest.substr(7))
    return fail("The native package checksum does not match");
  std::printf("[update] verified %s\n", name.c_str());
  /* (2.8.0) the Qt workshop is a package of its own, which depends on this exact version: it is fetched next to the core and
     install-native.sh installs both in one transaction (an installed workshop would otherwise block the update) */
  const std::string workshopStart = "spatialhub-workshop-" + version + "-" + name.substr(start.size(), 12) + end;
  /* (3.0) only for whoever has it, or had it: every native package up to 2.6.29 carried it, and 2.6.29's updater left it out */
  const bool workshopWanted = std::filesystem::exists(prefix / "bin/spatialhub-workshop") || plugins::workshopUsedBefore();
  for (const auto &asset : assets->items) {
    if (!workshopWanted || asset.text("name") != workshopStart) continue;
    const std::string wdigest = asset.text("digest"), wpath = std::string(temporary) + "/" + workshopStart;
    if (wdigest.compare(0, 7, "sha256:") != 0 || !hex(wdigest.substr(7), 64)) return fail("The workshop package has no valid SHA-256 digest");
    const std::string wurl = std::string(prefs::kRepoGitHub) + "/releases/download/v" + version + "/" + workshopStart;
    std::string wsum;
    if (std::system((curl + " --max-time 300 -o " + comilla(wpath) + " " + comilla(wurl)).c_str()) != 0 ||
        runCapture("sha256sum -- " + comilla(wpath), wsum) != 0 || wsum.substr(0, 64) != wdigest.substr(7))
      return fail("Could not download or verify the workshop package");
    std::printf("[update] verified %s\n", workshopStart.c_str());
  }
  if (downloadOnly) return 0;

  const bool running = service::active();
  if (running) {
    rememberVideoForUpdate();
    if (!service::stop()) return fail("Could not stop the service before installing the native package");
  }
  avisoPropio(idioma::tr("Se pide tu clave para instalar"), {idioma::tr("Se descarga el paquete de tu distribución y se instala con su gestor de paquetes.")}, 8);
  const int result = std::system((installer + " " + comilla(path)).c_str());
  const bool restarted = !running || service::start();
  if (result != 0) return fail("The distribution package manager did not install the update");
  avisoPropio(idioma::trf("OdysseyVK {} instalado", {version}), {}, 10);
  if (!restarted) return fail("The update was installed, but the service did not restart");
  return 0;
}

/* (3.0) `spatialhub plugin install-workshop`: the Qt workshop of this very version, from its GitHub release, installed by the
   distribution's package manager (install-native.sh asks for the password through pkexec; SpatialHub never runs sudo). Up to
   2.6.29 it was inside the core package, and 2.6.29's updater installs only the core, so whoever updated from it lost it */
static int installWorkshopPackage() {
  const auto prefix = std::filesystem::path(selfPath()).parent_path().parent_path();
  if (std::filesystem::exists(prefix / "bin/spatialhub-workshop")) {
    std::printf("[workshop] already installed\n");
    return 0;
  }
  if (!isNativePackage()) {
    std::fprintf(stderr, "[workshop] not a native install: a source install builds the workshop when Qt 6 is there (./install.sh)\n");
    return 2;
  }
  auto hex = [](const std::string &value, size_t size) {
    return value.size() == size && value.find_first_not_of("0123456789abcdef") == std::string::npos;
  };
  const std::string installer = "sh " + comilla((prefix / "lib/odysseyvk/install-native.sh").string());
  std::string info, distro, extension;
  struct utsname host {};
  if (::uname(&host) != 0 || runCapture(installer + " --info", info) != 0 ||
      !(std::istringstream(info) >> distro >> extension) || !packageName(distro) || !packageName(extension)) {
    std::fprintf(stderr, "[workshop] no native package format for this distribution\n");
    return 1;
  }
  const std::string version = ODYSSEYVK_VERSION;
  const std::string curl = "curl -q -fsSL --proto =https --proto-redir =https";
  const std::string api = "https://api.github.com/repos/the-cave-dweller/SpatialHub/releases/tags/v" + version;
  std::string response;
  json::Value release;
  if (runCapture(curl + " --max-time 30 " + comilla(api), response) != 0 || !json::parse(response, release) || !release.get("assets")) {
    std::fprintf(stderr, "[workshop] could not read the release v%s on GitHub\n", version.c_str());
    return 1;
  }
  const std::string start = "spatialhub-workshop-" + version + "-", end = "-" + distro + "-" + host.machine + "." + extension;
  std::string name, digest;
  for (const auto &asset : release.get("assets")->items) {
    const std::string candidate = asset.text("name");
    if (candidate.size() != start.size() + 12 + end.size() || candidate.compare(0, start.size(), start) != 0 ||
        !hex(candidate.substr(start.size(), 12), 12) || candidate.compare(start.size() + 12, end.size(), end) != 0) continue;
    name = candidate, digest = asset.text("digest");
  }
  if (name.empty() || digest.compare(0, 7, "sha256:") != 0 || !hex(digest.substr(7), 64)) {
    std::fprintf(stderr, "[workshop] the release v%s has no workshop package for %s\n", version.c_str(), distro.c_str());
    return 1;
  }
  char temporary[] = "/tmp/spatialhub-workshop.XXXXXX";
  if (!::mkdtemp(temporary)) return 1;
  struct Cleanup {
    const char *path;
    ~Cleanup() { std::error_code err; std::filesystem::remove_all(path, err); }
  } cleanup{temporary};
  const std::string path = std::string(temporary) + "/" + name;
  const std::string url = std::string(prefs::kRepoGitHub) + "/releases/download/v" + version + "/" + name;
  std::string sum;
  if (std::system((curl + " --max-time 300 -o " + comilla(path) + " " + comilla(url)).c_str()) != 0 ||
      runCapture("sha256sum -- " + comilla(path), sum) != 0 || sum.substr(0, 64) != digest.substr(7)) {
    std::fprintf(stderr, "[workshop] could not download or verify %s\n", name.c_str());
    return 1;
  }
  std::printf("[workshop] verified %s; the package manager asks for the password\n", name.c_str());
  if (std::system((installer + " " + comilla(path)).c_str()) != 0) {
    std::fprintf(stderr, "[workshop] the package manager did not install %s\n", name.c_str());
    return 1;
  }
  std::printf("[workshop] installed\n");
  return 0;
}

static int cmdActualizar(int argc, char **argv) {
  bool soloBajar = false;   /* --download-only (workshop): download and build, without installing or restarting anything */
  for (int i = 0; i < argc; i++)
    if (std::string(argv[i]) == "--download-only") soloBajar = true;
  const std::string registro = rutaEstadoOdyssey("actualizar.log");
  std::printf("lo que pase queda en %s\n", registro.c_str());
  std::fflush(stdout);
  if (!std::freopen(registro.c_str(), "w", stdout)) return 1;
  ::dup2(1, 2);
  setvbuf(stdout, nullptr, _IOLBF, 0);
  if (isNativePackage()) return updateNativePackage(soloBajar, registro);
  const char *home = std::getenv("HOME");
  const std::string fuente = std::string(home ? home : "/tmp") + "/.local/share/odysseyvk/fuente";
  std::printf("[actualizar] OdysseyVK %s · fuente en %s\n", ODYSSEYVK_VERSION, fuente.c_str());
  avisoPropio(idioma::tr("Actualizando OdysseyVK"), {idioma::tr("Se baja de GitHub, ya compilado si hay paquete para tu equipo; luego se pide tu clave para instalar.")}, 8);
  std::string orden;
  if (fileExists(fuente + "/.git/HEAD"))
    orden = "git -C " + comilla(fuente) + " fetch -q origin main && git -C " + comilla(fuente) + " reset -q --hard origin/main";
  else
    orden = "git clone -q --depth 1 " + std::string(prefs::kRepoGitHub) + " " + comilla(fuente);
  std::printf("[actualizar] %s\n", orden.c_str());
  if (std::system(orden.c_str()) != 0) {
    avisoPropio(idioma::tr("La actualización falló"), {idioma::tr("No se pudo bajar el repositorio (¿hay conexión y git?)."),
                                                         idioma::trf("Detalle en {}", {conCasa(registro)})}, 0);
    return 1;
  }
  std::string nueva;
  readSmallFile(fuente + "/VERSION", nueva);
  nueva = strTrim(nueva);
  std::printf("[actualizar] version bajada: %s\n", nueva.c_str());
  /* the installation: it builds with all the cores; the root part (binary, udev rule, data) is asked for by pkexec in a
     desktop window */
  /* the 3D session there is right now, so that the new service reopens it (install.sh restarts it, v0.97) */
  rememberVideoForUpdate();
  /* (2.0) the package of this commit, when it fits this computer: no build (tools/paquete.sh) */
  std::string why, depsList;
  std::vector<std::string> deps;   /* (2.0) what pacman installs for it, in the same password step */
  const std::string paquete = prebuiltPackage(fuente, &why, &deps);
  for (const std::string &d : deps) depsList += (depsList.empty() ? "" : " ") + d;
  if (paquete.empty()) std::printf("[actualizar] built from the source: %s\n", why.c_str());
  else std::printf("[actualizar] prebuilt package, checked: %s%s%s\n", paquete.c_str(), deps.empty() ? "" : " · and the package manager installs ", depsList.c_str());
  orden = "cd " + comilla(fuente) + " && ODYSSEYVK_SUDO=pkexec bash ./install.sh" +
          (paquete.empty() ? std::string() : " --prebuilt " + comilla(paquete) + (deps.empty() ? std::string() : " --deps " + comilla(depsList)));
  if (soloBajar && !paquete.empty()) {
    std::printf("[actualizar] (solo bajar) the package would be installed: %s\n", orden.c_str());
    return 0;
  }
  if (soloBajar) {
    orden = "cmake -S " + comilla(fuente) + " -B " + comilla(fuente + "/build") + " -DCMAKE_BUILD_TYPE=Release > /dev/null && cmake --build " +
            comilla(fuente + "/build") + " -j";
    std::printf("[actualizar] (solo bajar y compilar) %s\n", orden.c_str());
    const int rc = std::system(orden.c_str());
    std::printf("[actualizar] hecho (%d)\n", rc);
    return rc == 0 ? 0 : 1;
  }
  /* (2.0) Rodolfo: «que actualizar muestre el plano del escritorio para que pueda verse el prompt de contraseña». pkexec asks in a
     desktop window, and with the 3D on (a session over a video or a game, Full 3D mode) the viewer and the lens cover it. So the
     build goes first, with the 3D still on (it takes minutes); right before the password the service stops, which closes the
     viewer and gives the monitor back in 2D; install.sh builds nothing more, asks and starts the service again (and with it the
     session noted above, and Full 3D mode). If the password is not given, the service is started again here */
  const std::string compilar = "cmake -S " + comilla(fuente) + " -B " + comilla(fuente + "/build") + " -DCMAKE_BUILD_TYPE=Release > /dev/null && cmake --build " +
                               comilla(fuente + "/build") + " -j";
  if (paquete.empty()) std::printf("[actualizar] %s\n", compilar.c_str());
  if (paquete.empty() && std::system(compilar.c_str()) != 0) {
    avisoPropio(idioma::tr("La actualización falló"), {idioma::tr("No se pudo compilar."), idioma::trf("Detalle en {}", {conCasa(registro)})}, 0);
    return 1;
  }
  const bool sirviendo = service::active();
  auto aside = [&] {   /* the service stops before the password: the desktop, flat */
    if (!sirviendo || !service::active()) return;
    std::printf("[actualizar] the service stops before the password: the desktop, flat, so that pkexec's window is seen\n");
    std::fflush(stdout);
    service::stop();
    for (int k = 0; k < 20 && service::active(); k++) ::usleep(250000);
    ::sleep(1);   /* the viewer gives the monitor back in 2D as it closes */
  };
  auto back = [&](const char *why2) {
    if (!sirviendo || service::active()) return;
    std::string e;
    std::printf("[actualizar] %s: the service starts again%s\n", why2, service::start(&e) ? "" : (": " + e).c_str());
  };
  aside();
  /* with the service stopped this is a desktop notification: it does not cover the password's window */
  std::vector<std::string> said = {idioma::tr("El 3D se aparta mientras tanto: vuelve solo al terminar.")};
  if (!deps.empty()) said.push_back(idioma::trf("Se instalan también: {}", {depsList}));
  avisoPropio(idioma::tr("Se pide tu clave para instalar"), said, 8);
  std::printf("[actualizar] %s\n", orden.c_str());
  const int rcInstall = std::system(orden.c_str());
  if (rcInstall != 0 && !paquete.empty() && WIFEXITED(rcInstall) && WEXITSTATUS(rcInstall) == 3) {
    /* (2.0) the package manager could not install what the package needs (install.sh's exit 3): built from the source, with the 3D back meanwhile, and
       the password asked again */
    std::printf("[actualizar] the package manager could not install %s: built from the source\n", depsList.c_str());
    back("building");
    std::printf("[actualizar] %s\n", compilar.c_str());
    if (std::system(compilar.c_str()) != 0) {
      avisoPropio(idioma::tr("La actualización falló"), {idioma::tr("No se pudo compilar."), idioma::trf("Detalle en {}", {conCasa(registro)})}, 0);
      return 1;
    }
    aside();
    avisoPropio(idioma::tr("Se pide tu clave para instalar"), {idioma::tr("El 3D se aparta mientras tanto: vuelve solo al terminar.")}, 8);
    orden = "cd " + comilla(fuente) + " && ODYSSEYVK_SUDO=pkexec bash ./install.sh";
    std::printf("[actualizar] %s\n", orden.c_str());
    if (std::system(orden.c_str()) != 0) {
      back("not installed");
      avisoPropio(idioma::tr("La actualización falló"), {idioma::tr("No se pudo compilar o instalar."), idioma::trf("Detalle en {}", {conCasa(registro)})}, 0);
      return 1;
    }
  } else if (rcInstall != 0) {
    back("not installed");
    avisoPropio(idioma::tr("La actualización falló"), {idioma::tr("No se pudo compilar o instalar."), idioma::trf("Detalle en {}", {conCasa(registro)})}, 0);
    return 1;
  }
  /* install.sh already restarted the service (v0.97); here it is only checked that it runs */
  const int rc = service::active() ? 0 : 1;
  avisoPropio(idioma::trf("OdysseyVK {} instalado", {nueva}),
              {idioma::tr(rc == 0 ? "El servicio se ha reiniciado con la versión nueva." : "Instalado, pero el servicio no corre: spatialhub service restart")},
              10);
  std::printf("[actualizar] hecho (%d)\n", rc);
  return rc == 0 ? 0 : 1;
}

/* ---- `spatialhub rollback` (v1.18) ---------------------------------------------------------------- The versions install.sh
   stored before installing over them (tools/versiones.sh, two at most). Without a number it lists them; with 1 (the newest)
   or 2, it puts it back in its place with pkexec, notes the version being left so that the automatic update does not put it
   back by itself, and restarts the service. One that never got to work (no 3D of one minute with it) only comes back with
   --force. */
static int cmdVolver(int argc, char **argv) {
  int cual = 0;
  bool forzar = false;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--force") forzar = true;
    else if (a == "--mark-working") {   /* workshop: what the service does after a 3D of one minute */
      versiones::apuntarFuncionaba(rutaEstadoOdyssey("funcionaba"));
      return 0;
    } else cual = std::atoi(a.c_str());
  }
  if (isNativePackage()) {
    std::printf("%s\n", idioma::tr("Usa el gestor de paquetes de tu distribución."));
    return 0;
  }
  const std::vector<versiones::Guardada> v = versiones::lista();
  if (v.empty()) {
    std::printf("No saved versions are available. Upgrades save the previous version.\n");
    return cual > 0 ? 1 : 0;
  }
  if (cual <= 0) {
    std::printf("Installed: SpatialHub %s\n", ODYSSEYVK_VERSION);
    for (size_t k = 0; k < v.size(); k++)
      std::printf("  %zu  SpatialHub %s · saved on %s · %s\n", k + 1, v[k].version.c_str(), v[k].fecha.c_str(),
                  v[k].funcionaba ? "verified" : "no recorded one-minute 3D session");
    std::printf("To restore a version, run spatialhub rollback 1\n");
    return 0;
  }
  if ((size_t)cual > v.size()) {
    std::fprintf(stderr, "Only %zu saved versions are available\n", v.size());
    return 2;
  }
  const versiones::Guardada &g = v[(size_t)cual - 1];
  if (!g.funcionaba && !forzar) {
    std::fprintf(stderr, "SpatialHub %s (%s) has no recorded one-minute 3D session. Use --force to restore it anyway.\n",
                 g.version.c_str(), g.fecha.c_str());
    return 3;
  }
  const char *su = std::getenv("ODYSSEYVK_SUDO");
  const std::string orden = std::string(su ? su : "pkexec") + " sh " + versiones::comillas(versiones::guion()) + " volver " +
                            versiones::comillas(versiones::prefijo()) + " " + versiones::comillas(g.carpeta);
  const int rc = std::system(orden.c_str());
  if (rc != 0) {
    std::fprintf(stderr, "Could not restore the saved version (%d)\n", rc);
    return 1;
  }
  /* so that the automatic one does not reinstall by itself the version just left */
  if (FILE *f = std::fopen(rutaEstadoOdyssey("actualizacion-avisada").c_str(), "we")) {
    std::fprintf(f, "%s\n", ODYSSEYVK_VERSION);
    std::fclose(f);
  }
  if (!std::getenv("ODYSSEYVK_PRUEBA_SIN_SERVICIO")) {
    service::restart();
    avisoEscritorio(idioma::tr("OdysseyVK volvió a una versión anterior"), idioma::trf("Ahora corre la {} ({}).", {g.version, g.fecha}));
  }
  std::printf("Restored SpatialHub %s (%s)\n", g.version.c_str(), g.fecha.c_str());
  return 0;
}

/* ---- `spatialhub uninstall` (v0.95) ---------------------------------------------------------- Removes the service, the
   menu launcher and the icon, the depth network and the downloaded source, and through pkexec the binary, the udev rule and
   the system's data. The configuration and the calibration in ~/.config/spatialhub stay, in case it is installed again. */
static std::string nativeRemovalCommand(const std::string &action, bool dry) {
  const auto prefix = std::filesystem::path(selfPath()).parent_path().parent_path();
  return "sh " + comilla((prefix / "lib/odysseyvk/install-native.sh").string()) + " " + action + (dry ? " --dry" : "");
}
/* (v1.93) `all` (or `todo`): with what the hub installed or manages besides itself (MAKO and its generator, the effects of the public
   sources, the downloads' caches). Rodolfo: «da un boton aparte que se llame desinstalar todo y quite cualquier complemento instalado por el
   hub, como mako». `--dry`: only what would be done. And always, first, Steam's lines without our wrapper: without the program, a game whose
   line says `spatialhub game %command%` does not start. With Steam open they cannot be written (it would put them back on closing), so it is
   asked to be closed; `--force` goes on */
static int cmdDesinstalar(int argc, char **argv) {
  bool all = false, dry = false, force = false;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    all = all || a == "all", dry = dry || a == "--dry", force = force || a == "--force";
  }
  const std::map<std::string, std::string> lines = integ::linesWithoutUs(all);
  if (!lines.empty()) {
    std::printf("[uninstall] %zu Steam launch lines use SpatialHub%s\n", lines.size(), all ? " or MAKO" : "");
    if (dry) {
      for (const auto &[id, line] : lines) std::printf("  %s  %s\n", id.c_str(), line.empty() ? "(nothing)" : line.c_str());
    } else if (integ::steamAbierto() && !force) {
      std::fprintf(stderr, "[uninstall] close Steam first: its launch options use SpatialHub. Those games need it to start (--force to continue)\n");
      avisoEscritorio(idioma::tr("Cierra Steam antes de desinstalar"), idioma::tr("Las opciones de lanzamiento de tus juegos pasan por OdysseyVK y sin él no arrancarían: con Steam cerrado se limpian solas."));
      return 3;
    }
  }
  if (!dry) {
    std::string lockscreenError;
    if (!lockscreen::restore(&lockscreenError)) {
      std::fprintf(stderr, "[uninstall] Plasma lock screen: %s\n", lockscreenError.c_str());
      return 1;
    }
  }
  const bool native = isNativePackage();
  const char *home = std::getenv("HOME");
  const std::string casa = home ? home : "/tmp";
  const std::string own = casa + "/.local/bin/mako-installer";
  if (native) {
    const bool running = !dry && service::active();
    if (running && !service::stop()) {
      std::fprintf(stderr, "[uninstall] Could not stop SpatialHub before package removal\n");
      return 1;
    }
    if (std::system(nativeRemovalCommand(all ? "--remove-all" : "--remove", dry).c_str()) != 0) {
      if (running && !service::start()) std::fprintf(stderr, "[uninstall] Could not restart SpatialHub\n");
      std::fprintf(stderr, "[uninstall] The package manager did not remove SpatialHub\n");
      if (!dry) avisoEscritorio(idioma::tr("SpatialHub sigue instalado"), idioma::tr("El gestor de paquetes no completó la desinstalación."));
      return 1;
    }
  }
  if (!dry && !lines.empty() && !integ::steamAbierto()) {
    std::string copy, err;
    if (!integ::escribirSteam(lines, &copy, &err)) std::fprintf(stderr, "[uninstall] Steam's lines: %s\n", err.c_str());
    else if (!copy.empty()) std::printf("[uninstall] Steam's lines are clean (what there was: %s)\n", copy.c_str());
  }
  bool addonsRemoved = true;
  if (all) {
    if (fileExists(own)) {
      std::printf("[uninstall] MAKO: %s --uninstall\n", own.c_str());
      if (!dry && std::system(("MAKO_INSTALLER_ASSUME_YES=1 " + comilla(own) + " --uninstall").c_str()) != 0) {
        std::fprintf(stderr, "[uninstall] MAKO's uninstaller did not complete\n");
        addonsRemoved = false;
      }
    } else if (!native && !mako::biblioteca().empty()) {
      addonsRemoved = std::system(nativeRemovalCommand("--remove-mako", dry).c_str()) == 0;
      if (!addonsRemoved) return 1;
    }
    /* the effects of the public sources: those whose content is theirs (what was edited, or put by hand, stays) */
    for (const auto &[id, state] : efectos::leerFuentes()) {
      if (!state.error.empty() || state.total <= state.nuevos) continue;
      std::printf("[uninstall] effects of %s: %d files\n", id.c_str(), state.total - state.nuevos);
      if (dry) continue;
      int n = 0;
      std::string err;
      if (!efectos::quitarFuente(id, &n, &err)) std::fprintf(stderr, "[uninstall] the effects of %s stay: %s\n", id.c_str(), err.c_str());
      else std::system(("rm -rf " + comilla(efectos::carpeta() + "/Quitadas/" + id)).c_str());
    }
  }
  if (dry) {
    std::printf("[uninstall] and the program, its service, its layers, the networks and the kept versions%s. The settings stay in %s\n", all ? ", with MAKO FG and the caches" : "", confdir::ofHome().c_str());
    return 0;
  }
  char propio[512] = {0};
  const ssize_t n = ::readlink("/proc/self/exe", propio, sizeof propio - 1);
  std::string bin = n > 0 ? std::string(propio, (size_t)n) : std::string("/usr/local/bin/spatialhub");
  const std::string bindir = bin.substr(0, bin.rfind('/'));
  const std::string prefijo = bindir.substr(0, bindir.rfind('/'));
  if (!native) avisoEscritorio(idioma::tr("Desinstalando OdysseyVK"), idioma::tr("Se pide tu clave para quitar el programa del sistema."));
  service::removeFiles();
  wallpaper::restoreAll();   /* (v1.96) each desktop, its own wallpaper back */
  screensavers::giveKdeIdleBack();   /* (2.0) and KDE's lock and screen, what was moved after the screen saver */
#ifdef HAVE_WAYLAND_WM
  kdecorners::releaseIfOrphan();     /* (2.2) and its screen corners, if a hub died holding them */
#endif
  const std::string conf = std::string(std::getenv("XDG_CONFIG_HOME") ? std::getenv("XDG_CONFIG_HOME") : (casa + "/.config"));
  const std::string datos = std::string(std::getenv("XDG_DATA_HOME") ? std::getenv("XDG_DATA_HOME") : (casa + "/.local/share"));
  std::system(("rm -f " + comilla(datos + "/applications/spatialhub.desktop") + " " + comilla(datos + "/applications/odysseyvk.desktop") +
               " " + comilla(datos + "/applications/odysseyvk-play.desktop") +
               "; rm -f " + comilla(datos) + "/icons/hicolor/*/apps/odysseyvk.png " + comilla(datos) + "/icons/hicolor/*/apps/spatialhub.png " + comilla(datos) +
               "/icons/hicolor/*/apps/spatialhub.svg " + comilla(datos) + "/icons/hicolor/*/apps/spatialhub-symbolic.svg").c_str());
  std::system(("rm -rf " + comilla(datos + "/odysseyvk/models") + " " + comilla(datos + "/odysseyvk/modelos") + " " +
               comilla(datos + "/odysseyvk/fuente")).c_str());   /* (v1.16) models; modelos in case it was left */
  /* DLSS's depth Vulkan layer (v1.13): its manifest; the library goes with the root part */
  std::system(("rm -f " + comilla(datos + "/vulkan/implicit_layer.d/VkLayer_odysseyvk_capa.json")).c_str());
  /* (v1.18) MAKO's counter and its meta-layer, and the MAKO FG that was installed from OdysseyVK */
  std::system(("rm -f " + comilla(datos + "/vulkan/implicit_layer.d/VkLayer_odysseyvk_mako_contado.json") + " " +
               comilla(datos + "/vulkan/explicit_layer.d/VkLayer_odysseyvk_contador.json")).c_str());
  if (all) {   /* the caches of what was downloaded, and what MAKO FG left half way */
    const char *xc = std::getenv("XDG_CACHE_HOME");
    std::system(("rm -rf " + comilla((xc && *xc ? std::string(xc) : casa + "/.cache") + "/odysseyvk") + " " + comilla(datos + "/odysseyvk")).c_str());
  }
  const std::string raiz = "pkexec sh -c " + comilla("rm -f " + comilla(bindir + "/odysseyvk") + " " + comilla(bindir + "/odysseyvk-panel") + " " + comilla(bindir + "/odysseyvk-ajustes") +
                                                      " " + comilla(bindir + "/spatialhub") + " " + comilla(bindir + "/spatialhub-panel") +
                                                      " " + comilla(bindir + "/spatialhub-workshop") +
                                                      " " + comilla(prefijo + "/share/plasma/wallpapers/" + lockscreen::kPackage) +
                                                      " /etc/udev/rules.d/70-odysseyvk.rules /etc/modules-load.d/odysseyvk.conf; rm -rf " + comilla(prefijo + "/share/odysseyvk") +
                                                      " " + comilla(prefijo + "/lib/odysseyvk"));
  const int rc = native ? 0 : std::system(raiz.c_str());
  /* the state goes away, but nothing the user chose goes with it: a setting that had not been used since it changed folder is
     moved now, and if it cannot be, the state stays */
  std::vector<std::string> left = moveSettingsToConfig();
  if (lenstuning::markPath() != rutaConfigOdyssey(lenstuning::kMark)) left.push_back(lenstuning::kMark);
  if (left.empty())
    std::system(("rm -rf " + comilla(std::filesystem::path(rutaEstadoOdyssey("ajuste")).parent_path().string())).c_str());
  else
    std::fprintf(stderr, "[uninstall] %zu settings could not be moved to the settings' folder (%s...): the state folder stays\n", left.size(), left[0].c_str());
  /* ours is always under HOME: XDG_CONFIG_HOME, which `conf` follows, has no say in rutaConfigOdyssey */
  avisoEscritorio(idioma::tr(rc == 0 ? "OdysseyVK desinstalado" : "OdysseyVK: quedó el programa del sistema"),
                  rc == 0 ? idioma::trf("Tu configuración sigue en {}.", {confdir::in(casa + "/.config")}) : idioma::trf("No se dio la clave: queda {} y la regla udev.", {bin}));
  return rc == 0 && addonsRemoved ? 0 : 1;
}

static int cmdMapa(int argc, char **argv) {
  std::string modelo;
  int gpu = 0;
  bool sueltas = false;   /* each photo on its own: without dragging anything from the previous one */
  std::vector<std::string> ficheros;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--model" && i + 1 < argc) modelo = argv[++i];
    else if (a == "--net-gpu" && i + 1 < argc) gpu = std::max(0, std::atoi(argv[++i]));
    else if (a == "--separate") sueltas = true;
    else if (a == "--help" || a == "-h") {
      std::printf("spatialhub depthmap IMAGE.png [IMAGE2.png ...] [--model MODEL.onnx] [--net-gpu 0] [--separate]\n"
                  "  Images are treated as consecutive video frames. Use --separate to measure them separately.\n");
      return 0;
    } else ficheros.push_back(a);
  }
  if (ficheros.empty()) {
    std::fprintf(stderr, "usage: spatialhub depthmap IMAGE.png [IMAGE2.png ...] [--model MODEL.onnx] [--net-gpu 0]\n");
    return 2;
  }
  DepthNet net;
  std::string err;
  char bufTmp[128];
  if (!net.init(modelo, &err, gpu)) {
    std::fprintf(stderr, "Could not open the depth model: %s\n", err.c_str());
    std::fprintf(stderr, "Model files are stored in ~/.local/share/odysseyvk/models/.\n");
    return 1;
  }
  /* the photos go by in a hurry: so that the smoothing does not notice. ODYSSEYVK_PASO_FIJO (seconds) says at what pace
     they are supposed to arrive, to check the smoothings over time without a video. */
  {
    const char *pf = entornoOdyssey("ODYSSEYVK_PASO_FIJO");
    const double v = pf ? std::atof(pf) : 0.0;
    net.setPasoFijo(v > 0.0 ? v : DepthNet::kPasoRef);
  }
  std::printf("[mapa] red %s por %s · salida %d x %d\n", net.modelPath().c_str(), net.device().c_str(),
              net.size(), net.size());
  for (size_t f = 0; f < ficheros.size(); f++) {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
    const std::string &ruta = ficheros[f];
    if (ruta.size() > 4 && ruta.compare(ruta.size() - 4, 4, ".png") == 0) {
      if (!pngLoadRGBA(ruta, w, h, rgba)) {
        std::fprintf(stderr, "%s: no se pudo leer el PNG\n", ruta.c_str());
        return 1;
      }
    } else {
      std::vector<uint8_t> rgb;
      if (!leerPpm(ruta, w, h, rgb, &err)) {
        std::fprintf(stderr, "%s: %s\n", ruta.c_str(), err.c_str());
        std::fprintf(stderr, "(mapa lee PNG o PPM binario; convert foto.jpg foto.ppm)\n");
        return 1;
      }
      rgba.resize((size_t)w * (size_t)h * 4);
      for (size_t p = 0, q = 0; p + 2 < rgb.size(); p += 3, q += 4) {
        rgba[q] = rgb[p];
        rgba[q + 1] = rgb[p + 1];
        rgba[q + 2] = rgb[p + 2];
        rgba[q + 3] = 255;
      }
    }
    std::vector<uint8_t> m;
    if (sueltas) net.olvidar();
    /* (v1.18, workshop) ODYSSEYVK_MAPA_ESPERA_MS: that wait before each photo, to measure the network at a video's pace
       (one map every 125 ms) and not in a hurry: MEASURED on 29 Nov, FP16 gives 10 ms in a row and 35 ms with waits */
    if (const char *es = entornoOdyssey("ODYSSEYVK_MAPA_ESPERA_MS"); es && std::atoi(es) > 0)
      std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(es)));
    if (!net.estimate(rgba.data(), w, h, m, &err)) {
      std::fprintf(stderr, "%s: %s\n", ruta.c_str(), err.c_str());
      return 1;
    }
    const int sz = net.size();
    /* the support plane and the two planes come out on the same line: it is what the viewer sends to the shader, measured
       here without sitting in front of the panel */
    std::vector<float> mf((size_t)sz * (size_t)sz);
    for (size_t i = 0; i < mf.size(); i++) mf[i] = (float)m[i] / 255.0f;
    const Planos p = buscarPlanos(mf.data(), sz * sz);
    std::printf("[mapa] %d de %d %s · %.1f ms · apoyo %.3f · %s\n", (int)f + 1, (int)ficheros.size(),
                ruta.c_str(), net.lastMs(), net.autoPlane(),
                p.valido ? (char *)(std::snprintf(bufTmp, sizeof bufTmp, "dos planos atras %.3f · "
                                                                 "delante %.3f · %.1f%% por delante",
                                                  p.fondo, p.frente, 100.0f * p.fraccion),
                              bufTmp)
                         : "un solo plano claro");
    const size_t punto = ruta.find_last_of('.');
    escribirPgm((punto != std::string::npos ? ruta.substr(0, punto) : ruta) + "-mapa.pgm", sz, sz, m);
  }
  return 0;
}

static int cmdTexto(int argc, char **argv) {
  std::string foto, mapa, salida;
  float plano = 0.45f;
  int celda = 8;
  /* --sequence A.ppm B.ppm ... : several frames in a row through the detector WITH the support's memory (v0.74), as in the
     viewer; it leaves each one's grid in <frame>-rotulos.pgm. To measure the flicker without sitting in front. */
  std::vector<std::string> secuencia;
  bool enSecuencia = false, juego = false, flat = false;
  /* the dispatch passes the arguments without a program slot, so they are walked from 0 */
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--plane" && i + 1 < argc) plano = (float)std::atof(argv[++i]);
    else if (a == "--cell" && i + 1 < argc) celda = std::atoi(argv[++i]);
    else if (a == "--map" && i + 1 < argc) mapa = argv[++i];
    else if (a == "--out" && i + 1 < argc) salida = argv[++i];
    else if (a == "--sequence") enSecuencia = true;
    else if (a == "--no-net") flat = true;   /* (v1.43) the performance mode */
    else if (a == "--game") juego = true;   /* v1.13: the games' rule (see anclarTexto) */
    else if (!a.empty() && a[0] != '-' && enSecuencia) secuencia.push_back(a);
    else if (!a.empty() && a[0] != '-') foto = a;
    else {
      std::fprintf(stderr, "no entiendo %s\n", a.c_str());
      return 2;
    }
  }
  if (!secuencia.empty()) {
    MemoriaTexto memoria;
    for (const std::string &ruta : secuencia) {
      int sw = 0, sh = 0;
      std::string e2;
      std::vector<uint8_t> rgb2;
      if (!leerPpm(ruta, sw, sh, rgb2, &e2)) {
        std::fprintf(stderr, "%s: %s\n", ruta.c_str(), e2.c_str());
        return 1;
      }
      std::vector<uint8_t> rgba2((size_t)sw * (size_t)sh * 4, 255);
      for (size_t p = 0, q = 0; p < rgb2.size(); p += 3, q += 4) {
        rgba2[q] = rgb2[p];
        rgba2[q + 1] = rgb2[p + 1];
        rgba2[q + 2] = rgb2[p + 2];
      }
      std::vector<uint8_t> m2((size_t)sw * (size_t)sh, (uint8_t)(plano * 255.0f + 0.5f)), rej;
      int cw2 = 0, ch2 = 0;
      const float frac2 = anclarTexto(rgba2.data(), sw, sh, m2, plano, celda, &rej, &cw2, &ch2, &memoria, juego, flat);
      std::printf("%s: apoyados %.1f%%\n", ruta.c_str(), frac2 * 100.0f);
      const int es = 8;
      std::vector<uint8_t> g((size_t)cw2 * es * ch2 * es, 0);
      for (int y = 0; y < ch2 * es; y++)
        for (int x = 0; x < cw2 * es; x++)
          g[(size_t)y * cw2 * es + x] = rej[(size_t)(y / es) * cw2 + x / es];
      escribirPgm(ruta + "-rotulos.pgm", cw2 * es, ch2 * es, g);
    }
    return 0;
  }
  if (foto.empty()) {
    std::fprintf(stderr, "usage: spatialhub text-detect IMAGE.ppm [--plane 0,45] [--cell 8] "
                         "[--map MAPA.pgm] [--out ROTULOS.pgm]\n"
                         "     spatialhub text-detect --sequence A.ppm B.ppm ...   (keeps context between frames)\n");
    return 2;
  }
  int w = 0, h = 0;
  std::string err;
  std::vector<uint8_t> rgba;
  std::vector<uint8_t> rgb;
  if (leerPpm(foto, w, h, rgb, &err)) {
    rgba.resize((size_t)w * (size_t)h * 4);
    for (size_t p = 0, q = 0; p < rgb.size(); p += 3, q += 4) {
      rgba[q] = rgb[p];
      rgba[q + 1] = rgb[p + 1];
      rgba[q + 2] = rgb[p + 2];
      rgba[q + 3] = 255;
    }
  } else {
    std::fprintf(stderr, "%s\n", err.c_str());
    std::fprintf(stderr, "(texto-detect lee PPM binario; si viene de otro formato: convert foto.png foto.ppm)\n");
    return 1;
  }
  std::vector<uint8_t> m((size_t)w * (size_t)h, (uint8_t)(plano * 255.0f + 0.5f));
  std::vector<uint8_t> antes;
  if (!mapa.empty()) {
    int dw = 0, dh = 0;
    if (!leerPgm(mapa, dw, dh, m, &err) || dw != w || dh != h) {
      std::fprintf(stderr, "--map needs a PGM (P5) of the same size as the photo (%d x %d): %s\n", w, h,
                   err.c_str());
      return 1;
    }
    antes = m;
  }
  std::vector<uint8_t> rejilla;
  int cw = 0, ch = 0;
  const float frac = anclarTexto(rgba.data(), w, h, m, plano, celda, &rejilla, &cw, &ch, nullptr, juego, flat);
  std::printf("foto %d x %d · plano de apoyo %.2f · celda %d · rejilla %d x %d\n", w, h, plano, celda, cw, ch);
  std::printf("apoyados en la pantalla: %.1f%% de la rejilla\n", frac * 100.0f);
  for (int y = 0; y < ch; y++) {
    int n = 0;
    for (int x = 0; x < cw; x++)
      if (rejilla[(size_t)y * cw + x] >= 128)
        n++;
    if (!n)
      continue;
    std::printf("  fila %2d (%4.1f%% del alto) %3d celdas ", y, 100.0f * (y + 0.5f) / (float)ch, n);
    for (int x = 0; x < cw; x++)
      std::putchar(rejilla[(size_t)y * cw + x] >= 128 ? '#' : '.');
    std::putchar('\n');
  }
  if (!antes.empty()) {
    int maximo = 0, sumados = 0;
    long diferencia = 0;
    for (size_t i = 0; i < m.size(); i++) {
      const int d = std::abs((int)m[i] - (int)antes[i]);
      if (d > maximo) maximo = d;
      if (d > 6) {
        sumados++;
        diferencia += d;
      }
    }
    std::printf("mapa tocado en %.1f%% de los puntos · el mas movido %d de 255 · media de los movidos %d\n",
                100.0 * (double)sumados / (double)m.size(), maximo,
                sumados ? (int)((double)diferencia / (double)sumados) : 0);
    escribirPgm((mapa.size() > 4 ? mapa.substr(0, mapa.size() - 4) : mapa) + "-apoyado.pgm", w, h, m);
  }
  if (salida.empty() && rejilla.size()) {
    /* the grid enlarged x8, to see it in an image viewer on top of the photo */
    const int es = 8;
    std::vector<uint8_t> g((size_t)cw * es * ch * es, 0);
    for (int y = 0; y < ch * es; y++)
      for (int x = 0; x < cw * es; x++)
        g[(size_t)y * cw * es + x] = rejilla[(size_t)(y / es) * cw + x / es];
    escribirPgm(foto + "-rotulos.pgm", cw * es, ch * es, g);
  } else if (!salida.empty() && rejilla.size()) {
    const int es = 8;
    std::vector<uint8_t> g((size_t)cw * es * ch * es, 0);
    for (int y = 0; y < ch * es; y++)
      for (int x = 0; x < cw * es; x++)
        g[(size_t)y * cw * es + x] = rejilla[(size_t)(y / es) * cw + x / es];
    escribirPgm(salida, cw * es, ch * es, g);
  }
  return 0;
}

static int cmdAttrs(const ViewerOpts &o) {
  Weave w; /* fill() needs no GL context */
  w.setPanelSize(o.w > 0 ? o.w : 3840, o.h > 0 ? o.h : 2160);
  w.setEye(EyePose{o.eyeX, o.eyeY, o.eyeZ});
  const LensField f = lensOfThisUnit(nullptr, *pantallas::monitorOf(o.output));
  w.setField(f);
  static const double ndc[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  static const char *name[4] = {"TL", "TR", "BL", "BR"};
  std::printf("ojo = %.4f %.4f %.4f cm, panel %dx%d\n", o.eyeX, o.eyeY, o.eyeZ, o.w > 0 ? o.w : 3840,
              o.h > 0 ? o.h : 2160);
  std::printf("kx=%.10g ky=%.10g c00=%.10g,%.10g,%.10g px=%.10g slant=%.10g ezEffRef=%.10g fxOverFy=%.10g\n", f.kx,
              f.ky, f.c00[0], f.c00[1], f.c00[2], f.pxPcm, f.slant, f.ezEffRef, f.fxOverFy);
  for (int i = 0; i < 4; i++) {
    CornerAttrs a = w.fill(ndc[i][0], ndc[i][1]);
    std::printf("%s v2=%.10g,%.10g v3=%.10g,%.10g v4=%.10g,%.10g,%.10g\n", name[i], a.v2[0], a.v2[1], a.v3[0],
                a.v3[1], a.v4[0], a.v4[1], a.v4[2]);
  }
  return 0;
}

/* ---------------- interlacing computed off screen (without touching the panel) ---------------- */

static int cmdWeavePng(const ViewerOpts &o) {
  int W = o.w > 0 ? o.w : 3840, H = o.h > 0 ? o.h : 2160;
  if (!glfwInit()) {
    std::fprintf(stderr, "[error] glfwInit fallo\n");
    return 1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
#ifdef GLFW_WAYLAND_APP_ID
  glfwWindowHintString(GLFW_WAYLAND_APP_ID, hubidentity::kAppId);
#endif
  GLFWwindow *win = glfwCreateWindow(64, 64, "SpatialHub weave diagnostics", nullptr, nullptr);
  if (!win) {
    std::fprintf(stderr, "[error] no se pudo crear un contexto GL\n");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(win);
  std::printf("[gl] %s / %s\n", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));

  std::string err;
  Weave weave;
  if (!weave.init(&err)) {
    std::fprintf(stderr, "[error] shader de trama: %s\n", err.c_str());
    glfwDestroyWindow(win);
    glfwTerminate();
    return 1;
  }
  weave.setPanelSize(W, H);
  weave.setField(lensOfThisUnit());   /* tools/verifica_weave.py gives it the oracle's */
  weave.setEye(EyePose{o.eyeX, o.eyeY, o.eyeZ});
  WeaveTuning t{};
  t.align = o.align;
  t.pitch = o.pitch;
  t.weave = !o.no3d;
  t.topBottom = o.topBottom;
  weave.setTuning(t);
  if (!o.noCorr) {
    weave.setCorrectionsFromPng(o.corrA, o.corrB);   /* parseViewerFlags looked for them */
  } else {
    std::printf("[aviso] mapas de correccion desactivados (neutros)\n");
  }

  GLuint tex = 0;
  TestSrc pat;
  bool havePat = false;
  std::vector<uint8_t> cpu;
  if (o.solid) {   /* left half of the file red, right one green: the lattice must alternate them */
    const uint8_t px[16] = {255, 0, 0, 255, 0, 255, 0, 255, 255, 0, 0, 255, 0, 255, 0, 255};
    tex = glTexFromRGBA(2, 2, px, false);
  } else if (o.cpuPattern) {   /* same pattern the Vulkan path uses: the output must match */
    makeTestSbs(cpu, W, H, 0.0, 34.0);
    tex = glTexFromRGBA(W, H, cpu.data(), true);
  } else if (!pat.init(&err)) {
    std::fprintf(stderr, "[error] patron: %s\n", err.c_str());
    weave.destroy();
    glfwDestroyWindow(win);
    glfwTerminate();
    return 1;
  } else {
    havePat = true;
    pat.createFbo(W, H);
    tex = pat.render(0.0, 0, 0);
  }
  Fbo dst;
  dst.create(W, H);
  dst.bind();
  weave.refreshCorners();
  weave.draw(tex);
  glCheckErr("weave.draw");
  std::vector<uint8_t> buf((size_t)W * (size_t)H * 4u);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
  glPixelStorei(GL_PACK_ALIGNMENT, 4);
  std::vector<uint8_t> top((size_t)W * (size_t)H * 4u);
  for (int y = 0; y < H; y++)
    std::memcpy(&top[(size_t)y * W * 4u], &buf[(size_t)(H - 1 - y) * W * 4u], (size_t)W * 4u);
  std::string out = o.outPath.empty() ? "trama.png" : o.outPath;
  bool ok = glPngSave(out, W, H, top.data());
  std::printf("[trama] %s (%dx%d)%s\n", out.c_str(), W, H, ok ? "" : "  <-- fallo al escribir");
  dst.destroy();
  if (havePat) pat.destroy();
  weave.destroy();
  glfwDestroyWindow(win);
  glfwTerminate();
  return ok ? 0 : 1;
}

/* ---------------- the interface's test without a screen ---------------- */

/* ---- the live adjustment channel (see src/ajuste.h) --------------------------------------------- The viewer keeps the
   keyboard of the panel's screen, and the settings window (another process) talks to it through files. These verbs are the
   same door from the terminal: they serve to send a number or a network without opening the window, and to read what the
   viewer is using and what was changed (which is what can be gone over aloud afterwards). There is no socket: they are
   three files in ~/.local/state/odysseyvk, and the viewer looks at them once every tenth of a second. */
static void imprimirAjusteYEstado() {
  const std::string ajuste = ajuste::textoAjuste();
  if (ajuste.empty())
    std::printf("no hay canal de ajuste escrito (%s)\n", ajuste::rutaAjuste().c_str());
  else
    std::fputs(ajuste.c_str(), stdout);
  std::string est;
  if (readSmallFile(ajuste::rutaEstado(), est)) {
    std::printf("--- lo que el visor esta usando ahora mismo (%s) ---\n", ajuste::rutaEstado().c_str());
    std::fputs(est.c_str(), stdout);
  } else {
    std::printf("--- el visor no ha escrito estado: no hay sesion 3D abierta ---\n");
  }
}

static void imprimirModelos() {
  std::vector<std::string> dirs;
  const char *home = std::getenv("HOME");
  const std::string h(home ? home : "/home");
  dirs.push_back(h + "/.local/share/odysseyvk/models");
  dirs.push_back("/run/media/rodolfo/067ABD417ABD2DF5/AnalisisOdyssey/modelos");
  if (const char *e = entornoOdyssey("ODYSSEYVK_MODELOS")) {
    std::string d;
    for (char c : std::string(e)) {
      if (c == ':') { if (!d.empty()) dirs.push_back(d); d.clear(); } else d += c;
    }
    if (!d.empty()) dirs.push_back(d);
  }
  std::string puesto;
  for (const auto &kv : ajuste::leerEstado())
    if (kv.first == "modelo") puesto = kv.second;
  std::printf("networks on disk (for `ctl tuning model=PATH` or the workshop):\n");
  int cont = 0;
  for (const std::string &d : dirs) {
    std::error_code ec;
    if (!std::filesystem::is_directory(d, ec)) continue;
    for (const auto &ent : std::filesystem::directory_iterator(d, ec)) {
      if (ent.path().extension() != ".onnx") continue;
      const std::string ruta = ent.path().string();
      std::printf("  %s  %lld KB%s\n", ruta.c_str(), (long long)(ent.file_size(ec) / 1024),
                  ruta == puesto ? "   <- puesta ahora mismo" : "");
      cont++;
    }
  }
  if (!cont) std::printf("  (ninguna: baja alguna con tools/descargar-modelo.sh)\n");
}

static int cmdEstado() {
  std::string est;
  if (!readSmallFile(ajuste::rutaEstado(), est)) {
    std::printf("el visor no ha escrito estado: no hay sesion 3D abierta (%s)\n", ajuste::rutaEstado().c_str());
    return 1;
  }
  std::fputs(est.c_str(), stdout);
  return 0;
}

static int cmdModelos() {
  imprimirModelos();
  return 0;
}

static int cmdAjuste(int argc, char **argv) {
  if (argc == 0) { imprimirAjusteYEstado(); return 0; }
  const std::string uno = strLower(argv[0]);
  if (uno == "clear") {
    std::string err;
    if (!ajuste::escribir(std::map<std::string, double>(), std::string(), &err)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("canal de ajuste vaciado: vuelven a mandar las teclas y la linea de mando\n");
    return 0;
  }
  if (uno == "factory" || uno == "reset") {
    /* the same the «Revertir los cambios de esta red» button of the settings window does, but without a window: it sends
       ALL the factory numbers to the viewer and removes the note of the network that was set. Factory = what the program
       brings, corrected with what serve.conf says. */
    const std::map<std::string, double> base = ajuste::valoresFabrica();
    std::string err;
    if (!ajuste::escribir(base, std::string(), &err)) {
      std::fprintf(stderr, "%s\n", err.c_str());
      return 1;
    }
    std::printf("mandados los %d numeros de fabrica (la tabla del programa corregida con %s):\n",
                (int)base.size(), ajuste::rutaServeConf().c_str());
    for (const auto &kv : base) std::printf("  %-16s %g\n", kv.first.c_str(), kv.second);
    /* and the note of the network that was set stops making sense */
    const std::map<std::string, std::string> est = ajuste::leerEstado();
    const auto it = est.find("modelo");
    if (it != est.end() && !it->second.empty() && ajuste::leerPerfiles().count(it->second)) {
      ajuste::borrarPerfil(it->second, &err);
      std::printf("quitado el guardado de %s\n", it->second.c_str());
    }
    std::printf("si hay una sesion abierta los toma en una decima; si no, esperan a que se abra\n");
    return 0;
  }
  if (uno == "status") {
    std::string est;
    if (!readSmallFile(ajuste::rutaEstado(), est)) {
      std::printf("el visor no ha escrito estado: no hay sesion 3D abierta\n");
      return 1;
    }
    std::fputs(est.c_str(), stdout);
    return 0;
  }
  if (uno == "models") { imprimirModelos(); return 0; }
  std::map<std::string, double> numeros;
  std::map<std::string, std::string> palabras;
  std::string modelo;
  std::string dicho;
  for (int i = 0; i < argc;) {
    /* it can be written both ways: `fase 0,004` or `fase=0,004` (as it goes in the file) */
    std::string k = strLower(argv[i]), valor;
    const size_t eq = k.find('=');
    if (eq != std::string::npos) {
      valor = std::string(argv[i]).substr(eq + 1);
      k = k.substr(0, eq);
      i++;
    } else {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "a %s le falta el valor\n", k.c_str());
        return 2;
      }
      valor = argv[i + 1];
      i += 2;
    }
    if (k == "model") {
      modelo = valor;
      dicho += "  modelo = " + modelo + "\n";
      continue;
    }
    if (ajuste::esPalabra(k) && !ajuste::esOrden(k)) {
      /* (3.0.6) Full 3D's head motion needs the head followed (option_conflicts.h): refused with the reason, as the hub greys it */
      if (desk3d::Options o; k == "full3d_vista" && desk3d::readOrder(valor, o) && o.head > 0) {
        const auto conf = ajuste::leerServeConf();
        const auto it = conf.find("rastreo");
        const std::string r = it == conf.end() ? std::string() : strLower(strTrim(it->second));
        const bool tracking = !r.empty() && !(r == "no" || r == "0" || r == "off" || r == "apagado" || r == "quitado" || r == "false");   /* as the hub reads it */
        const optconflict::Verdict v = optconflict::check(optconflict::State().set(optconflict::kHeadTracking, tracking), optconflict::kHeadMotion);
        if (!v.allowed) {
          std::fprintf(stderr, "%s: %s\n", k.c_str(), idioma::tr(v.reason));
          return 1;
        }
      }
      /* a word order for the viewer (`dividido_suavizado=no`, `capa=ocultar`...) */
      palabras[k] = valor;
      dicho += "  " + k + " = " + valor + "\n";
      continue;
    }
    if (ajuste::esOrden(k)) {
      /* it is not a number of the viewer's: it is an order for the watcher (`overlay = 1` puts up the desktop overlay,
         `overlay = 0` removes it). There is also `ctl desktop on|off`, which is the same */
      const double num = leerNumero(valor.c_str());
      numeros[k] = num >= 0.5 ? 1.0 : 0.0;
      dicho += std::string("  ") + k + " = " + (numeros[k] >= 0.5 ? "1" : "0") +
               "   /* overlay del escritorio " + std::string(numeros[k] >= 0.5 ? "PUESTO" : "QUITADO") +
               ": lo atiende el hub, no el visor */\n";
      continue;
    }
    const ajuste::Clave *c = ajuste::buscarClave(k);
    if (!c) {
      std::fprintf(stderr, "no conozco ese numero: %s\n", k.c_str());
      std::fprintf(stderr, "se pueden:");
      for (const ajuste::Clave &cc : ajuste::claves()) std::fprintf(stderr, " %s", cc.nombre);
      std::fprintf(stderr, " (and `model PATH.onnx`, or each with `=`: `fase=0,004`)\n");
      return 2;
    }
    const double num = leerNumero(valor.c_str());
    double v = num;
    if (v < c->minimo) v = c->minimo;
    if (v > c->maximo) v = c->maximo;
    if (c->entero) v = std::floor(v + 0.5);
    numeros[k] = v;
    char b[32];
    std::snprintf(b, sizeof b, c->entero ? "%.0f" : "%.5f", v);
    if (v != num) dicho += "  (" + k + " topado a " + c->nombre + ": estaba fuera de " + std::to_string(c->minimo) + ".." + std::to_string(c->maximo) + "  )\n";
    dicho += std::string("  ") + c->nombre + " = " + b + "   /* " + c->etiqueta + " */\n";
  }
  std::string err;
  if (!ajuste::escribir(numeros, modelo, palabras, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("escrito en %s:\n%s", ajuste::rutaAjuste().c_str(), dicho.c_str());
  std::printf("el visor lo lee en una decima de segundo si esta abierto; si esta cerrado, queda "
              "esperando a la siguiente sesion\n");
  return 0;
}

/* `ctl shortcuts test`: registers the hub's global shortcuts, asks the desktop to fire each one (without a keyboard) and
   checks that they arrive; at the end it leaves them inactive. That way it is known whether the desktop accepts them
   without putting up a 3D session. `ctl shortcuts remove` just leaves them inactive. */
static int cmdAtajos(int argc, char **argv) {
  const std::string uno = argc > 0 ? strLower(argv[0]) : "test";
  if (uno == "remove") {
    AtajosGlobales::desactivar();
    std::printf("atajos globales del hub: inactivos (las teclas vuelven a las aplicaciones)\n");
    return 0;
  }
  AtajosGlobales at;
  std::string err;
  if (!at.abrir(&err)) {
    std::printf("no se pudieron registrar: %s\n", err.c_str());
    return 1;
  }
  at.ponerJuego(true);   /* (2.7.5) and the frame generation ones, as with 3D over a game */
  std::printf("registrados: %s\n", at.resumen().c_str());
  int bien = 0;
  for (const std::string &n : AtajosGlobales::nombres()) {
    const bool mandado = at.invocar(n);
    bool llego = false;
    for (int i = 0; i < 40 && !llego; i++) {   /* up to 400 ms */
      for (const std::string &p : at.pulsados())
        if (p == n) llego = true;
      if (!llego) usleep(10000);
    }
    std::printf("  %-10s %s\n", n.c_str(), !mandado ? "el escritorio no acepto la orden de prueba"
                                           : (llego ? "llega" : "NO llega"));
    if (llego) bien++;
  }
  at.cerrar();
  std::printf("%d de %zu atajos llegan; quedan inactivos hasta la proxima sesion 3D\n", bien,
              AtajosGlobales::nombres().size());
  return bien == (int)AtajosGlobales::nombres().size() ? 0 : 1;
}

static int cmdPreferencias(int argc, char **argv) {
  int n = 40;
  for (int i = 0; i + 1 < argc; i++)
    if (strLower(argv[i]) == "--last") n = std::atoi(argv[++i]);
  const std::vector<std::string> lineas = ajuste::historial(n);
  if (lineas.empty()) {
    std::printf("todavia no se apunto ningun cambio (%s)\n", ajuste::rutaHistorial().c_str());
    return 0;
  }
  std::printf("ultimos %d cambios guardados en %s:\n", (int)lineas.size(), ajuste::rutaHistorial().c_str());
  for (const std::string &l : lineas) std::printf("  %s\n", l.c_str());
  return 0;
}

/* The overlay FORCED on the monitor's desktop: the same the settings window's button does. `poner` writes `overlay = 1` in
   the adjustment file and the hub puts up the viewer with its lattice pattern over the desktop (panel in 3D, lens, pill and
   tracking); `quitar` writes `overlay = 0` and the hub dismisses it through the front door. `estado` tells what the hub is
   doing. Careful: the adjustment file is an ORDER and is rewritten WHOLE, so this order takes away the loose numbers that
   were written (the viewer already applied them, it does not miss them). */
static int cmdEscritorio(int argc, char **argv) {
  const std::string uno = argc > 0 ? strLower(argv[0]) : "status";
  if (uno == "status" || uno == "info") {
    const std::map<std::string, std::string> hub = ajuste::leerEstadoHub();
    if (hub.empty()) {
      std::printf("No watcher status in %s. Check that `spatialhub serve` is running.\n",
                  ajuste::rutaHub().c_str());
      return 1;
    }
    for (const auto &kv : hub) std::printf("  %-10s %s\n", kv.first.c_str(), kv.second.c_str());
    /* the hub writes there once per second: if the file is old, the service is gone and what it tells is a memory */
    std::error_code ec;
    const auto mt = std::filesystem::last_write_time(ajuste::rutaHub(), ec);
    if (!ec) {
      const long long viejos = (long long)std::chrono::duration_cast<std::chrono::seconds>(
                                   std::filesystem::file_time_type::clock::now() - mt).count();
      std::printf("  %-10s %lld segundos\n", "hace", viejos);
      if (viejos > 5)
        std::printf("  (stale status: use `spatialhub service restart` to start the service)\n");
    }
    return 0;
  }
  double valor = -1.0;
  if (uno == "on" || uno == "1") valor = 1.0;
  else if (uno == "off" || uno == "0") valor = 0.0;
  else {
    std::printf("usage: spatialhub ctl desktop [on|off|status]\n");
    return 2;
  }
  std::string err;
  if (!ajuste::escribir({{"overlay", valor}}, std::string(), &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("orden enviada al vigilante: overlay del escritorio %s\n", valor >= 0.5 ? "PUESTO" : "QUITADO");
  return 0;
}

/* Turning the 3D off or on from outside: it is the pill's ON/OFF switch sent through a file, the same as clicking the track
   with the mouse or pressing Ctrl+Shift+1 with the viewer in front. With the lattice off the window stays in its place and
   the panel goes back to 2D. */
static int cmd3D(int argc, char **argv) {
  const std::string uno = argc > 0 ? strLower(argv[0]) : "toggle";
  if (uno == "status" || uno == "info") {
    const std::map<std::string, std::string> est = ajuste::leerEstado();
    if (est.empty()) {
      std::printf("no hay visor abierto: %s esta vacio o no existe\n", ajuste::rutaEstado().c_str());
      return 1;
    }
    for (const char *k : {"trama", "capa"}) {
      const auto it = est.find(k);
      if (it != est.end()) std::printf("  %-12s %s\n", k, it->second.c_str());
    }
    return 0;
  }
  std::string valor;
  // The viewer's channel keeps its own words (apagar, encender, alternar).
  if (uno == "off" || uno == "0") valor = "apagar";
  else if (uno == "on" || uno == "1") valor = "encender";
  else if (uno == "toggle") valor = "alternar";
  else {
    std::printf("usage: spatialhub ctl 3d [on|off|toggle|status]\n");
    return 2;
  }
  std::string err;
  if (!ajuste::escribir(std::map<std::string, double>(), std::string(), {{"3d", valor}}, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("orden enviada al visor: 3D %s (con el visor enfocado es Ctrl+Shift+1, o picar el"
              " interruptor de la pastilla)\n", valor.c_str());
  return 0;
}

/* The legacy mode, through a file. It is the same door as the switch in the settings window's General tab: the lattice goes
   to the factory numbers, the converter that takes two views out of one is closed and the pill keeps just enough (switch,
   3D pop-out and support plane). It neither closes nor opens anything: the session that was open goes on, only how the
   image is put together changes. The value is written in serve.conf, so the next session starts the same way. */
static int cmdLegado(int argc, char **argv) {
  const std::string uno = argc > 0 ? strLower(argv[0]) : "toggle";
  if (uno == "status" || uno == "info") {
    const std::map<std::string, std::string> conf = ajuste::leerServeConf();
    const auto itC = conf.find("legado");
    std::printf("modo de legado pedido en serve.conf: %s\n",
                itC == conf.end() ? "no (los numeros finos de siempre mandan)" : itC->second.c_str());
    const std::map<std::string, std::string> est = ajuste::leerEstado();
    const auto itV = est.find("legado");
    if (itV != est.end())
      std::printf("modo de legado en el visor que esta en la pantalla: %s\n", itV->second.c_str());
    else
      std::printf("modo de legado en el visor: no hay visor leyendo el canal (o es de otra version)\n");
    return 0;
  }
  std::string valor;
  // The viewer's channel keeps its own words (apagar, encender, alternar).
  if (uno == "off" || uno == "0") valor = "apagar";
  else if (uno == "on" || uno == "1") valor = "encender";
  else if (uno == "toggle") valor = "alternar";
  else {
    std::printf("usage: spatialhub ctl legacy [on|off|toggle|status]\n");
    return 2;
  }
  std::string err;
  if (!ajuste::escribir(std::map<std::string, double>(), std::string(), {{"legado", valor}}, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  /* so that it is written for the next session: the watcher reads serve.conf when starting each viewer */
  if (valor != "alternar") {
    if (!ajuste::fijarEnServeConf("legado", valor == "encender" ? "si" : "no", &err))
      std::fprintf(stderr, "[legado] en el visor si, pero no se pudo escribir serve.conf: %s\n", err.c_str());
    else
      std::printf("ademas queda escrito en serve.conf (legado = %s) para la proxima sesion\n",
                  valor == "encender" ? "si" : "no");
  } else {
    std::printf("(`toggle` does not write serve.conf: use on or off to keep it for the next sessions)\n");
  }
  std::printf("orden enviada al visor: legado %s\n", valor.c_str());
  /* (3.0.6) legacy wins while it is on (option_conflicts.h): the same line the hub puts under the weave's numbers */
  if (valor == "encender")
    std::printf("%s\n", idioma::tr(optconflict::check(optconflict::State().set(optconflict::kLegacy), optconflict::kWeaveTuning).reason));
  return 0;
}

/* Showing or hiding the pill without touching the keyboard. It is the same order the Ctrl+Shift+F1 key gives inside the
   viewer, but sent through a file, and that is why it arrives even if another window kept the screen's keyboard (a
   full-screen page that piled up on top of the viewer, a game that grabs the keyboard, or the viewer minimised with `Tab`).
   The lattice and the tracking keep working: the only thing removed is the interface. */
/* the settings panel and its `cmdAjustes`: in panel_ajustes.cpp (v1.16) */

/* (v1.15) the appids of the installed games (without covers), for integ::vigilar */
static const std::vector<std::string> &idsJuegosSteam() {
  static std::vector<std::string> ids;
  ids.clear();
  for (const prefs::Juego &j : prefs::juegosSteam(false)) ids.push_back(j.id);
  return ids;
}

/* (1.98) `spatialhub stores`: what is found in Heroic, Lutris and Faugus (the games, their covers, whether each store is open) and what
   Integraciones puts in each game's fields there, without touching anything; `spatialhub stores write` writes what is missing, like the
   panel (with a store's window open, the service writes it when it closes) */
static int cmdStores(int argc, char **argv) {
  const std::string what = argc > 0 ? argv[0] : "list";
  std::vector<std::string> ids;
  for (const stores::Game &g : stores::games()) ids.push_back(g.id);
  if (what == "write") {
    const integ::Resultado r = integ::aplicar(ids, true);
    std::printf("written: %d · pending: %d%s%s\n", r.storesWritten, r.storesPending, r.storesError.empty() ? "" : " · error: ",
                r.storesError.c_str());
    for (int t : r.storesWaiting) std::printf("  %s is open: the service writes it when it closes\n", stores::info(t).name);
    return r.storesError.empty() ? 0 : 1;
  }
  if (what == "refresh") return accounts::refreshMain(argc > 1 ? argv[1] : "");   /* in the foreground, with its log */
  if (what == "signin" && argc > 2) {   /* the same as pasting the code in the panel: `spatialhub stores signin epic '<code>'` */
    int a = -1;
    for (int k = 0; k < accounts::kCount; k++)
      if (std::string(argv[1]) == accounts::key(k)) a = k;
    std::string err;
    if (a < 0 || !accounts::signIn(a, argv[2], &err)) {
      std::fprintf(stderr, "could not sign in: %s\n", a < 0 ? "which store? epic, gog or amazon" : err.c_str());
      return 1;
    }
    std::printf("signing in to %s in the background; check progress with `spatialhub stores`\n", accounts::name(a));
    return 0;
  }
  if ((what == "install" || what == "uninstall") && argc > 1) {   /* (phase 2) `spatialhub stores install epic:Sugar`, in the background */
    std::string err, title = argv[1];
    for (const stores::Game &g : stores::games())
      if (g.id == argv[1]) title = g.name;
    if (!accounts::startInstall(argv[1], title, what == "uninstall", &err)) {
      std::fprintf(stderr, "could not start: %s\n", err.empty() ? "is it a game of epic, gog or amazon?" : ("installing " + err).c_str());
      return 1;
    }
    std::printf("%s %s in the background\n", what == "install" ? "installing" : "uninstalling", title.c_str());
    return 0;
  }
  if (what == "cancel" && argc > 1) return accounts::cancelInstall(argv[1]) ? 0 : 1;
  if (what == "login-url" && argc > 1) {   /* the page to sign in */
    for (int k = 0; k < accounts::kCount; k++)
      if (std::string(argv[1]) == accounts::key(k)) {
        std::string err;
        const std::string url = accounts::loginUrl(k, &err);
        std::printf("%s\n", url.empty() ? err.c_str() : url.c_str());
        return url.empty() ? 1 : 0;
      }
    return 2;
  }
  if (what != "list" && what != "ver") {
    std::printf("usage: spatialhub stores [list|write|refresh [STORE]|login-url STORE|signin STORE CODE|install ID|uninstall ID|cancel ID]   (STORE: epic, gog, amazon; ID: epic:Sugar...)\n");
    return 2;
  }
  for (int a = 0; a < accounts::kCount; a++) {
    const accounts::Status s = accounts::status(a);
    std::printf("%-12s %s · %s%s%s%s\n", accounts::name(a), accounts::available(a) ? accounts::toolPath(a).c_str() : "(no tool)",
                s.signedIn ? "signed in" : "not signed in", s.user.empty() ? "" : (" as " + s.user).c_str(), s.refreshing ? " · refreshing" : "",
                s.error.empty() ? "" : (" · error: " + s.error).c_str());
  }
  const integ::Estado e = integ::cargar();
  for (int t = stores::kHeroic; t <= stores::kFaugus; t++)
    std::printf("%-7s %s%s · icon: %s\n", stores::info(t).name, stores::installed(t) ? "installed" : "not installed",
                stores::isOpen(t) ? " · open" : "", stores::iconFile(t).empty() ? "-" : stores::iconFile(t).c_str());
  for (const stores::Game &g : stores::games()) {
    const auto it = e.juegos.find(g.id);
    const integ::Recipe r = integ::recipeOf(e, g.id);
    const bool ok = stores::upToDate(g.id, r, it == e.juegos.end() ? std::string() : it->second.written);
    std::printf("\n%s  %s (%s)%s\n  cover: %s\n  file: %s\n  launch: ", g.id.c_str(), g.name.c_str(), g.detail.c_str(),
                ok ? "" : "  ← to write", g.cover.empty() ? "-" : g.cover.c_str(), stores::fileOf(g.id).c_str());
    for (const std::string &a : stores::commandFor(g.id)) std::printf("%s ", a.c_str());
    std::printf("\n");
    for (const stores::Field &f : stores::fields(g.id, r)) std::printf("  %-22s %s\n", f.name.c_str(), f.value.c_str());
  }
  return 0;
}

/* (v1.15) the integrations from the terminal: `ver` (the default) lists each game with its Steam line, what OdysseyVK would
   put in it and whether it still has to be written, without touching anything; `escribir` does what the panel does: with
   Steam closed it writes what is missing (with a copy of the file), with Steam open it leaves it for the service */
/* ---- (v1.18) `spatialhub mako`: MAKO FG, MAKO's frame generator (see mako.h) ----
   The FPS menu's and Integraciones' buttons do it (mako::lanzarInstalacion), and it can be done by hand */
/* (v1.18) `spatialhub effects [list|describe NAME|compile NAME|settings [APPID]]`: the ReShade effects (efectos.h) */
static int cmdEfectos(int argc, char **argv) {
  const std::string que = argc > 0 ? argv[0] : "list";
  const auto disp = efectos::disponibles();
  if (que == "list") {
    std::printf("carpeta: %s\n", efectos::carpeta().empty() ? "(ninguna)" : efectos::carpeta().c_str());
    for (const auto &[n, r] : disp) std::printf("  %-34s %s\n", n.c_str(), r.c_str());
    std::printf("%zu efectos\n", disp.size());
    return 0;
  }
  if (que == "settings") {
    const std::string app = argc > 1 ? argv[1] : "";
    const efectos::Ajustes a = efectos::cargar(app);
    std::printf("%s (%s) · puestos: %s\n", efectos::rutaAjustes(app).c_str(), a.propio ? "del juego" : "de todos", a.puestos ? "si" : "no");
    for (const efectos::Efecto &e : a.lista) {
      std::printf("  %s %s\n", e.activo ? "[x]" : "[ ]", e.nombre.c_str());
      for (const auto &kv : e.valores) std::printf("      %s = %s\n", kv.first.c_str(), kv.second.c_str());
    }
    return 0;
  }
  if ((que == "describe" || que == "compile") && argc > 1) {
    const auto it = disp.find(argv[1]);
    if (it == disp.end()) {
      std::fprintf(stderr, "no hay %s.fx en %s\n", argv[1], efectos::carpeta().c_str());
      return 1;
    }
    const auto t0 = std::chrono::steady_clock::now();
    if (que == "compile") {
      auto c = efectos::compilar(it->second, 3840, 2160, {});
      const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      if (!c->ok) {
        std::printf("%s: NO compila (%.0f ms)\n%s\n", argv[1], ms, c->error.c_str());
        return 1;
      }
      size_t palabras = 0;
      for (const auto &kv : c->spirv) palabras += kv.second.size();
      std::printf("%s: compila en %.0f ms · %zu puntos de entrada, %zu palabras de SPIR-V\n", argv[1], ms, c->spirv.size(), palabras);
      return 0;
    }
    const efectos::Descripcion d = efectos::describir(it->second);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s (%.0f ms): %s%s%s\n", argv[1], ms, d.ok ? "bien" : d.error.c_str(), d.usaProfundidad ? " · usa la profundidad" : "",
                d.computo ? " · con pases de computo" : "");
    for (const efectos::Control &c : d.controles)
      std::printf("  %-22s %-6s x%d  %g..%g paso %g  de fabrica %g %g  «%s»%s\n", c.nombre.c_str(),
                  c.tipo == efectos::Control::Bool ? "bool" : c.tipo == efectos::Control::Entero ? "entero" : c.tipo == efectos::Control::Lista ? "lista" : "real",
                  c.componentes, c.minimo, c.maximo, c.paso, c.defecto[0], c.defecto[1], c.rotulo.c_str(),
                  c.opciones.empty() ? "" : (" · " + std::to_string(c.opciones.size()) + " opciones").c_str());
    return d.ok ? 0 : 1;
  }
  /* (v1.18) the public sources: checking what is missing from each one and downloading only that (efectos_fuentes.cpp) */
  if (que == "sources") {
    std::vector<std::string> ids(argv + 1, argv + argc);
    return efectos::comprobarFuentes(ids, true);
  }
  if (que == "clean") {
    std::printf("%d duplicados borrados de lo bajado\n", efectos::limpiarDuplicados(true));
    return 0;
  }
  if (que == "remove" && argc > 1) {   /* (v1.18) a public source's files, to Quitadas/ID */
    std::string err;
    int n = 0;
    if (!efectos::quitarFuente(argv[1], &n, &err)) {
      std::fprintf(stderr, "no se pudo: %s\n", err.c_str());
      return 1;
    }
    std::printf("%d archivos de %s quitados (estan en %s/Quitadas/%s)\n", n, argv[1], efectos::carpeta().c_str(), argv[1]);
    return 0;
  }
  if (que == "download" && argc > 1) {
    std::string err;
    if (!efectos::bajarFuente(argv[1], &err)) {
      std::fprintf(stderr, "no se pudo: %s\n", err.c_str());
      return 1;
    }
    return 0;
  }
  std::fprintf(stderr, "usage: spatialhub effects [list | describe NAME | compile NAME | settings [APPID] | sources [ID ...] | download ID | remove ID | clean]\n");
  return 2;
}

/* (v1.18) `spatialhub ctl effects ENTRADA.png SALIDA.png [--depth PROF.png] [--times N] [EFECTO...]`: the effects chain on
   the card, without a window: the image as if it were a frame of the game (in BGRA, as it arrives from KWin) and the depth
   from a greyscale PNG (white = near, like the 3D's map). Without named effects, those of all the games (set even if they
   are not). It writes the output and how long it takes */
static int cmdPruebaEfectos(int argc, char **argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: spatialhub ctl effects INPUT.png OUTPUT.png [--depth DEPTH.png] [--times N] [EFFECT ...]\n");
    return 2;
  }
  const std::string entrada = argv[0], salida = argv[1];
  std::string rutaProf;
  int veces = 1, salW = 0, salH = 0;
  std::vector<std::string> nombres;
  for (int i = 2; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--depth" && i + 1 < argc) rutaProf = argv[++i];
    else if (a == "--times" && i + 1 < argc) veces = std::max(1, std::atoi(argv[++i]));
    else if (a == "--output-size" && i + 1 < argc) std::sscanf(argv[++i], "%dx%d", &salW, &salH);   /* (v1.23) the background, larger than the input */
    else nombres.push_back(a);
  }
  int w = 0, h = 0;
  std::vector<uint8_t> rgba;
  if (!pngLoadRGBA(entrada, w, h, rgba)) {
    std::fprintf(stderr, "no se pudo leer %s\n", entrada.c_str());
    return 1;
  }
  efectos::Ajustes aj;
  if (nombres.empty()) {
    aj = efectos::cargar("");
  } else {
    const efectos::Ajustes fab = efectos::deFabrica();
    for (const std::string &escrito : nombres) {
      /* (v1.18) with values: NOMBRE:Clave=valor,Clave=valor (the upscaling: OdysseyVK_Reescalado:Paso=2,Nitidez=0.5) */
      const size_t dp = escrito.find(':');
      const std::string n = escrito.substr(0, dp);
      efectos::Efecto e;
      e.nombre = n;
      for (const efectos::Efecto &f : fab.lista)
        if (f.nombre == n) e = f;
      for (size_t i = dp == std::string::npos ? escrito.size() : dp + 1; i < escrito.size();) {
        const size_t fin = std::min(escrito.find(',', i), escrito.size()), ig = escrito.find('=', i);
        if (ig != std::string::npos && ig < fin) e.fijar(escrito.substr(i, ig - i), escrito.substr(ig + 1, fin - ig - 1));
        i = fin + 1;
      }
      e.activo = true;
      aj.lista.push_back(e);
    }
  }
  aj.puestos = true;
  VkDev dev;
  std::string err;
  if (!dev.init({}, &err) || !dev.createDevice({}, VK_NULL_HANDLE, &err)) {
    std::fprintf(stderr, "Vulkan: %s\n", err.c_str());
    return 1;
  }
  std::printf("tarjeta: %s · %dx%d\n", dev.deviceName().c_str(), w, h);
  /* uploads an RGBA image to an image on the card (in GENERAL), with its format */
  auto subir = [&](const std::vector<uint8_t> &px, int iw, int ih, VkFormat f, size_t bpp, VkImg &out) -> bool {
    if (!dev.createImage(iw, ih, f, VK_IMAGE_USAGE_SAMPLED_BIT, out, &err)) return false;
    VkBuffer b = VK_NULL_HANDLE;
    VkDeviceMemory m = VK_NULL_HANDLE;
    if (!dev.createBuffer((VkDeviceSize)iw * ih * bpp, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, b, m, &err))
      return false;
    void *p = nullptr;
    vkMapMemory(dev.device(), m, 0, VK_WHOLE_SIZE, 0, &p);
    std::memcpy(p, px.data(), (size_t)iw * ih * bpp);
    vkUnmapMemory(dev.device(), m);
    VkCommandBuffer cb = dev.beginOneTime(&err);
    VkImageMemoryBarrier ba{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    ba.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, ba.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    ba.srcQueueFamilyIndex = ba.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    ba.image = out.img, ba.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}, ba.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &ba);
    VkBufferImageCopy c{};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = {(uint32_t)iw, (uint32_t)ih, 1};
    vkCmdCopyBufferToImage(cb, b, out.img, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
    const bool ok = dev.endOneTime(cb, &err);
    vkDestroyBuffer(dev.device(), b, nullptr);
    vkFreeMemory(dev.device(), m, nullptr);
    return ok;
  };
  std::vector<uint8_t> bgra = rgba;
  for (size_t k = 0; k < bgra.size(); k += 4) std::swap(bgra[k], bgra[k + 2]);
  VkImg fuente, prof;
  if (!subir(bgra, w, h, VK_FORMAT_B8G8R8A8_UNORM, 4, fuente)) {
    std::fprintf(stderr, "fuente: %s\n", err.c_str());
    return 1;
  }
  int pw = 0, ph = 0;
  if (!rutaProf.empty()) {
    std::vector<uint8_t> pr;
    if (!pngLoadRGBA(rutaProf, pw, ph, pr)) {
      std::fprintf(stderr, "no se pudo leer %s\n", rutaProf.c_str());
      return 1;
    }
    std::vector<uint8_t> rg((size_t)pw * ph * 2);
    for (size_t k = 0; k < (size_t)pw * ph; k++) rg[k * 2] = rg[k * 2 + 1] = pr[k * 4];
    if (!subir(rg, pw, ph, VK_FORMAT_R8G8_UNORM, 2, prof)) {
      std::fprintf(stderr, "profundidad: %s\n", err.c_str());
      return 1;
    }
  }
  int rc = 0;
  {
    CadenaEfectos cadena;
    cadena.iniciar(&dev);
    cadena.ajustar(aj);
    cadena.fijarSalida(salW, salH);
    const int ow = salW > 0 && salH > 0 ? salW : w, oh = salW > 0 && salH > 0 ? salH : h;
    VkImageView vista = VK_NULL_HANDLE;
    const auto t0 = std::chrono::steady_clock::now();
    while (!cadena.preparar(w, h, &vista) && std::chrono::steady_clock::now() - t0 < std::chrono::seconds(20)) ::usleep(5000);
    const double msArmar = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s (lista en %.0f ms)\n", cadena.resumen().c_str(), msArmar);
    if (!vista) {
      std::fprintf(stderr, "la cadena no quedo lista\n");
      rc = 1;
    } else {
      double mejor = 1e9;
      for (int v = 0; v < veces; v++) {
        VkCommandBuffer cb = dev.beginOneTime(&err);
        const auto t1 = std::chrono::steady_clock::now();
        cadena.grabar(cb, fuente.img, w, h, prof.img, pw, ph);
        dev.endOneTime(cb, &err);
        vkDeviceWaitIdle(dev.device());
        mejor = std::min(mejor, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count());
      }
      std::printf("una pasada: %.2f ms (la mejor de %d, con el envio)\n", mejor, veces);
      VkBuffer b = VK_NULL_HANDLE;
      VkDeviceMemory m = VK_NULL_HANDLE;
      dev.createBuffer((VkDeviceSize)ow * oh * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                       VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, b, m, &err);
      VkCommandBuffer cb = dev.beginOneTime(&err);
      VkBufferImageCopy c{};
      c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      c.imageExtent = {(uint32_t)ow, (uint32_t)oh, 1};
      vkCmdCopyImageToBuffer(cb, cadena.imagenSalida(), VK_IMAGE_LAYOUT_GENERAL, b, 1, &c);
      dev.endOneTime(cb, &err);
      vkDeviceWaitIdle(dev.device());
      void *p = nullptr;
      vkMapMemory(dev.device(), m, 0, VK_WHOLE_SIZE, 0, &p);
      std::vector<uint8_t> out((size_t)ow * oh * 4);
      std::memcpy(out.data(), p, out.size());
      vkUnmapMemory(dev.device(), m);
      vkDestroyBuffer(dev.device(), b, nullptr);
      vkFreeMemory(dev.device(), m, nullptr);
      for (size_t k = 3; k < out.size(); k += 4) out[k] = 255;
      if (!glPngSave(salida, ow, oh, out.data())) rc = 1;
      double dif = 0.0;
      if (ow == w && oh == h)
        for (size_t k = 0; k < out.size(); k++)
          if (k % 4 != 3) dif += std::abs((int)out[k] - (int)rgba[k]);
      std::printf("salida: %s (%dx%d) · diferencia media con la entrada %.2f/255\n", salida.c_str(), ow, oh, dif / ((double)w * h * 3));
    }
    cadena.destruir();
  }
  dev.destroyImg(fuente);
  if (prof.valid()) dev.destroyImg(prof);
  return rc;
}

/* ---- (2.6.19) `spatialhub neural status [full|small] [--verify]` ---- Groundwork for a neural pass of our own (Rodolfo:
   «puede extraer el oficial como neuralforge», «no los distribuye, el usuario lo pone»): says whether a model THE USER
   extracted from their own nvngx_dlssnr.dll is on this machine, where, what it came from and whether it is whole
   (neural_model.h). It runs nothing and fetches nothing. `--verify` also hashes every stage file (it reads 148 MB).
   Returns 0 with a whole model, 1 without */
/* (2.7.2) `spatialhub neural switch [ours|forge|toggle|status] [APPID]`: in a game that runs with both renderers in it,
   which one acts (neural_switch.h). Without a word it says who acts now. 0: done · 1: not done, with the reason */
static int cmdNeuralSwitch(int argc, char **argv) {
  std::string what = "status", app;
  for (int i = 0; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "ours" || a == "forge" || a == "toggle" || a == "status") what = a;
    else app = a;
  }
  const neuralswitch::Plugin plugin = neuralswitch::pluginOf(app);
  if (!plugin.found) {
    std::printf("no game with SpatialHub's neural rendering in it is running%s%s\n", app.empty() ? "" : " for ", app.c_str());
    return 1;
  }
  const neuralingame::Loaded loaded = neuralswitch::loadedIn(plugin.pid);
  const neuralswitch::Who now = neuralswitch::acting(plugin);
  if (what == "status") {
    std::printf("game %s (process %ld): %s · acting now: %s · ours: %s, %s, network %s%s%s, %.2f ms on the card\n", plugin.app.c_str(), plugin.pid,
                loaded.both ? "Neural Forge and SpatialHub's renderer both in it" : loaded.ours ? "only SpatialHub's renderer in it" : "opened another way",
                neuralswitch::name(now), plugin.holding ? "holding" : "not holding", plugin.placementNow.c_str(), plugin.network.c_str(),
                plugin.reason.empty() ? "" : ": ", plugin.reason.c_str(), plugin.networkMs);
    return 0;
  }
  if (!loaded.both) {
    std::printf("game %s was not opened with both renderers in it: the choice applies when it is opened again\n", plugin.app.c_str());
    return 1;
  }
  const bool toOurs = what == "ours" || (what == "toggle" && now != neuralswitch::Who::Ours);
  const neuralswitch::Done done = toOurs ? neuralswitch::toOurs(plugin) : neuralswitch::toForge(plugin);
  if (!done.ok) {
    std::printf("not switched: %s\n", done.why.c_str());
    return 1;
  }
  std::printf("%s acts now in game %s (%.2f s)\n", toOurs ? "SpatialHub's renderer" : "Neural Forge", plugin.app.c_str(), done.seconds);
  return 0;
}

static int cmdNeural(int argc, char **argv) {
  if (argc >= 1 && std::strcmp(argv[0], "switch") == 0) return cmdNeuralSwitch(argc - 1, argv + 1);
  std::string network = "full";
  bool check = false, known = argc >= 1 && std::strcmp(argv[0], "status") == 0;
  for (int i = 1; i < argc && known; i++) {
    const std::string a = argv[i];
    if (a == "full" || a == "small") network = a;
    else if (a == "--verify") check = true;
    else known = false;
  }
  if (!known) {
    std::fprintf(stderr, "usage: spatialhub neural status [full|small] [--verify]\n       spatialhub neural switch [ours|forge|toggle|status] [APPID]\n");
    return 2;
  }
  const char *home = std::getenv("HOME"), *data = std::getenv("XDG_DATA_HOME"), *named = std::getenv("SPATIALHUB_NEURAL_MODEL");
  std::vector<std::string> looked;
  neuralmodel::Model m =
      neuralmodel::find(neuralmodel::candidates(network, home ? home : "", data ? data : "", named ? named : ""), &looked);
  if (!m.found) {
    std::printf("[neural] no «%s» model on this machine. SpatialHub does not include NVIDIA's network and does not download it.\n",
                network.c_str());
    std::printf("[neural] It uses one you extracted from your own nvngx_dlssnr.dll (Neural Forge: Setup, «Extract from DLL», or\n"
                "[neural] `neural-forge-cli extract-model DIR`), looked for in:\n");
    for (const std::string &dir : looked) std::printf("[neural]   %s\n", dir.c_str());
    return 1;
  }
  std::printf("[neural] «%s» model in %s (%s)\n", m.network.empty() ? network.c_str() : m.network.c_str(), m.dir.c_str(),
              m.origin == "neural-forge" ? "Neural Forge's extraction, used where it is" : m.origin == "spatialhub" ? "SpatialHub's folder"
                                                                                                                 : "named by SPATIALHUB_NEURAL_MODEL");
  std::printf("[neural] from %s build %s · %zu stages, %d tensors, %.1f MB\n", m.sourceFile.empty() ? "?" : m.sourceFile.c_str(),
              m.build.empty() ? "?" : m.build.c_str(), m.stages.size(), m.tensors, (double)m.bytes / 1e6);
  if (m.whole && check) neuralmodel::verify(m);
  if (!m.whole) {
    std::printf("[neural] not usable: %s. Extract it again.\n", m.problem.c_str());
    return 1;
  }
  std::printf("[neural] %s\n", check ? "every stage file matches the SHA-256 of its manifest"
                                     : "every stage file is there with its size (--verify also checks their SHA-256)");
  std::printf("[neural] nothing runs it yet: this only finds and checks the model\n");
  return 0;
}

/* (2.8.0) `spatialhub plugin`: the plugin catalogue from the terminal, in plain `key value` lines (plugin_catalog.h) */
static const char *pluginStateName(plugins::State s) {
  switch (s) {
  case plugins::State::Integrated: return "integrated";
  case plugins::State::InstalledUser: return "installed-user";
  case plugins::State::InstalledSystem: return "installed-system";
  case plugins::State::Detected: return "detected";
  case plugins::State::NotInstalled: break;
  }
  return "not-installed";
}
static const char *pluginInstallName(plugins::Install i) {
  switch (i) {
  case plugins::Install::Integrated: return "integrated";
  case plugins::Install::Package: return "package";
  case plugins::Install::Download: return "download";
  case plugins::Install::DetectOnly: return "detect-only";
  }
  return "";
}
/* (3.0.14) `spatialhub report capture [--pid PID] [--out FILE]`: what a frozen or broken game looks like, into one text file for a bug
   report (report_capture.h). It reads only and sends nothing: it prints where the file is and the size of each section. A desktop
   shortcut can run it while a game is frozen */
/* (3.0.56) `spatialhub crash`: the games Smoke saw die (crash_report.h). `report ID` is the user's yes from a terminal: it prepares
   the report and prints it with where it is; it opens nothing (the panel's page opens the browser) */
static int cmdCrash(int argc, char **argv) {
  const std::string what = argc > 0 ? argv[0] : "list";
  if (what == "list") {
    const std::vector<crashreport::Record> all = crashreport::records();
    if (all.empty()) std::printf("No game died under Smoke's watch (%s)\n", crashreport::crashDir().c_str());
    for (const crashreport::Record &r : all) {
      char when[32];
      const time_t w = (time_t)r.when;
      std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", std::localtime(&w));
      std::printf("%s  %s  %-9s %s (app %s): %s%s\n", r.id.c_str(), when, r.state.c_str(), r.game.c_str(), r.appid.c_str(), r.cause.c_str(),
                  r.suspectWhat.empty() ? "" : ("; suspect: " + r.suspectWhat).c_str());
    }
    return 0;
  }
  if (argc < 2 || !crashreport::validId(argv[1])) {
    std::fputs("usage: spatialhub crash [list|show ID|report ID|dismiss ID]\n", stderr);
    return 2;
  }
  crashreport::Record r;
  if (!crashreport::loadRecord(argv[1], &r)) {
    std::fprintf(stderr, "No crash %s in %s\n", argv[1], crashreport::crashDir().c_str());
    return 1;
  }
  if (what == "show") {
    std::string log;
    readSmallFile(crashreport::sessionLogPath(r.id), log);
    std::printf("%s (app %s): %s\nkind %s, confidence %d of 3, state %s\n%s%s", r.game.c_str(), r.appid.c_str(), r.cause.c_str(), r.kind.c_str(),
                r.confidence, r.state.c_str(), r.suspectWhat.empty() ? "" : ("suspect: " + r.suspectWhat + "\n").c_str(),
                r.action == "smoke-off" ? "the report's page in the panel can switch it off for this game\n" : "");
    std::printf("\n%s\nsession log: %s\n", crashreport::sectionOf(log, "steps").c_str(), crashreport::sessionLogPath(r.id).c_str());
    return 0;
  }
  if (what == "dismiss") return crashreport::setState(r.id, "dismissed") ? 0 : 1;
  if (what == "report") {
    std::string log;
    readSmallFile(crashreport::sessionLogPath(r.id), log);
    const crashreport::Draft d = crashreport::draftOf(r, log);
    const std::string text = "# " + crashreport::title(d) + "\n\n" + crashreport::body(d, r.id + "-session.log");
    if (!crashreport::writeFile(crashreport::draftPath(r.id), text)) return 1;
    crashreport::setState(r.id, "accepted");
    bool whole = true;
    const std::string u = crashreport::url("https://github.com/the-cave-dweller/SpatialHub", d, r.id + "-session.log", &whole);
    std::printf("%s\n---\nreport: %s\nsession log to attach: %s\naddress: %zu letters (%s)\n", text.c_str(), crashreport::draftPath(r.id).c_str(),
                crashreport::sessionLogPath(r.id).c_str(), u.size(), whole ? "the whole report fits" : "too long: paste the report from the file");
    return 0;
  }
  std::fputs("usage: spatialhub crash [list|show ID|report ID|dismiss ID]\n", stderr);
  return 2;
}

/* (3.0.24) `spatialhub smoke`: what Smoke, the layer's crash monitor (capa/feature_guard.h) switched off in each game, and turning it back on */
static int cmdGuard(int argc, char **argv) {
  const std::string what = argc > 0 ? argv[0] : "list";
  const std::string path = fguard::storePath();
  if (what == "list") {
    const std::vector<fguard::Record> recs = fguard::readStore(path);
    if (recs.empty()) {
      std::printf("Smoke has reduced or switched nothing off (%s)\n", path.c_str());
      return 0;
    }
    for (const fguard::Record &r : recs) {
      char when[32] = "?";
      const time_t w = (time_t)r.when;
      std::strftime(when, sizeof when, "%Y-%m-%d %H:%M", std::localtime(&w));
      std::printf("%-10s %-12s %s since %s (SpatialHub %s): %s\n", r.app.c_str(), r.feature.c_str(), r.level.c_str(), when, r.version.c_str(),
                  r.why.c_str());
    }
    std::printf("`spatialhub smoke on APPID [FEATURE]` hands it back, `spatialhub smoke keep APPID [FEATURE]` keeps it whole (features: depth-copy, hud-mask)\n");
    return 0;
  }
  if (what == "keep" && argc >= 2) {   /* the user's override: full feature in that game whatever it costs */
    const std::string feature = argc >= 3 ? argv[2] : "depth-copy";
    if (fguard::featureOf(feature) < 0) {
      std::fprintf(stderr, "unknown feature %s (depth-copy, hud-mask)\n", feature.c_str());
      return 2;
    }
    fguard::Record r{argv[1], feature, ODYSSEYVK_VERSION, "kept whole by the user", (long)::time(nullptr)};
    r.level = "kept";
    if (!fguard::remember(path, r)) return 1;
    std::printf("Game %s: Smoke leaves %s whole from its next start, even if it slows the game (`spatialhub smoke on %s %s` hands it back to Smoke)\n",
                argv[1], feature.c_str(), argv[1], feature.c_str());
    return 0;
  }
  if (what == "on" && argc >= 2) {
    const std::string feature = argc >= 3 ? argv[2] : "";
    if (!feature.empty() && fguard::featureOf(feature) < 0) {
      std::fprintf(stderr, "unknown feature %s (depth-copy, hud-mask)\n", feature.c_str());
      return 2;
    }
    const int n = fguard::forget(path, argv[1], feature);
    std::printf(n ? "Turned back on in game %s: %s (from its next start)\n" : "Nothing was off in game %s%s\n", argv[1],
                n ? (feature.empty() ? "everything Smoke had reduced or switched off" : feature.c_str()) : "");
    return 0;
  }
  std::fputs("usage: spatialhub smoke [list|on APPID [FEATURE]|keep APPID [FEATURE]]  (FEATURE: depth-copy, hud-mask)\n", stderr);
  return 2;
}

static int cmdReport(int argc, char **argv) {
  const std::string sub = argc >= 1 ? argv[0] : "";
  if (sub != "capture") {
    std::fprintf(stderr, "usage: spatialhub report capture [--pid PID] [--out FILE]\n");
    return 2;
  }
  reportcapture::Options o;
  std::string out;
  for (int k = 1; k < argc; k++) {
    const std::string a = argv[k];
    if (a == "--pid" && k + 1 < argc) o.pid = std::atol(argv[++k]);
    else if (a == "--out" && k + 1 < argc) out = argv[++k];
    else {
      std::fprintf(stderr, "[report] unknown option %s\n", a.c_str());
      return 2;
    }
  }
  const reportcapture::Result r = reportcapture::collect(o);
  const std::string path = reportcapture::save(r.text, out);
  if (path.empty()) {
    std::fprintf(stderr, "[report] could not write the capture\n");
    return 1;
  }
  std::printf("[report] %s (%zu KB, nothing was sent)\n", path.c_str(), (r.text.size() + 1023) / 1024);
  for (const auto &[name, size] : reportcapture::sectionSizes(r.text)) std::printf("  %-48s %6.1f KB\n", name.c_str(), (double)size / 1024.0);
  return 0;
}

/* (3.0.34) Rodolfo: «al dar Actualizar se dé foco a la terminal de atrás». The terminal an update opens (runInTerminal) is found by its
   title through the window manager and activated, and kept above the panel: it was coming up behind it. The window is awaited
   by the update's own loop (pluginupdates::terminalRaiser), this just answers each try */
static void installTerminalRaiser() {
#ifdef HAVE_WAYLAND_WM
  pluginupdates::terminalRaiser() = [](const std::string &title) {
    static std::unique_ptr<WindowMonitor> wm;
    static bool unavailable = false;
    /* the tests (SPATIALHUB_TEST_STANDINS) never reach the user's windows, even though the compositor's socket is found without a session */
    if (unavailable || title.empty() || !plugins::envOr("SPATIALHUB_TEST_STANDINS", "").empty()) return true;
    std::string err;
    if (!wm) {
      wm = std::make_unique<WindowMonitor>();
      if (!wm->open(&err)) {
        unavailable = true;
        std::printf("[plugins] no window manager to raise the terminal: %s\n", err.c_str());
        std::fflush(stdout);
        return true;
      }
    }
    wm->settle(80, 6);
    for (const WindowInfo &w : wm->windows()) {
      if (!w.mapped || w.title.find(title) == std::string::npos) continue;
      if (w.minimized()) wm->setState(w.uuid, WindowInfo::Minimized, false, &err);
      const bool active = wm->setState(w.uuid, WindowInfo::Active, true, &err);
      wm->setState(w.uuid, WindowInfo::KeepAbove, true, &err);   /* above the panel, which may itself be kept above */
      wm->settle(80, 6);
      std::printf("[plugins] the terminal window \"%s\" is in front%s\n", title.c_str(), active ? "" : " (not active: the compositor refused)");
      std::fflush(stdout);
      return true;
    }
    return false;
  };
#endif
}

/* (3.0.34) `ctl raise-window --title TEXT [--seconds N]`: the same lookup an update's terminal gets (installTerminalRaiser): the window whose title
   holds TEXT is activated and kept above, awaited up to N seconds (10). 0 when it was raised, 1 when no such window appeared. It lets that code be
   tried on any window, in a compositor of its own */
static int cmdRaiseWindow(int argc, char **argv) {
  const std::string title = flag(argc, argv, "--title");
  if (title.empty()) {
    std::fprintf(stderr, "usage: spatialhub ctl raise-window --title TEXT [--seconds N]\n");
    return 2;
  }
  const std::string secs = flag(argc, argv, "--seconds");
  const double limit = secs.empty() ? 10.0 : std::max(0.5, std::atof(secs.c_str()));
  installTerminalRaiser();
  const auto start = std::chrono::steady_clock::now();
  for (;;) {
    if (pluginupdates::terminalRaiser() && pluginupdates::terminalRaiser()(title)) {
      /* the lambda also answers true when there is no compositor: tell that apart by looking for the window again */
      return 0;
    }
    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() > limit) return 1;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }
}

static int cmdPlugin(int argc, char **argv) {
  const std::string sub = argc >= 1 ? argv[0] : "list";
  const auto facts = [] {
    plugins::Facts f;
    const std::string desk = plugins::envOr("XDG_CURRENT_DESKTOP", "");
    f.desktop = desk.find("KDE") != std::string::npos ? "kde" : desk.find("GNOME") != std::string::npos ? "gnome" : std::string();
    f.wayland = std::getenv("WAYLAND_DISPLAY") != nullptr;
    f.layer = plugins::layerWithEnv("ODYSSEYVK");
    f.nvidia = ::access("/proc/driver/nvidia/version", F_OK) == 0;
    f.rtx40 = plugins::neuralCardHere();   /* (3.0.12) */
    f.monitor3d = true;   /* the terminal does not know which monitor the panel is on: a 3D plugin is not held against it */
    return f;
  };
  const auto items = [&] {
    static std::vector<plugins::Installed> inst;
    inst = plugins::installed();
    return plugins::catalogue(inst, facts(), plugins::choices());
  };
  if (sub == "list") {
    for (const plugins::Item &it : items()) {
      std::printf("id %s category %s state %s enabled %s applies %s install %s homepage %s\n", it.entry.id.c_str(), it.entry.category.c_str(),
                  pluginStateName(it.state), it.enabled ? "yes" : "no", it.applies() ? "yes" : ("no:" + it.unmet).c_str(),
                  pluginInstallName(it.entry.install), it.entry.homepage.c_str());
    }
    return 0;
  }
  if ((sub == "enable" || sub == "disable") && argc >= 2) {
    const std::string id = argv[1];
    bool known = false;
    for (const plugins::Item &it : items()) known = known || it.entry.id == id;
    if (!known) {
      std::fprintf(stderr, "plugin: unknown plugin %s\n", id.c_str());
      return 1;
    }
    plugins::Choice c = plugins::choices()[id];
    c.enabled = sub == "enable" ? 1 : 0;
    std::string serveKey, serveErr;   /* a feature with its old serve.conf switch (Fondos: `fondos`) keeps it */
    for (const plugins::Item &it : items())
      if (it.entry.id == id) serveKey = it.entry.serveConfKey;
    if (!serveKey.empty() ? !ajuste::fijarEnServeConf(serveKey, c.enabled ? "si" : "no", &serveErr) : !plugins::setChoice(id, c)) {
      std::fprintf(stderr, "plugin: cannot write %s\n", plugins::choicesPath().c_str());
      return 1;
    }
    std::printf("%s %s\n", id.c_str(), sub == "enable" ? "enabled" : "disabled");
    return 0;
  }
  if (sub == "remove" && argc >= 2) {
    const std::string id = argv[1];
    bool settingsToo = false;
    for (int i = 2; i < argc; i++) settingsToo = settingsToo || std::string(argv[i]) == "--settings";
    for (const plugins::Item &it : items()) {
      if (it.entry.id != id) continue;
      const plugins::Removal r = pluginupdates::removalOf(it, pluginactions::distroTag());
      if (it.state == plugins::State::NotInstalled) {
        std::fprintf(stderr, "plugin: %s is not installed\n", id.c_str());
        return 1;
      }
      if (r.how == plugins::RemoveHow::Folder) {
        std::string err;
        if (!plugins::removeUserPlugin(r, settingsToo, &err)) {
          std::fprintf(stderr, "plugin: cannot remove %s: %s\n", r.folder.c_str(), err.c_str());
          return 1;
        }
        std::printf("%s removed%s\n", id.c_str(), settingsToo ? " with its settings" : " (settings kept)");
        return 0;
      }
      /* (3.0.34) the ways SpatialHub can do itself (a package through pkexec, a Flatpak, the tool's own uninstaller) are run here */
      if (r.how == plugins::RemoveHow::PackageManager || r.how == plugins::RemoveHow::Command) {
        const int rc = pluginupdates::runRemoval(r);
        if (rc == 0) std::printf("%s removed\n", id.c_str());
        else std::fprintf(stderr, "plugin: %s was not removed (%s)\n", id.c_str(), rc == 7 ? "the password was not given" : rc == 126 ? "refused by the tests' guard" : "it failed");
        return rc == 0 ? 0 : 1;
      }
      if (r.how == plugins::RemoveHow::Not && it.state == plugins::State::Detected)
        std::printf("%s cannot be removed from here: no package, Flatpak or uninstaller of its own is known%s%s\n", id.c_str(),
                    it.entry.homepage.empty() ? "" : "\nhomepage ", it.entry.homepage.c_str());
      else if (r.how == plugins::RemoveHow::ItsOwn) std::printf("remove-with its own uninstaller\nhomepage %s\n", it.entry.homepage.c_str());
      else std::printf("%s ships with SpatialHub: turn it off with `plugin disable %s`, it is not removed apart\n", id.c_str(), id.c_str());
      return 1;
    }
    std::fprintf(stderr, "plugin: unknown plugin %s\n", id.c_str());
    return 1;
  }
  if (sub == "install-workshop") return installWorkshopPackage();   /* (3.0) */
  /* (3.0.2) plugin updates (plugin_updates.h): `updates` looks and lists, `update` installs now, `rollback` goes back */
  if (sub == "updates" || sub == "update") {
    pluginupdates::Options o;
    o.host = ODYSSEYVK_VERSION;
    bool quiet = false;
    for (int i = 1; i < argc; i++) {
      const std::string a = argv[i];
      if (sub == "updates" && a == "--auto") o.autoApply = true;
      else if (sub == "updates" && a == "--force") o.force = true;
      else if (sub == "updates" && a == "--quiet") quiet = true;
      else if (sub == "updates" && a == "--max-age" && i + 1 < argc) o.maxAge = std::max(0L, std::atol(argv[++i]));
      else if (sub == "update" && o.apply.empty()) o.apply = a == "--all" ? "*" : a;
      else {
        std::fprintf(stderr, "usage: spatialhub plugin updates [--auto] [--force] [--max-age SECONDS] [--quiet]\n"
                             "       spatialhub plugin update ID|--all\n");
        return 2;
      }
    }
    if (sub == "update" && o.apply.empty()) {
      std::fputs("usage: spatialhub plugin update ID|--all\n", stderr);
      return 2;
    }
    /* one look at a time: the service's automatic one gives way, one asked for waits */
    const int held = pluginupdates::lock(!o.autoApply);
    if (held < 0) {
      if (!quiet) std::printf("another look for plugin updates is running\n");
      return 0;
    }
    const std::vector<plugins::Item> all = items();
    if (o.apply != "" && o.apply != "*") {
      const plugins::Item *it = nullptr;
      for (const plugins::Item &x : all)
        if (x.entry.id == o.apply) it = &x;
      if (!it || it->state == plugins::State::NotInstalled) {
        std::fprintf(stderr, "plugin: %s is not installed\n", o.apply.c_str());
        return 1;
      }
      /* (3.0.8) a tool from a distribution package (gamescope): its package manager through pkexec. (3.0.20) And each install of
         MAKO Renderer the way it came (pluginupdates::updateTool): the AUR helper in a terminal window, its official Arch package or
         its per-user archive from MAKO's own release, checked; waiting while a game holds its layer */
      if (!pluginupdates::sourceOf(*it).installable && !pluginupdates::sourceOf(*it).repo.empty()) {
        pluginupdates::State st = pluginupdates::readState(o.apply);
        if (st.via.empty() || st.status != "newer") {
          pluginupdates::run({*it}, o);
          st = pluginupdates::readState(o.apply);
        }
        if (st.status == "newer" && !pluginupdates::toolKind(st).empty()) {
          ::close(held);
          if (st.via.rfind("package:", 0) == 0) pluginupdates::packageSourceOf(st.via.substr(8), &st.pkgSource, &st.repoVersion);
          pluginupdates::ToolTexts tx;
          tx.terminal.title = idioma::trf("SpatialHub: actualizando {} a la {} con tu ayudante de AUR (Arch User Repository). Revisa lo que pregunte y responde aquí.",
                                          {it->entry.name, st.latest});
          tx.terminal.close = idioma::tr("Pulsa Intro para cerrar esta ventana.");
          tx.terminal.windowTitle = idioma::trf("SpatialHub · actualizar {}", {it->entry.name});
          installTerminalRaiser();
          const int rc = pluginupdates::updateTool(*it, pluginupdates::sourceOf(*it), pluginactions::distroTag(), tx, (long)::time(nullptr), &st);
          const std::string name = st.via.rfind("package:", 0) == 0 ? st.via.substr(8) : st.via;
          if (rc == 0) {
            std::printf("[plugins] %s updated from %s to %s (%s)\n", o.apply.c_str(), st.appliedFrom.c_str(), st.applied.c_str(),
                        pluginupdates::toolKind(st).c_str());
            avisoPropio(idioma::trf("{} actualizado a {}", {it->entry.name, st.applied}), {}, 8);
          } else if (rc == 4 && st.result == "decky") {
            std::printf("%s was installed by MAKO Decky: update it there\n", o.apply.c_str());
          } else if (rc == 4) {
            std::printf("%s comes from outside the distribution's repositories and no AUR helper is installed: %s\n", name.c_str(),
                        pluginupdates::aurPage(name).c_str());
          } else if (rc == 8) {
            std::printf("no terminal window could be opened: run it yourself: %s\n", pluginupdates::aurUpdateCommand(name).c_str());
          } else if (rc == 6 && pluginupdates::toolKind(st) == "repo") {
            std::printf("pkexec is not installed: run it in a terminal: %s\n",
                        pluginupdates::packageUpgradeCommand(pluginactions::distroTag(), name, true).c_str());
          } else {
            std::printf("%s did not update: %s\n", o.apply.c_str(), st.resultDetail.c_str());
          }
          std::fflush(stdout);
          return rc;
        }
        if (st.status == "current" || st.status == "applied") {
          std::printf("%s is up to date (%s)\n", o.apply.c_str(), st.installed.c_str());
          return 0;
        }
      }
      if (!pluginupdates::sourceOf(*it).installable) {
        std::printf("%s is not installed by SpatialHub: update it %s\nhomepage %s\n", o.apply.c_str(),
                    it->state == plugins::State::InstalledSystem || it->state == plugins::State::Detected ? "with your distribution's package manager or its own installer"
                                                                                                          : "where it came from",
                    it->entry.homepage.c_str());
        return 1;
      }
    }
    int rc = 0;
    std::string waitFor, waitKind;
    for (const pluginupdates::Report &r : pluginupdates::run(all, o)) {
      const pluginupdates::State &st = r.state;
      if (r.appliedNow) {
        std::printf("[plugins] %s updated from %s to %s (the previous one is kept: `spatialhub plugin rollback %s`)\n", r.id.c_str(),
                    st.appliedFrom.c_str(), st.applied.c_str(), r.id.c_str());
        avisoPropio(idioma::trf("Complemento {} actualizado a {}", {r.id, st.applied}), {}, 8);
      } else if (!quiet) {
        std::printf("id %s mode %s installed %s latest %s status %s", r.id.c_str(), pluginupdates::modeName(r.mode), st.installed.c_str(),
                    st.latest.empty() ? "-" : st.latest.c_str(), r.mode == pluginupdates::Mode::Off && sub == "updates" ? "off" : st.status.empty() ? "-" : st.status.c_str());
        if (!st.needs.empty()) std::printf(" needs %s", st.needs.c_str());
        if (!st.inUse.empty() && st.status == "deferred") std::printf(" in-use %s", st.inUse.c_str());
        if (!st.via.empty()) std::printf(" via %s", st.via.c_str());
        if (st.status == "failed" || st.status == "bad-checksum" || st.status == "abi") std::printf(" detail %s", st.detail.c_str());
        std::printf("\n");
      } else if (r.looked && st.status != "current") {
        std::printf("[plugins] %s: %s %s%s%s\n", r.id.c_str(), st.status.c_str(), st.latest.c_str(), st.detail.empty() ? "" : ": ", st.detail.c_str());
      }
      if (!o.apply.empty() && !r.appliedNow) rc = st.status == "deferred" ? 3 : st.status == "current" ? 0 : 1;
      if (o.apply != "*" && !o.apply.empty() && st.status == "deferred") waitFor = r.id, waitKind = st.inUseKind;
    }
    std::fflush(stdout);
    ::close(held);
    /* (3.0.8) only SpatialHub's viewer holds it: the service relaunches the viewer and installs it in between (the panel says
       «Actualizando…» while this waits). A game holding it: installed when the game closes */
    if (!waitFor.empty() && waitKind == "viewer") rc = updateThroughViewerRelaunch(waitFor);
    else if (!waitFor.empty()) std::printf("[plugins] %s is in use by a game: it is installed when the game closes\n", waitFor.c_str());
    std::fflush(stdout);
    return rc;
  }
  if (sub == "rollback" && argc >= 2) {
    const std::string id = argv[1];
    const int held = pluginupdates::lock(true);
    for (const plugins::Item &it : items()) {
      if (it.entry.id != id) continue;
      std::string err, to;
      /* (3.0.20) a tool whose previous official release SpatialHub kept (MAKO Renderer) */
      if (!pluginupdates::sourceOf(it).installable && !pluginupdates::previousToolVersion(id).empty()) {
        if (held >= 0) ::close(held);
        pluginupdates::State st = pluginupdates::readState(id);
        const int rc = pluginupdates::rollbackTool(it, (long)::time(nullptr), &st, &to);
        if (rc == 0) {
          std::printf("[plugins] %s back to %s\n", id.c_str(), to.c_str());
          avisoPropio(idioma::trf("{} de vuelta a {}", {it.entry.name, to}), {}, 8);
        } else {
          std::fprintf(stderr, "plugin: %s did not go back: %s\n", id.c_str(), rc == 3 ? "a game uses it: close it first" : rc == 7 ? "the password was not given" : "its installer failed");
        }
        return rc;
      }
      if (!pluginupdates::rollbackPlugin(it, &err, &to)) {
        std::fprintf(stderr, "plugin: %s did not go back: %s\n", id.c_str(), err.c_str());
        if (held >= 0) ::close(held);
        return 1;
      }
      std::printf("[plugins] %s back to %s (%s is kept and not installed alone again)\n", id.c_str(), to.c_str(), pluginupdates::previousVersion(id).c_str());
      avisoPropio(idioma::trf("Complemento {} de vuelta a {}", {id, to}), {}, 8);
      if (held >= 0) ::close(held);
      return 0;
    }
    std::fprintf(stderr, "plugin: unknown plugin %s\n", id.c_str());
    if (held >= 0) ::close(held);
    return 1;
  }
  if (sub == "essentials") {
    for (const plugins::Essential &e : plugins::essentials(plugins::find(plugins::installed(), "neural") != nullptr)) {
      const char *state = e.state == plugins::EssentialState::Installed ? "installed" : e.state == plugins::EssentialState::Missing ? "missing"
                          : e.state == plugins::EssentialState::Downloading ? "downloading" : e.state == plugins::EssentialState::NeedsPlugin ? "needs-plugin" : "needs-own-file";
      std::printf("id %s\nstate %s\nsize-mb %llu\nneeded-for-3d %s\nrecommended %s\ndownload %s\n\n", e.id.c_str(), state, (e.downloadBytes + 999999) / 1000000,
                  e.neededFor3d ? "yes" : "no", e.recommended && e.state != plugins::EssentialState::Installed ? "yes" : "no", e.downloadHow.empty() ? "-" : e.downloadHow.c_str());
    }
    return 0;
  }
  if (sub == "path") {
    for (const std::string &r : plugins::roots()) std::printf("root %s\n", r.c_str());
    std::printf("choices %s\nsettings %s/<id>.conf\nstate %s/<id>\n", plugins::choicesPath().c_str(), (plugins::configDir() + "/plugins").c_str(),
                plugins::stateDir("").substr(0, plugins::stateDir("").size() - 1).c_str());
    return 0;
  }
  std::fputs("usage: spatialhub plugin [list|enable ID|disable ID|remove ID [--settings]|essentials|path|updates|update ID|--all|rollback ID]\n", stderr);
  return 2;
}

static int cmdMako(int argc, char **argv) {
  const std::string que = argc > 0 ? argv[0] : "status";
  /* (v1.18) `spatialhub mako dll`: Lossless Scaling's DLL noted in [global] of MAKO's conf.toml, if it is in Steam */
  if (que == "dll") {
    bool escrita = false;
    std::string err;
    const std::string dll = mako::asegurarDll(&escrita, &err);
    if (dll.empty()) std::printf("Lossless Scaling no esta en Steam: no hay DLL que apuntar\n");
    else if (!err.empty()) std::printf("%s\n  no se pudo apuntar en %s: %s\n", dll.c_str(), mako::rutaConf().c_str(), err.c_str());
    else std::printf("%s\n  %s en %s\n", dll.c_str(), escrita ? "apuntada" : "ya estaba apuntada", mako::rutaConf().c_str());
    std::printf("lsfg-vk (el Lossless Scaling de Linux): %s\n", mako::lsfgVkInstalado() ? "instalado; donde manda MAKO se apaga con DISABLE_LSFGVK=1" : "no esta instalado");
    return dll.empty() || !err.empty() ? 1 : 0;
  }
  if (que == "install-layer") {
    if (mako::instalado()) {
      std::printf("MAKO Renderer is already installed\n");
      return 0;
    }
    const auto helper = std::filesystem::path(selfPath()).parent_path().parent_path() / "lib/odysseyvk/install-mako.sh";
    const bool ok = std::system(("sh " + comilla(helper.string())).c_str()) == 0 && mako::instalado(true);
    avisoEscritorio("MAKO Renderer", idioma::tr(ok ? "MAKO Renderer instalado" : "No se pudo instalar MAKO Renderer."));
    return ok ? 0 : 1;
  }
  if (que == "install") {
    std::printf("MAKO FG %s: %ld bytes de %s\n  a %s\n", mako::kVersionGenerador, mako::bytesGenerador(),
                mako::origenGenerador().c_str(), mako::carpetaGenerador().c_str());
    std::fflush(stdout);
    int dicho = -1;
    std::string err;
    const bool bien = mako::instalarGenerador(&err, [&](long h, long t) {
      const int pc = t > 0 ? (int)(100 * h / t) : 0;
      if (pc / 10 != dicho / 10) {
        dicho = pc;
        std::printf("  %d %%\n", pc);
        std::fflush(stdout);
      }
    });
    if (!bien) {
      std::fprintf(stderr, "no se pudo instalar MAKO FG: %s\n", err.c_str());
      return 1;
    }
    std::printf("listo: %s\n", mako::hostPropio().c_str());
    return 0;
  }
  if (que == "remove") {
    std::string err;
    if (!mako::quitarGenerador(&err)) {
      std::fprintf(stderr, "no se pudo quitar: %s\n", err.c_str());
      return 1;
    }
    std::printf("quitado: %s\n", mako::carpetaGenerador().c_str());
    return 0;
  }
  /* (v1.18) Rodolfo: «tambien añade desinstalador de mako». The whole MAKO: OdysseyVK's MAKO FG and MAKO's layer (its
     package with pacman, which asks for the password with pkexec, or its uninstaller if it was installed per user). Its
     configuration (~/.config/mako-render) stays */
  if (que == "uninstall") {
    avisoEscritorio(idioma::tr("Desinstalando MAKO"), idioma::tr("Se pide tu clave para quitar su paquete del sistema."));
    std::string err;
    const char *home = std::getenv("HOME");
    const std::string suyo = std::string(home ? home : "") + "/.local/bin/mako-installer";
    const std::string lib = mako::biblioteca();
    int rc = 0;
    std::string como = "nada que quitar";
    if (fileExists(suyo)) {
      como = suyo + " --uninstall";
      rc = std::system(("MAKO_INSTALLER_ASSUME_YES=1 " + comilla(suyo) + " --uninstall").c_str());
    } else if (!lib.empty()) {
      como = nativeRemovalCommand("--remove-mako", false);
      rc = std::system(como.c_str());
    }
    if (rc == 0 && !mako::hostPropio().empty() && !mako::quitarGenerador(&err)) {
      std::fprintf(stderr, "[uninstall] MAKO FG: %s\n", err.c_str());
      rc = 1;
    }
    std::printf("MAKO: %s → %s\n", como.c_str(), rc == 0 ? "hecho" : "no se quito");
    avisoEscritorio(idioma::tr(rc == 0 ? "MAKO desinstalado" : "MAKO no se quitó"),
                    rc == 0 ? std::string(idioma::tr("Su configuración sigue en ~/.config/mako-render."))
                            : idioma::trf("No se dio la clave o no se pudo: {}", {como}));
    return rc == 0 ? 0 : 1;
  }
  if (que != "status") {
    std::fprintf(stderr, "Usage: spatialhub mako [status|install-layer|install|remove|uninstall]\n");
    return 2;
  }
  const std::string sis = mako::hostSistema(), propio = mako::hostPropio(), juegos = mako::hostParaJuegos();
  std::printf("la capa de MAKO: %s\n", mako::instalado() ? "instalada" : "no esta");
  std::printf("su generador (junto a su biblioteca): %s\n", sis.empty() ? "no esta" : sis.c_str());
  std::printf("SpatialHub installation (%s): %s\n", mako::carpetaGenerador().c_str(), propio.empty() ? "missing" : propio.c_str());
  std::printf("a los juegos con MAKO: %s\n",
              !juegos.empty() ? ("MAKO_FG_HOST=" + juegos).c_str() : (sis.empty() ? "nada (no hay generador)" : "nada (MAKO tiene el suyo)"));
  const mako::Instalacion in = mako::leerInstalacion();
  if (in.enMarcha) std::printf("instalando: %ld de %ld bytes\n", in.hecho, in.total);
  else if (!in.error.empty()) std::printf("la ultima instalacion fallo: %s\n", in.error.c_str());
  return 0;
}

static int cmdIntegraciones(int argc, char **argv) {
  const std::string que = argc > 0 ? argv[0] : "list";
  std::vector<std::string> ids;
  std::map<std::string, std::string> nombres;
  for (const prefs::Juego &j : prefs::juegosSteam(false)) ids.push_back(j.id), nombres[j.id] = j.nombre;
  if (que == "detect") {   /* (v1.18) what the tab's «Detectar» button finds (integ::detectarParametros) */
    const std::vector<integ::Detectado> v = integ::detectarParametros(integ::cargar());
    for (const integ::Detectado &d : v) std::printf("  %-40s %s\n", d.pieza.c_str(), d.origen.c_str());
    std::printf("%zu parameters from other programs\n", v.size());
    return 0;
  }
  if (que == "write") {
    const integ::Resultado r = integ::aplicar(ids, true);
    if (!r.ok) {
      std::fprintf(stderr, "could not write to Steam: %s\n", r.error.c_str());
      return 1;
    }
    if (r.escritos > 0) {
      std::printf("wrote Steam launch options for %d games (backup: %s):\n", r.escritos,
                  r.respaldo.c_str());
      for (const std::string &id : r.cuales) std::printf("  %s  %s\n", id.c_str(), nombres[id].c_str());
    } else if (r.pendientes > 0) {
      std::printf("%d games pending. The service writes the launch options when Steam closes\n", r.pendientes);
    } else {
      std::printf("Steam launch options are already up to date\n");
    }
    return 0;
  }
  /* (3.0.4) «Cerrar y aplicar» (close_and_apply.h): closes Steam (and the running game, with --close-game), writes the pending
     launch options and opens Steam again */
  if (que == "apply-now") {
    const bool closeGame = hasFlag(argc, argv, "--close-game");
    std::fprintf(stderr, "[apply] closing Steam to write the pending launch options%s\n", closeGame ? " (and the running game)" : "");
    const closeapply::Result r = closeapply::run(ids, closeGame);
    if (!r.error.empty()) std::fprintf(stderr, "[apply] stopped: %s\n", r.error.c_str());
    if (r.ok)
      avisoEscritorio(idioma::tr("Opciones de lanzamiento aplicadas"),
                      (r.written == 1 ? std::string(idioma::tr("Un juego de Steam lleva ya lo de Integraciones."))
                                      : idioma::trf("{} juegos de Steam llevan ya lo de Integraciones.", {std::to_string(r.written)})) + "\n" +
                          (r.closedGame.empty() ? idioma::tr("Steam se cerró y se vuelve a abrir.") : idioma::tr("Steam y el juego se cerraron y se vuelven a abrir.")));
    else
      avisoEscritorio(idioma::tr("No se aplicaron las opciones de lanzamiento"), r.error);
    return r.ok ? 0 : 1;
  }
  if (que == "wait") {
    /* what the service does, here and with the log in sight: every two seconds, until it writes or 30 s */
    integ::Vigia v;
    for (int k = 0; k < 15; k++) {
      integ::Resultado r;
      const bool hizo = integ::vigilar(v, idsJuegosSteam, r);
      std::printf("[%2ds] marker %s · Steam %s · closed %d %s\n", 2 * k, integ::hayMarca() ? "set" : "absent",
                  integ::steamAbierto() ? "open" : "closed", v.sinSteam,
                  hizo ? (r.ok ? ("· written " + std::to_string(r.escritos)).c_str() : ("· error: " + r.error).c_str()) : "");
      std::fflush(stdout);
      if (hizo && r.ok) return 0;
      ::sleep(2);
    }
    return 1;
  }
  if ((que == "line") && argc > 1) {
    /* how a Steam line is read and how OdysseyVK would write it again (with everyone's for what it does not say) */
    integ::Leida l;
    if (!integ::leerLinea(argv[1], l)) {
      std::printf("Unrecognized launch options. They would be left as written\n");
      return 0;
    }
    integ::Ajustes a = integ::efectivo(integ::cargar(), "");
    for (const auto &[k, v] : l.ajustes) {
      std::printf("  %-18s %s\n", k.c_str(), v.c_str());
      a[k] = v;
    }
    if (!l.nfExe.empty()) std::printf("  %-18s %s\n", "(nf_exe)", l.nfExe.c_str());
    if (!l.nfGpu.empty()) std::printf("  %-18s %s\n", "(nf_gpu)", l.nfGpu.c_str());
    for (const integ::TarjetaJuego &tj : integ::tarjetasParaJuego())
      std::printf("  %-18s %s · %s · %s · PCIe %d.0 x%d%s\n", "(GPU)", tj.pci.c_str(), tj.ids.c_str(), tj.nombre.c_str(),
                  tj.gen, tj.ancho, (std::string(tj.delMonitor ? " · 3D display GPU" : "") + (tj.predeterminada ? " · default" : "") +
                   (tj.filtro.empty() ? " · no reliable name" : "")).c_str());
    integ::Secundaria s;
    if (integ::secundariaNf(s, a.count("juego_tarjeta") ? a.at("juego_tarjeta") : std::string()))
      std::printf("  %-18s %s · %s · PCIe %d.0 x%d (GPU supports x%d)%s\n", "(secondary GPU)", s.valor().c_str(), s.nombre.c_str(),
                  s.gen, s.ancho, s.anchoTarjeta, s.delMonitor ? " · also drives the 3D display" : "");
    std::printf("SpatialHub: %s\n", integ::linea(a, l.nfExe, l.nfGpu, l.makoRender).c_str());
    return 0;
  }
  /* (1.98) `integraciones guia [hub|steam]`: the controller's central button for the hub (Steam's «Guide Button Focuses Steam» off) or back
     for Steam, now, with Steam closed */
  if (que == "guide") {
    const bool toSteam = argc > 1 && strLower(argv[1]) == "steam";
    const int antes = integ::guiaDeSteam();
    std::string resp, errG;
    const bool ok = integ::guiaASteam(toSteam, &resp, &errG);
    const int ahora = integ::guiaDeSteam();
    std::printf("Steam %s · %s%s%s\n", antes == 1 ? "took the central button" : antes == 0 ? "did not take the central button" : "unknown",
                !ok ? "not changed" : ahora == 1 ? "now it is Steam's" : ahora == 0 ? "now it is the hub's (Controller_CheckGuideButton = 0)" : "unknown now",
                errG.empty() ? "" : ": ", errG.c_str());
    if (!resp.empty()) std::printf("backup: %s\n", resp.c_str());
    return ok ? 0 : 1;
  }
  /* (v1.34) `integraciones superposicion`: turns it on now, with Steam closed */
  if (que == "overlay") {
    std::string resp, errS;
    const std::vector<std::string> ap = integ::superposicionApagada(idsJuegosSteam());
    const std::vector<std::string> cuales = integ::encenderSuperposicion(idsJuegosSteam(), &resp, &errS);
    std::printf("Gamescope games with the Steam Overlay off: %zu · enabled for: %zu%s%s\n", ap.size(), cuales.size(), errS.empty() ? "" : " · ", errS.c_str());
    return errS.empty() ? 0 : 1;
  }
  if (que != "list") {
    std::fprintf(stderr, "Usage: spatialhub integrations [list|write|line TEXT]\n");
    return 2;
  }
  std::map<std::string, std::string> steam;
  std::string err;
  if (!integ::leerSteam(steam, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  integ::Estado e = integ::cargar();
  integ::sincronizar(e, ids, steam);   /* only to look: it is not stored */
  const auto pend = integ::porEscribir(e, ids, steam);
  std::printf("%s · Steam %s · %zu games · %zu pending\n", integ::rutaLocalconfig().c_str(),
              integ::steamAbierto() ? "open" : "closed", ids.size(), pend.size());
  for (const std::string &id : ids) {
    const auto s = steam.find(id);
    const std::string cur = s == steam.end() ? std::string() : s->second;
    const auto j = e.juegos.find(id);
    std::printf("%s  %s\n    In Steam:  %s\n", id.c_str(), nombres[id].c_str(), cur.empty() ? "(none)" : cur.c_str());
    if (j != e.juegos.end() && j->second.propia) {
      std::printf("    Unrecognized launch options. Leaving them as written\n");
      continue;
    }
    if (j != e.juegos.end() && !j->second.propios.empty()) {
      std::string p;
      for (const auto &[k, v] : j->second.propios) p += (p.empty() ? "" : " · ") + k + "=" + v;
      std::printf("    Custom:   %s\n", p.c_str());
    }
    /* (v1.18) with anticheat, OdysseyVK's layer does not go into the game (integ::efectivo) */
    if (const std::string ac = integ::sinCapa(id); !ac.empty())
      std::printf("    Anticheat: %s → the layer is disabled (depth comes from the model)\n", ac.c_str());
    const std::string l = integ::linea(integ::paraLinea(e, id), integ::exeDe(e, id), integ::gpuDe(e, id), integ::makoEscalaDe(e, id));
    std::printf("    SpatialHub: %s%s\n", l.empty() ? "(none)" : l.c_str(), pend.count(id) ? "   ← pending" : "");
  }
  return 0;
}


static int cmdCapa(int argc, char **argv) {
  const std::string uno = argc > 0 ? strLower(argv[0]) : "toggle";
  if (uno == "status" || uno == "info") {
    const std::map<std::string, std::string> est = ajuste::leerEstado();
    if (est.empty()) {
      std::printf("no hay visor abierto: %s esta vacio o no existe\n", ajuste::rutaEstado().c_str());
      return 1;
    }
    for (const char *k : {"capa", "trama", "facetracking"}) {
      const auto it = est.find(k);
      if (it != est.end()) std::printf("  %-12s %s\n", k, it->second.c_str());
    }
    std::printf("  (se oculta y se muestra con Ctrl+Shift+F1 si el visor tiene el teclado, o con este"
                " mismo comando)\n");
    return 0;
  }
  std::string valor;
  // The viewer's channel keeps its own words (ocultar, mostrar, alternar).
  if (uno == "hide" || uno == "off" || uno == "0") valor = "ocultar";
  else if (uno == "show" || uno == "on" || uno == "1") valor = "mostrar";
  else if (uno == "toggle") valor = "alternar";
  else {
    std::printf("usage: spatialhub ctl pill [hide|show|toggle|status]\n");
    return 2;
  }
  std::string err;
  if (!ajuste::escribir(std::map<std::string, double>(), std::string(), {{"capa", valor}}, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  std::printf("orden enviada al visor: pastilla %s (la trama sigue tejiendose; con el viso enfocado es"
              " la tecla Ctrl+Shift+F1)\n", valor.c_str());
  return 0;
}

/* (2.0) `spatialhub ctl desk [OUTPUT] [--exclude UUID]... [--seconds N] [--png F] [--net MODEL] [--map F]`: the capture of a whole screen without
   those windows, the videos that are seen in the others and, with a network, the desktop's map of depth (desk3d.h, video_regions.h) */
static int cmdDeskCapture(int argc, char **argv) {
  std::vector<std::string> out;
  for (int i = 1; i + 1 < argc; i++)
    if (std::string(argv[i]) == "--exclude") out.push_back(argv[i + 1]);
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  wm.settle();
  for (const std::string &u : out)
    if (!wm.setState(u, WindowInfo::ExcludeFromCapture, true, &err)) std::fprintf(stderr, "%s: %s\n", u.c_str(), err.c_str());
  wm.settle();
  for (const WindowInfo &w : wm.windows())
    std::printf("  %s %-18s %d,%d %ux%u %s\n", w.uuid.c_str(), w.appId.c_str(), w.x, w.y, w.w, w.h, WindowInfo::stateList(w.states).c_str());
  /* only the 3D monitor (desk3d.h): without saying which, that one; and another one is refused, unless it is to look at it (--any) */
  std::vector<desk3d::Display> displays;
  for (const WindowMonitor::Salida &o : wm.outputs()) {
    desk3d::Display d{o.name, false, o.x, o.y, o.w, o.h};
    for (const pantallas::Pantalla &p : pantallas::lista())
      if (p.conector == o.name) d.is3D = p.clase == pantallas::Con3D;
    displays.push_back(d);
    std::printf("%s %dx%d at %d,%d%s\n", d.connector.c_str(), d.w, d.h, d.x, d.y, d.is3D ? " · 3D" : "");
  }
  const std::string asked = argc > 0 && argv[0][0] != '-' ? argv[0] : "";
  const int the3D = desk3d::only3D(displays);
  const desk3d::Display *screen = asked.empty() && the3D >= 0 ? &displays[(size_t)the3D] : nullptr;
  for (const desk3d::Display &d : displays)
    if (!asked.empty() && d.connector == asked && (d.is3D || hasFlag(argc, argv, "--any"))) screen = &d;
  if (!screen) {
    std::fprintf(stderr, "%s\n", asked.empty() ? "there is no 3D monitor: Full 3D mode waits for one" : (asked + " is not a 3D monitor: it is left out of Full 3D mode").c_str());
    return 1;
  }
  const std::string connector = screen->connector;
  const int ox = screen->x, oy = screen->y, ow = screen->w, oh = screen->h;
  desk3d::Focus focus;
  WindowCapture cap;
  cap.soloMemoria(!hasFlag(argc, argv, "--dmabuf"));
  if (!cap.startOutput(connector, &err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  const double seconds = std::max(1.0, std::atof(flag(argc, argv, "--seconds").c_str()));
  const auto t0 = std::chrono::steady_clock::now();
  auto age = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
  double first = -1.0, looked = -1.0, lookMs = 0.0;
  uint64_t at = 0;
  int looks = 0;
  videoregions::Finder finder;
  std::vector<uint8_t> px;
  int w = 0, h = 0, stride = 0;
  const bool where = true;
  std::vector<desk3d::Window> stack;
  auto lookAtWindows = [&] {
    stack.clear();
    std::vector<std::string> order;
    wm.stackingOrder(&order);
    for (const std::string &u : order) {
      WindowInfo i;
      if (!wm.find(u, i) || i.minimized() || (i.states & WindowInfo::ExcludeFromCapture) || i.w == 0 || i.h == 0) continue;
      stack.push_back({i.uuid, i.x, i.y, (int)i.w, (int)i.h, i.active(), (i.states & WindowInfo::KeepAbove) != 0});
    }
    stack = focus.on(stack, *screen);
  };
  while (age() < seconds) {
    cap.pump();
    wm.dispatchPending();
    if (first < 0.0 && cap.framesFlowing()) first = age(), at = cap.frameCount();
    /* (the videos) a small grey copy, 15 times per second */
    if (where && first >= 0.0 && age() - looked >= 1.0 / 15.0 && cap.copyFrame(px, w, h, stride) && w >= 480) {
      looked = age();
      const auto a = std::chrono::steady_clock::now();
      const int gw = 480, gh = std::max(1, h * 480 / w);
      std::vector<uint8_t> grey((size_t)gw * gh);
      for (int y = 0; y < gh; y++)
        for (int x = 0; x < gw; x++) {
          const uint8_t *s = &px[(size_t)(y * h / gh) * stride + (size_t)(x * w / gw) * 4];
          grey[(size_t)y * gw + x] = (uint8_t)((s[2] * 54 + s[1] * 183 + s[0] * 19) >> 8);
        }
      lookAtWindows();
      std::vector<std::string> names;
      std::vector<videoregions::Box> boxes;
      for (const desk3d::Window &v : stack)
        names.push_back(v.uuid), boxes.push_back({(double)(v.x - ox) / ow, (double)(v.y - oy) / oh, (double)(v.x + v.w - ox) / ow, (double)(v.y + v.h - oy) / oh});
      finder.look(grey.data(), gw, gh, videoregions::seenIn(gw / videoregions::kCell, gh / videoregions::kCell, boxes), names, boxes, {}, age());
      lookMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(), looks++;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  std::printf("first frame at %.2f s, %.1f frames per second%s\n", first, first < 0.0 ? 0.0 : (double)(cap.frameCount() - at) / std::max(0.1, age() - first), cap.dmabufOnly() ? ", as dmabuf" : "");
  std::printf("%d looks for videos, %.2f ms each\n", looks, looks ? lookMs / looks : 0.0);
  const bool got = cap.copyFrame(px, w, h, stride) && w > 0;
  auto rgbaOf = [&](int x0, int y0, int x1, int y1) {
    std::vector<uint8_t> out((size_t)(x1 - x0) * (y1 - y0) * 4);
    for (int y = y0; y < y1; y++)
      for (int x = x0; x < x1; x++) {
        const uint8_t *s = &px[(size_t)y * stride + (size_t)x * 4];
        uint8_t *dst = &out[((size_t)(y - y0) * (x1 - x0) + (x - x0)) * 4];
        dst[0] = s[2], dst[1] = s[1], dst[2] = s[0], dst[3] = 255;
      }
    return out;
  };
  const std::string png = flag(argc, argv, "--png"), mapTo = flag(argc, argv, "--map"), model = flag(argc, argv, "--net");
  if (!png.empty() && got) std::printf("%dx%d to %s: %s\n", w, h, png.c_str(), glPngSave(png.c_str(), w, h, rgbaOf(0, 0, w, h).data()) ? "done" : "could not");
  desk3d::Depths depths;
  depths.step(desk3d::places(stack), 10.0);
  for (const desk3d::Window &v : stack) {
    WindowInfo i;
    wm.find(v.uuid, i);
    std::printf("  %-18s %d,%d %dx%d depth %.2f%s\n", i.appId.c_str(), v.x, v.y, v.w, v.h, depths.now[v.uuid], v.active ? " (focus)" : "");
  }
  DepthNet net;
  std::vector<std::vector<uint8_t>> maps;
  std::vector<desk3d::Content> contents;
  if (got && !model.empty() && !finder.regions.empty() && !net.init(model, &err, 0)) std::fprintf(stderr, "the network: %s\n", err.c_str());
  maps.reserve(finder.regions.size());
  for (const videoregions::Region &r : finder.regions) {
    WindowInfo i;
    wm.find(r.window, i);
    const int x0 = std::max(0, (int)(r.box.x0 * w)), y0 = std::max(0, (int)(r.box.y0 * h)), x1 = std::min(w, (int)(r.box.x1 * w)), y1 = std::min(h, (int)(r.box.y1 * h));
    std::printf("video in %s%s: %d,%d %dx%d\n", i.appId.c_str(), r.sure ? "" : " (not sure yet)", x0, y0, x1 - x0, y1 - y0);
    if (!got || !r.sure || !net.ready() || x1 - x0 < 32 || y1 - y0 < 32) continue;
    maps.emplace_back();
    if (!net.estimate(rgbaOf(x0, y0, x1, y1).data(), x1 - x0, y1 - y0, maps.back(), &err)) {
      std::fprintf(stderr, "the network: %s\n", err.c_str());
      continue;
    }
    std::printf("  its depth: %dx%d in %.0f ms, %s\n", net.size(), net.size(), net.lastMs(), net.device().c_str());
    contents.push_back({r.window, ox + r.box.x0 * ow, oy + r.box.y0 * oh, ox + r.box.x1 * ow, oy + r.box.y1 * oh, maps.back().data(), net.size(), net.size(), 1.0});
  }
  if (!mapTo.empty() && where) {
    std::vector<uint8_t> map;
    const int mw = 960, mh = std::max(1, 960 * oh / std::max(1, ow));
    std::vector<uint8_t> top;
    desk3d::paint(stack, depths, ox, oy, ow, oh, mw, mh, map, &top);
    desk3d::paintContents(stack, depths, contents, ox, oy, ow, oh, mw, mh, map, top);
    std::vector<uint8_t> out((size_t)mw * mh * 4);
    for (size_t k = 0; k < map.size(); k++) out[k * 4] = out[k * 4 + 1] = out[k * 4 + 2] = map[k], out[k * 4 + 3] = 255;
    std::printf("the map to %s: %s\n", mapTo.c_str(), glPngSave(mapTo.c_str(), mw, mh, out.data()) ? "done" : "could not");
  }
  return first < 0.0 ? 1 : 0;
}

// Moves the on-screen keyboard of `ctl hud` from the ODYSSEYVK_HUD_ANIMA steps (dx, dy, lit).
static std::function<void(int, int, bool)> g_hudKeyboardStep;
static int cmdHudSelfTest(int argc, char **argv) {
  ViewerOpts o{};
  if (!parseViewerFlags(argc, argv, o)) return 2;
  Hud hud;
  std::string err;
  if (!hud.buildAtlas(&err)) {
    std::fprintf(stderr, "[interfaz] no se pudo armar el atlas: %s\n", err.c_str());
    return 1;
  }
  const int W = o.w > 0 ? o.w : 1920, H = o.h > 0 ? o.h : 1080;
  /* SPATIALHUB_HUD_SCALE=1.5: the interface at that scale, as the hub's card on a desktop scaled by KDE (3840x2160 at 1.5) */
  if (const char *sc = std::getenv("SPATIALHUB_HUD_SCALE")) hud.setScale((float)std::atof(sc));
  /* (2.0) ODYSSEYVK_HUD_FULL3D_MENU=1: Full 3D mode's switch out under the 3D monitor's chip, as when it is opened with a click */
  hud.forceFull3dDrop_ = std::getenv("ODYSSEYVK_HUD_FULL3D_MENU") != nullptr;
  /* (3.2.4) ODYSSEYVK_HUD_CHIP_TIP=1: the monitor name's tooltip, without the wait */
  hud.forceChipTip_ = std::getenv("ODYSSEYVK_HUD_CHIP_TIP") != nullptr;
  if (const char *frameMode = std::getenv("ODYSSEYVK_HUD_PAD_WINDOW_FRAME")) {
    const padframe::Rect window = frameMode[0] == '2' ? padframe::Rect{20, 8, W - 40, H / 2}
                                                    : padframe::Rect{W / 4, H / 4, W / 2, H / 2};
    const bool frameless = frameMode[0] == '4' || frameMode[0] == '6';
    const bool placing = frameMode[0] == '5';
    const auto client = frameless ? window : padframe::Rect{window.x + 2, window.y + 32, window.w - 4, window.h - 34};
    const padframe::Rect output{0, 0, W, H};
    auto frame = placing ? padframe::previewLayout(window, output, true)
                         : padframe::layout(window, output, true, client, frameMode[0] == '3');
    if (!placing) frame.adjustment = padframe::Adjustment::Available;
    if (frameMode[0] == '7') frame.focus = padframe::Control::Grip;
    if (frameMode[0] == '8') frame.focus = padframe::Control::Close;
    if (frameMode[0] == '6') {
      frame.placementHint = padframe::placementHint(frame);
      frame.placementHint.x += frame.canvas.x;
      frame.placementHint.y += frame.canvas.y;
    }
    frame.window.x += frame.canvas.x;
    frame.window.y += frame.canvas.y;
    frame.previewHeader.x += frame.canvas.x;
    frame.previewHeader.y += frame.canvas.y;
    frame.close.x += frame.canvas.x;
    frame.close.y += frame.canvas.y;
    frame.shade.x += frame.canvas.x;
    frame.shade.y += frame.canvas.y;
    hud.state().padWindowFrame = frame;
  }
  // Render the isolated controller guide, including video controls (4) or the collapsed hint (5).
  if (const char *me = std::getenv("ODYSSEYVK_HUD_MANDO_ESCRITORIO")) {
    hud.state().padDeskHints = true;
    hud.state().padDeskKeyboard = me[0] == '2' || me[0] == '3';
    hud.state().padDeskKeyboardUp = me[0] == '3';
    hud.state().padDeskVideo = me[0] == '4';
    hud.state().padDeskYoutube = me[0] == '4';
    hud.state().padGuideCollapsed = me[0] == '5';
    hud.state().padGuideBindings = padprofiles::load()[hud.state().padDeskVideo ? padprofiles::Video : padprofiles::Desktop];
  }
  if (const char *guide = std::getenv("ODYSSEYVK_HUD_PAD_GAME_GUIDE")) {
    hud.state().padGameGuide = guide[0] == '2' ? pad::GameGuideView::Folded : pad::GameGuideView::Expanded;
  }
  if (const char *depth = std::getenv("ODYSSEYVK_HUD_DEPTH_COMPACT")) {
    hud.state().compactDepthCard = true;
    if (depth[0] == '1') {
      std::vector<uint8_t> sample(160 * 90);
      for (int y = 0; y < 90; ++y)
        for (int x = 0; x < 160; ++x)
          sample[(size_t)y * 160 + x] = (uint8_t)((x + y) * 255 / 248);
      hud.setDepthThumbnail(sample, 160, 90, {});
    } else {
      hud.setDepthThumbnail({}, 0, 0, idioma::tr("No hay mapa de profundidad"));
    }
  }
  if (const char *fovea = std::getenv("ODYSSEYVK_HUD_FOVEA")) {
    // (2.7.9) the debug view's foveation zones, from a viewer module's status file (plugin 0.4.1 writes them), over the depth
    // view's divider: what the viewer draws with the debug view on
    std::string text;
    neuralown::readFile(fovea, &text);
    const neuralviewer::Status ns = neuralviewer::parseStatus(text);
    auto &zones = hud.state().foveaZones;
    zones.visible = ns.zones;
    for (int i = 0; i < 4; i++) zones.full[i] = (float)ns.foveatedFull[i], zones.outer[i] = (float)ns.foveatedOuter[i];
    zones.point[0] = (float)ns.foveatedPoint[0], zones.point[1] = (float)ns.foveatedPoint[1];
    zones.follows = ns.foveatedHead == "direction" || ns.foveatedHead == "position" ? idioma::tr("Tu cabeza")
                    : ns.foveatedHead == "motion"                                   ? idioma::tr("Movimiento")
                                                                                    : idioma::tr("Centro");
    zones.faces = ns.faceBoxes;
    for (int k = 0; k < ns.faceBoxes; k++)
      for (int i = 0; i < 5; i++) zones.face[k][i] = (float)ns.faceBox[k][i];
    hud.state().depthDiagnostic = true;
    std::printf("[hud] foveation zones from %s: %s, %d faces\n", fovea, ns.zones ? "drawn" : "none in it", ns.faceBoxes);
  }
  if (const char *depthView = std::getenv("ODYSSEYVK_HUD_DESKTOP_DEPTH")) {
    // The 2D desktop's depth layer over three sample windows, through the service's own painter.
    // "DIVIDER,BLEND" places the line and sets how much of the desktop shows through, both from 0 to 1.
    hud.state().desktopDepthView = true;
    float divider = depthdiag::kCenter, blend = depthdiag::kImageBlend;
    if (std::strchr(depthView, ',') && std::sscanf(depthView, "%f,%f", &divider, &blend) == 2) {
      hud.state().depthDivider.set(divider);
      hud.state().depthImageBlend = std::clamp(blend, 0.0f, 1.0f);
    }
    WindowMonitor::Salida screen;
    screen.w = W, screen.h = H;
    const auto at = [&](const char *name, float x, float y, float w, float h, bool active) {
      return desk3d::Window{name, (int)(x * W), (int)(y * H), (int)(w * W), (int)(h * H), active, false};
    };
    const std::vector<desk3d::Window> sample{at("files", 0.055f, 0.083f, 0.43f, 0.528f, false),
                                             at("browser", 0.352f, 0.208f, 0.469f, 0.556f, false),
                                             at("terminal", 0.586f, 0.125f, 0.352f, 0.444f, true)};
    const int mapWidth = 512, mapHeight = std::max(1, mapWidth * H / W);
    hud.setDepthImage(desktopDepthImage(sample, screen, mapWidth, mapHeight), mapWidth, mapHeight);
  }
  if (const char *pose = std::getenv("ODYSSEYVK_HUD_HEAD_POSE")) {
    auto &preview = hud.state().headPosePreview;
    preview.visible = true;
    preview.valid = std::sscanf(pose, "%f,%f,%f", &preview.yaw, &preview.pitch, &preview.roll) == 3;
    if (const char *capture = std::getenv("ODYSSEYVK_HUD_POSE_CAPTURE")) {
      preview.captureAvailable = true;
      preview.capturing = capture[0] == '1';
    }
  }
  /* (2.0) ODYSSEYVK_HUD_TECLADO=1: the controller's on-screen keyboard at the foot of the screen (2: the numbers, with the shift locked and
     a key pressed; 3: in Russian) */
  if (const char *te = std::getenv("ODYSSEYVK_HUD_TECLADO")) {
    static padkb::Board board(te[0] == '3');
    const float lw = (float)W / std::max(1.0f, (float)H / 1080.0f), lh = (float)H / std::max(1.0f, (float)H / 1080.0f);
    const padkb::Geometry g = padkb::geometryFor(lw, lh, te[0] == '3');
    padkb::toHud(board, hud.state(), g, -1, -1, false, true, std::round((lw - g.w) * 0.5f), lh - g.h);   /* placed, to move on it */
    int lit = -1;
    if (te[0] == '2') {
      board.shiftTap(0.0), board.shiftTap(0.1);
      board.toggleSigns(), board.move(0, -1), board.move(1, 0);
      lit = board.focus();
      board.move(1, 0);
    } else {
      board.move(0, 1);
    }
    padkb::toHud(board, hud.state(), g, lit, -1, te[0] == '3', true, std::round((lw - g.w) * 0.5f), lh - g.h);
    g_hudKeyboardStep = [&hud, g, lw, lh](int dx, int dy, bool press) {
      if (dx || dy) board.move(dx, dy);
      padkb::toHud(board, hud.state(), g, press ? board.focus() : -1, -1, false, true, std::round((lw - g.w) * 0.5f), lh - g.h);
    };
  }
  /* (v1.16) ODYSSEYVK_HUD_ASK=0: without the question's card (the pill and its menus alone) */
  hud.state().ask = !(std::getenv("ODYSSEYVK_HUD_ASK") && std::getenv("ODYSSEYVK_HUD_ASK")[0] == '0');
  /* (3.0.40) on a 2D screen (--2d, or the 3D monitor used as a plain one) the viewer never asks about 3D, as the service starts it */
  if (o.no3d || pantallas::forzado2D()) hud.state().ask = false;
  /* (v1.16) ODYSSEYVK_HUD_PASTILLA=0: without the pill (as in the service, which only puts up the card) */
  if (const char *pa = std::getenv("ODYSSEYVK_HUD_PASTILLA")) hud.state().overlayOn = pa[0] != '0';
  if (std::getenv("ODYSSEYVK_HUD_GAME_DESTINATION")) {
    hud.state().overlayOn = hud.state().ask = false;
    hud.state().passiveNotice = idioma::tr("Monitor destino para juegos");
  }
  if (const char *wheel = std::getenv("ODYSSEYVK_HUD_PAD_LAUNCHER")) {
    const std::string mode = wheel;
    const bool video2d = mode == "video2d";   /* (3.0.42) a 2D video: no format to switch, «Reproducir o pausar» in its place */
    const bool game = mode == "game" || mode == "framegen" || mode == "fps", video = mode == "video" || video2d;
    hud.state().padLauncher = {true, game || video, game, mode == "framegen" ? padlauncher::Action::FrameGen :
        mode == "fps" ? padlauncher::Action::Fps : game ? padlauncher::Action::Steam :
        video2d ? padlauncher::Action::PlayPause : video ? padlauncher::Action::VideoFormat : mode == "placement" ? padlauncher::Action::WindowPlacement : padlauncher::Action::Hub};
    hud.state().padLauncher.videoFormatAvailable = video && !video2d;
    hud.state().padLauncher.kdeShortcuts = true;
    hud.state().padLauncher.frameGenAvailable = video || game;
    hud.state().padLauncher.fpsOn = mode == "fps";
    hud.state().padLauncher.placementAvailable = mode == "placement";
    /* ODYSSEYVK_HUD_PAD_POS=x,y: where the launcher was left (0..1 of its room; 1,1 its corner);
       ODYSSEYVK_HUD_PAD_ARROWS=1: with the arrows that say it can be moved */
    if (const char *pos = std::getenv("ODYSSEYVK_HUD_PAD_POS"))
      std::sscanf(pos, "%f,%f", &hud.state().padLauncher.posX, &hud.state().padLauncher.posY);
    hud.state().padLauncher.moveHint = std::getenv("ODYSSEYVK_HUD_PAD_ARROWS") != nullptr;
    /* (3.0.14) ODYSSEYVK_HUD_WHEEL_PULSE=T: not the launcher but its pulse at a game's start, T seconds in (wheel_pulse.h) */
    if (const char *pulse = std::getenv("ODYSSEYVK_HUD_WHEEL_PULSE"))
      hud.state().padLauncher.pulse = true, hud.state().padLauncher.pulseT = (float)std::atof(pulse);
    /* ODYSSEYVK_HUD_PAD_STICK=x,y: the aiming stick there (-1..1), and what it chooses as the launcher does */
    if (const char *stick = std::getenv("ODYSSEYVK_HUD_PAD_STICK")) {
      auto &wheel = hud.state().padLauncher;
      if (std::sscanf(stick, "%f,%f", &wheel.stickX, &wheel.stickY) == 2) {
        wheel.selected = padlauncher::Action::None;
        wheel.selected = wheel.aim(wheel.stickX, wheel.stickY);
      }
    }
  }
  /* ODYSSEYVK_HUD_LAUNCHER_COVER=x,y,r: another surface's launcher there (fractions of the screen), over this one's guide
     or FPS box; ODYSSEYVK_HUD_STEAM_NOTICE=1: the notice that says how to leave Steam's overlay */
  if (const char *cover = std::getenv("ODYSSEYVK_HUD_LAUNCHER_COVER")) {
    auto &area = hud.state().launcherCover;
    area.on = std::sscanf(cover, "%f,%f,%f", &area.x, &area.y, &area.radius) == 3;
  }
  if (std::getenv("ODYSSEYVK_HUD_STEAM_NOTICE")) {
    hud.state().overlayOn = hud.state().ask = false;
    hud.state().passiveNotice = idioma::tr("Para cerrar la superposición de Steam, pulsa el botón central y elige otra vez Superposición de Steam");
    hud.state().passiveNoticeCentered = true;
  }
  if (const char *mode = std::getenv("ODYSSEYVK_HUD_CONTROLLER_MODE")) {
    const std::string view = mode;
    hud.state().controllerAccent = marca::accent(view == "shaderhub", view == "performance", view == "oem");
  }
  if (const char *app = std::getenv("ODYSSEYVK_HUD_3D_APP")) {
    auto &st = hud.state();
    st.desktop3DApp = app;
    if (st.padLauncher.visible && !st.padLauncher.media) {
      st.padLauncher.exclusionAvailable = true;
      st.padLauncher.excluded = prefs::excludedFrom3D(prefs::leer(), st.desktop3DApp);
      st.padLauncher.selected = padlauncher::Action::Exclude3D;
    }
  }
  if (const char *rate = std::getenv("ODYSSEYVK_HUD_CRT_HZ")) hud.state().crtAutoHz = std::atof(rate);
  /* (v1.17) ODYSSEYVK_HUD_FPS=1|2: the FPS box (1 = with DLSS, 2 = with the network over a game) */
  if (const char *fp = std::getenv("ODYSSEYVK_HUD_FPS"))
    hud.state().fpsModo = std::atoi(fp), hud.state().fpsJuego = 118.0f, hud.state().fpsCapa = 59.0f, hud.state().fg.enPantalla = 177.0f;
  /* (v1.69) ODYSSEYVK_HUD_DLSS=1: with DLSS's depth in use (the word under the box) */
  if (std::getenv("ODYSSEYVK_HUD_DLSS")) hud.state().dlssLive = true, hud.state().depthSource = 1;
  /* (v1.18) ODYSSEYVK_HUD_FPS_ESTILO=0..4: the FPS monitor's style (Hud::State::fpsEstilo) */
  if (const char *fe = std::getenv("ODYSSEYVK_HUD_FPS_ESTILO")) hud.state().fpsEstilo = std::max(0, std::min(4, std::atoi(fe)));
  /* (v1.17) ODYSSEYVK_HUD_MONITOR=1: the box with example watched rows (what was measured here on 27 Nov) */
  if (std::getenv("ODYSSEYVK_HUD_MONITOR"))
    hud.state().monitor = {{"RTX 4090", {{"95", "%"}, {"73", "°C"}, {"8,3", "GB"}, {"366", "W"}}},
                           {"RTX 5080", {{"12", "%"}, {"38", "°C"}, {"1,2", "GB"}, {"28", "W"}}},
                           {"CPU", {{"40", "%"}, {"79", "°C"}}},
                           {"RAM", {{"38,9", "GB"}}},
                           {idioma::tr("Cuadro"), {{"8,5", "ms"}}}};
  /* (v1.18) with the frame time row: without DLSS, the box splits the FPS into real, generated and on screen */
  if (std::getenv("ODYSSEYVK_HUD_MONITOR")) hud.state().fg.tiempoCuadro = true;
  /* (v1.69) ODYSSEYVK_HUD_BORDE=Y: the right edge can be touched, and it was at that height (window pixels) */
  if (const char *bo = std::getenv("ODYSSEYVK_HUD_BORDE")) hud.state().fgEdge = true, hud.state().fgEdgeY = (float)std::atof(bo);
  /* (1.98) ODYSSEYVK_HUD_EDGE_HINT=1: the notice of opening, in the middle (its keys) and at the edges (the frame generation, the hub) */
  if (const char *av = std::getenv("ODYSSEYVK_HUD_EDGE_HINT")) {   /* 2: over a video, only the edges' */
    if (av[0] != '2') hud.state().centerHint = 1.0f, hud.state().mouseKey = "Shift+Ctrl+Space";
    hud.state().edgeHint = 1.0f;
  }
  /* (v1.18) ODYSSEYVK_HUD_MENU_FG=1..10: the frame generation menu open (1 = MAKO in the game, x3 on with MAKO FG; 2 = MAKO
     not loaded in the game; 3 = without MAKO; 4 = without MAKO FG installed, with LSFG, as on Rodolfo's machine, with its
     install button; 5 = installing it, at 40 %; 6 = installed, but the game was opened without it; 7 = without MAKO FG or
     LSFG and without a game below) */
  if (const char *mf = std::getenv("ODYSSEYVK_HUD_MENU_FG")) {
    Hud::State::Fg &g = hud.state().fg;
    int caso = std::atoi(mf);
    hud.state().menuFg = true;
    g.mako = caso != 3, g.generador = caso != 4 && caso != 5 && caso != 7, g.lsfg = caso != 7;
    g.enJuego = caso == 1 || caso == 4 || caso == 5 || caso == 6, g.exe = caso == 7 ? "" : "Raji-Win64-Shipping.exe";
    g.puesta = caso == 1, g.multiplicador = 3, g.flujo = 85, g.rendimiento = true, g.modelo = caso == 4 || caso == 5 ? 0 : 1;
    g.generadorJuego = caso != 6, g.instalando = caso == 5, g.avance = 0.4f;
    g.enPantalla = 180.0f;
    /* (v1.18) 8 = without Lossless Scaling (without a model row) and the automatic part already tested; 9 = the test in
       progress; 10 = over a video (the videos' generation, x3 on) */
    if (caso == 1 || caso == 8) g.automatico = "Flujo 85 % · sin modo rendimiento · probado solo";
    if (caso == 8 || caso == 9) g.lsfg = false, g.enJuego = true, g.puesta = true;
    if (caso == 9) g.automatico = "probando Flujo 75 % · sin modo rendimiento (3 de 4)…";
    if (caso == 11) caso = 10, g.generador = false;   /* (1.98) 11 = over a video without MAKO FG: only the upscaling */
    if (caso == 10) g.video = true, g.videoPuesta = true, g.videoMult = 3, g.exe.clear(), g.lsfg = false, g.reescala = true, g.reescalaDicho = "1080p → 3840×2160 · FSR 1", g.reescalaFinal = 0;
    /* (2.6.17) where the frames are generated. 12 = in the viewer: Weft on, just in time, at work (a game launched through
       gamescope's WSI layer, without MAKO); 13 = the same on a CRT, filling to its refresh; 14 = in the game, kept for the next
       launch (that game, with Neural Forge); 15 = Weft where MAKO is not installed; 16 = Weft off;
       17 = Weft over a video. ODYSSEYVK_HUD_FG_CRT=1: the screen is a CRT, whatever its size */
    g.blocked = g.enJuego ? 0 : 1;   /* as the viewer finds it: MAKO's layer is in the game, or it was launched without it */
    if (caso >= 12 && caso <= 16) {
      g.mako = caso != 15, g.generador = g.mako, g.lsfg = g.mako, g.enJuego = false, g.generadorJuego = true, g.instalando = false, g.automatico.clear();
      g.blocked = 2, g.enGamescope = true, g.launchNeuralForge = caso == 14, g.hzPantalla = 165.0f;
      g.modelo = caso == 14 ? 1 : 2, g.puesta = caso != 16, g.multiplicador = 2, g.jit = caso == 12, g.objetivo = 0;
      g.weftLive = g.modelo == 2 && g.puesta, g.weftJit = g.jit, g.weftReal = 60.0f, g.weftMade = 60.0f, g.weftCost = 2.4f, g.weftMargin = 2.1f, g.weftMisses = 0;
      if (caso == 13) g.fillRefresh = true, g.hzPantalla = 75.0f, g.weftReal = 37.5f, g.weftMade = 37.5f, g.weftCost = 1.1f;
      /* and what the FPS box reads of it (ODYSSEYVK_HUD_FPS=2): the real ones, Weft's and what is on screen */
      if (g.weftLive) g.reales = g.weftReal, g.generados = g.weftMade, g.medida = true, g.enPantalla = g.weftReal + g.weftMade;
    }
    if (caso == 17 || caso == 18)   /* (2.7.5) 18 = the same, generation off (its power button in red, x4 kept) */
      g.video = true, g.videoPuesta = true, g.videoMult = 2, g.videoModelo = 1, g.exe.clear(), g.reescala = false, g.weftLive = true, g.weftReal = 24.0f, g.weftMade = 24.0f, g.weftCost = 1.8f;
    if (caso == 18) g.videoPuesta = false, g.videoMult = 4, g.weftLive = false;
    /* (3.0.12) 19 = Weft over a game with a line of its own, x4 «Adaptativo» at work (61 % generated, at x3 now); 20 = the same menu
       on «Juegos (por defecto)»: Automático (Weft), x0, just in time; 21 = over a video, the videos' default «Automático (Weft)» */
    if (caso >= 19 && caso <= 21) {
      g.mako = g.generador = g.lsfg = true, g.enJuego = false, g.blocked = 2, g.automatico.clear(), g.instalando = false, g.hzPantalla = 165.0f;
      g.modelo = 2, g.puesta = true, g.multiplicador = 4, g.jit = true, g.objetivo = 3, g.propio = true;
      g.weftLive = true, g.weftJit = true, g.weftReal = 55.0f, g.weftMade = 105.0f, g.weftCost = 2.2f, g.weftMargin = 1.9f, g.weftShare = 0.61f, g.weftAdaptiveMult = 3;
      g.reales = 55.0f, g.generados = 105.0f, g.medida = true, g.enPantalla = 160.0f;
      g.defModel = 0, g.defOn = false, g.defMult = 2, g.defPresent = 2, g.defTarget = 0;
      if (caso == 20) g.scope = 1;
      if (caso == 21) g.video = true, g.exe.clear(), g.videoPuesta = true, g.videoMult = 3, g.videoModelo = 2, g.videoJit = true, g.videoObjetivo = 3, g.reescala = false;
    }
    if (const char *crt = std::getenv("ODYSSEYVK_HUD_FG_CRT"); crt && crt[0] == '1') g.fillRefresh = true;
  }
  /* (v1.18) ODYSSEYVK_HUD_FG_CUENTA=reales,generados: what MAKO's counter gives in the FPS box */
  if (const char *fc = std::getenv("ODYSSEYVK_HUD_FG_CUENTA")) {
    float r = 0.0f, g = 0.0f;
    if (std::sscanf(fc, "%f,%f", &r, &g) == 2) hud.state().fg.reales = r, hud.state().fg.generados = g;
  }
  hud.state().controlOjo = true;
  hud.state().rastreoVivo = true;
  hud.state().hud = 3;
  hud.state().legado = o.legado;   /* `--legacy` in the test: the left slider changes name */
  /* the pill's «do not ask again» checkbox: in sight and ticked, which is the wide case. ODYSSEYVK_HUD_RECORDAR=0 removes
     it (viewer launched by hand) and =2 leaves it in sight unticked. */
  const char *rec = std::getenv("ODYSSEYVK_HUD_RECORDAR");
  hud.state().recordarVisible = !(rec && rec[0] == '0');
  hud.state().recordar = !(rec && rec[0] == '2');
  hud.state().remember = rec && rec[0] == '1';
  /* the icon buttons: ODYSSEYVK_HUD_MODO=0 removes them, 1 = normal video set, 2 = split, 3 = smoothed split */
  /* (v1.18) ODYSSEYVK_HUD_PASTILLA2D=EFECTOS[,MULT]: the pill of a screen without 3D, with the effects set (1) or not (0)
     and MAKO's generation at that multiplier (0 = off; without it, there is no MAKO or game) */
  if (const char *p2 = std::getenv("ODYSSEYVK_HUD_PASTILLA2D")) {
    hud.state().pastilla2D = true;
    hud.state().engranaje = true;
    hud.state().efectosPuestos = p2[0] == '1';
    hud.state().p2dRendimiento = shaderhub::rendimiento();   /* (v1.18) its button: ODYSSEYVK_SHADERHUB_RENDIMIENTO=1 */
    if (const char *c = std::strchr(p2, ',')) {
      hud.state().fg.mako = true, hud.state().fg.exe = "Juego.exe";
      hud.state().fg.puesta = std::atoi(c + 1) >= 2;
      if (hud.state().fg.puesta) hud.state().fg.multiplicador = std::atoi(c + 1);
    }
  }
  const char *modo = std::getenv("ODYSSEYVK_HUD_MODO");
  hud.state().modoVisible = !(modo && modo[0] == '0');
  hud.state().modo3d = (modo && modo[0] >= '2' && modo[0] <= '3') ? modo[0] - '0' : 1;
  if (const char *linea = std::getenv("ODYSSEYVK_HUD_LINEA")) hud.setInfo(linea);
  if (const char *cuerpo = std::getenv("ODYSSEYVK_HUD_CUERPO")) hud.setAskText("", cuerpo);
  /* ODYSSEYVK_HUD_PANEL=0|1: the settings panel instead of the card, on that tab (0 = Ajustes, 1 = Juegos), with what there
     really is in serve.conf and in the Steam library */
  hud.state().engranaje = true;
  hud.state().marco = !(std::getenv("ODYSSEYVK_PANEL_VIEJO") && std::getenv("ODYSSEYVK_PANEL_VIEJO")[0] == '1');
  hud.state().desdePastilla = std::getenv("ODYSSEYVK_DESDE_PASTILLA") != nullptr;
  hud.state().videoEffects = std::getenv("ODYSSEYVK_HUD_VIDEO_EFFECTS") != nullptr;
  hud.state().effectsButton = hud.state().videoEffects || std::getenv("ODYSSEYVK_HUD_GAME_EFFECTS") != nullptr;
  hud.state().effectsFromViewer = hud.state().effectsButton && std::getenv("ODYSSEYVK_HUD_PANEL") != nullptr;
  /* (v1.16) full screen; in its window with ODYSSEYVK_PANEL_VENTANA=1. (3.1) Over a game or a video too (panel_window.h); never with the
     controller (ODYSSEYVK_HUD_MANDO): then the full card and no pill. ODYSSEYVK_HUD_VENTANA=W,H: the window that size, in virtual points */
  hud.state().windowCan = hud.state().marco;
  hud.state().marcoVentana = hud.state().marco && std::getenv("ODYSSEYVK_PANEL_VENTANA") && !std::getenv("ODYSSEYVK_HUD_MANDO");
  if (const char *wv = std::getenv("ODYSSEYVK_HUD_VENTANA")) std::sscanf(wv, "%f,%f", &hud.state().panelAncho, &hud.state().panelAlto);
  /* ODYSSEYVK_HUD_APARICION=0..1: the panel half appeared (how much it has risen) */
  if (const char *ap = std::getenv("ODYSSEYVK_HUD_APARICION")) hud.state().aparicion = (float)std::atof(ap);
  if (const char *pn = std::getenv("ODYSSEYVK_HUD_PANEL")) {
    hud.state().ask = false;
    hud.state().panel = true;
    hud.state().pestana = std::clamp(std::atoi(pn), 0, 127);   /* (2.8.0) plugins' tabs come after the Gamepad one; (3.1) pinned sections at 64 + their number */
    hud.state().padTabShown = hud.state().pestana == panellayout::kGamepadTab || std::getenv("ODYSSEYVK_HUD_PAD_TAB");   /* the tab only exists once a controller is in use */
    if (hud.state().pestana == panellayout::kGamepadTab) {
      hud.state().gamepadProfile = padprofiles::Video;
      hud.state().gamepadBindings = padprofiles::load()[padprofiles::Video];
      hud.state().gamepadSnapshot.name = "PDP Afterglow Wave";
      hud.state().gamepadSnapshot.rumble = true;
      hud.state().gamepadSnapshot.grabbed = true;
      hud.state().gamepadSnapshot.pressure[pad::A] = 1.0f;
      hud.state().gamepadSnapshot.pressure[pad::Right] = 1.0f;
      hud.state().gamepadSnapshot.pressure[pad::RT] = 0.68f;
      hud.state().gamepadSnapshot.lx = -0.52f;
      hud.state().gamepadSnapshot.ry = 0.78f;
    }
    std::vector<std::string> ids;
    /* ODYSSEYVK_HUD_CAPTURA=3d (v1.09): that shortcut waiting for its new combination */
    std::string pieCaptura;
    if (const char *cap = std::getenv("ODYSSEYVK_HUD_CAPTURA")) {
      bool cerrar = false;
      prefs::aplicar(std::string("atajo:") + cap, 0, 0.0f, true, {}, &pieCaptura, &cerrar);
    }
    /* (v1.15) ODYSSEYVK_HUD_INTEG=APPID: that game's Integraciones (with ODYSSEYVK_HUD_PANEL=2);
       ODYSSEYVK_HUD_EDITA=clave=texto: typing that text in that field */
    if (const char *ij = std::getenv("ODYSSEYVK_HUD_INTEG")) prefs::integracionesDe(ij);
    /* (v1.18) ODYSSEYVK_HUD_EFECTOS=*|APPID: the effects page (with ODYSSEYVK_HUD_PANEL=5);
       ODYSSEYVK_HUD_JUEGO_PANEL=APPID: the panel open over that game */
    if (const char *ef = std::getenv("ODYSSEYVK_HUD_EFECTOS")) prefs::efectosDe(ef);
    if (const char *jp = std::getenv("ODYSSEYVK_HUD_JUEGO_PANEL")) prefs::juegoDelPanel(jp);
    /* (v1.18) ODYSSEYVK_HUD_VISTA_EN_VIVO=1: the panel over a game's 3D; ODYSSEYVK_HUD_VISTA_PREVIA=1, with the effects'
       preview ticked (the column and the labels on each side of the line) */
    hud.state().vistaEnVivo = std::getenv("ODYSSEYVK_HUD_VISTA_EN_VIVO") != nullptr;
    hud.state().vistaEfectos = std::getenv("ODYSSEYVK_HUD_VISTA_PREVIA") != nullptr;
    hud.state().vistaFondos = std::getenv("ODYSSEYVK_HUD_VISTA_FONDOS") != nullptr;   /* (2.0) and Fondos', with ODYSSEYVK_HUD_PANEL=6 */
    /* (2.7.5) ODYSSEYVK_HUD_VISTA_RAYA=0..1: where the preview line is (over the whole screen); ODYSSEYVK_HUD_VISTA_MEDIDA=text: what it costs */
    if (const char *raya = std::getenv("ODYSSEYVK_HUD_VISTA_RAYA"))
      for (float &r : hud.state().vistaRaya) r = std::clamp((float)std::atof(raya), 0.02f, 0.98f);
    if (const char *medida = std::getenv("ODYSSEYVK_HUD_VISTA_MEDIDA")) hud.state().vistaMedida = medida;
    /* (2.2) ODYSSEYVK_HUD_VIDEO=1: over a video (as the panel tells prefs): Reescalado in Integraciones' place, Efectos from 3D and Reescalado */
    if (std::getenv("ODYSSEYVK_HUD_VIDEO")) prefs::sobreVideo(true);
    /* (2.2) ODYSSEYVK_HUD_DESDE=N: Efectos or Fondos opened from that tab (its way back says it) */
    if (const char *de = std::getenv("ODYSSEYVK_HUD_DESDE")) hud.state().pageFrom = std::atoi(de);
    /* (3.1.2) SPATIALHUB_HUD_CHIP=1: the page was opened by its chip at the end of the tab row (it docks to the row's edge) */
    if (std::getenv("SPATIALHUB_HUD_CHIP") && Hud::isPage(hud.state().pestana)) hud.state().chipPage = hud.state().pestana;
    /* (2.2) as in the panel: Efectos and Fondos full screen are always in their column (ODYSSEYVK_PANEL_VENTANA=1, the window, has none) */
    if (hud.state().marco && !hud.state().marcoVentana && (hud.state().pestana == 5 || hud.state().pestana == 6)) {
      hud.state().vistaEfectos = hud.state().vistaEfectos || hud.state().pestana == 5;
      hud.state().vistaFondos = hud.state().pestana == 6;
    }
    /* (v1.18) ODYSSEYVK_HUD_APLICAR=id|sub|frac;...: those hits on the panel before painting it (what a click would do) */
    if (const char *ap = std::getenv("ODYSSEYVK_HUD_APLICAR")) {
      std::string todo = ap, uno;
      std::stringstream ss(todo);
      while (std::getline(ss, uno, ';')) {
        const size_t b1 = uno.find('|'), b2 = b1 == std::string::npos ? b1 : uno.find('|', b1 + 1);
        const std::string id = uno.substr(0, b1);
        const int sub = b1 == std::string::npos ? 0 : std::atoi(uno.c_str() + b1 + 1);
        const float frac = b2 == std::string::npos ? 0.0f : (float)std::atof(uno.c_str() + b2 + 1);
        std::string aviso;
        bool cerrar = false;
        const bool ok = prefs::aplicar(id, sub, frac, true, prefs::allGames(), &aviso, &cerrar);
        std::printf("  aplicar %s: %s%s%s\n", id.c_str(), ok ? "si" : "no", aviso.empty() ? "" : " · ", aviso.c_str());
      }
    }
    if (const char *ed = std::getenv("ODYSSEYVK_HUD_EDITA")) {
      const std::string t = ed;
      const size_t ig = t.find('=');
      if (ig != std::string::npos) prefs::probarEdicion(t.substr(0, ig), t.substr(ig + 1));
    }
    /* (v1.16) ODYSSEYVK_HUD_DEPURACION=1: the debug view (the two lists of networks in a column on the left) */
    hud.state().depuracion = std::getenv("ODYSSEYVK_HUD_DEPURACION") != nullptr;
    /* (v1.89) a wide canvas (--w 3440 --h 1440) goes in halves, unless there is something in front; ODYSSEYVK_HUD_MONITOR_CLAVE: whose screen it is */
    hud.state().ultrawide = panellayout::ultrawide((float)W, (float)H);
    hud.state().onDesktop = !std::getenv("ODYSSEYVK_HUD_SESION") && !std::getenv("ODYSSEYVK_HUD_JUEGO_PANEL");
    if (const char *mk = std::getenv("ODYSSEYVK_HUD_MONITOR_CLAVE")) hud.state().monitorKey = mk;
    /* (v1.92) ODYSSEYVK_HUD_MODO=DP-7=1600x1200: the mode the system has that screen in */
    if (const char *mo = std::getenv("ODYSSEYVK_HUD_MODO")) {
      const std::string m = mo;
      int mw = 0, mh = 0;
      if (const size_t eq = m.find('='); eq != std::string::npos && std::sscanf(m.c_str() + eq + 1, "%dx%d", &mw, &mh) == 2) hud.state().modes.push_back({m.substr(0, eq), {mw, mh}});
    }
    /* (3.0.44) SPATIALHUB_HUD_HEADCAL=STEP,STEPS,TX,TY,LX,LY,HOLD,GREEN[,YAW,PITCH] (fractions of the screen; LX -1 no head) or «result»:
       the posture's and the calibration's screen in that state */
    if (const char *hc = std::getenv("SPATIALHUB_HUD_HEADCAL")) {
      Hud::State::HeadCalibration &c = hud.state().headCal;
      c.on = true;
      if (std::string(hc).rfind("probe", 0) == 0) {   /* (3.0.56) probe,TX,TY,LX,LY: the head probe's screen */
        float tx = 0.5f, ty = 0.06f, lx = 0.52f, ly = 0.3f;
        std::sscanf(hc, "probe,%f,%f,%f,%f", &tx, &ty, &lx, &ly);
        c.big = true, c.target[0] = tx, c.target[1] = ty, c.look[0] = lx, c.look[1] = ly, c.hold = 0.4f;
        c.line = idioma::tr(ty < 0.3f ? "Mira al borde de arriba" : ty > 0.7f ? "Mira al borde de abajo" : tx < 0.3f ? "Mira al borde izquierdo" : tx > 0.7f ? "Mira al borde derecho" : "Mira al centro");
        c.sub = idioma::trf("{} s", {"3"});
      } else if (std::string(hc).rfind("ring", 0) == 0) {   /* ring,DONE-MASK,ACTIVE,HOLD,LX,LY: the eight dots after the centre */
        unsigned mask = 0;
        int active = -1;
        float hold = 0.0f, lx = -1.0f, ly = -1.0f;
        std::sscanf(hc, "ring,%u,%d,%f,%f,%f", &mask, &active, &hold, &lx, &ly);
        c.dots = {{0.04f, 0.5f}, {0.96f, 0.5f}, {0.5f, 0.06f}, {0.5f, 0.94f}, {0.04f, 0.06f}, {0.96f, 0.06f}, {0.04f, 0.94f}, {0.96f, 0.94f}};
        c.dotHold.assign(8, 0.0f), c.dotDone.assign(8, false);
        int done = 1;
        for (int k = 0; k < 8; k++) c.dotDone[(size_t)k] = mask & (1u << k), done += (mask >> k) & 1u;
        if (active >= 0 && active < 8) c.dotHold[(size_t)active] = hold;
        c.step = done, c.steps = 9, c.look[0] = lx, c.look[1] = ly;
        c.line = idioma::tr("Mira a cada punto y quédate quieto");
        c.sub = idioma::tr("en el orden que quieras");
        hud.state().headPosePreview.valid = lx >= 0.0f;
        hud.state().headPosePreview.yaw = (lx - 0.5f) * 50.0f, hud.state().headPosePreview.pitch = (ly - 0.5f) * 40.0f;
      } else if (std::string(hc) == "result") {
        c.result = true;
        c.line = idioma::trf("Calibración {} · error {} cm", {idioma::tr("Buena"), "1,8"});
        c.lines = {std::string(idioma::tr("Centro")) + ": 0,6 cm", std::string(idioma::tr("Borde izquierdo")) + ": 2,1 cm",
                   std::string(idioma::tr("Borde derecho")) + ": 1,7 cm", std::string(idioma::tr("Borde de arriba")) + ": 2,4 cm",
                   std::string(idioma::tr("Borde de abajo")) + ": 1,9 cm", std::string(idioma::tr("Centro otra vez")) + ": 0,8 cm"};
        c.sub = idioma::tr("A para repetir · B para cerrar");
      } else {
        float v[10] = {1, 1, 0.5f, 0.5f, -1, -1, 0, 0, 0, 0};
        std::sscanf(hc, "%f,%f,%f,%f,%f,%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]);
        c.step = (int)v[0], c.steps = (int)v[1], c.target[0] = v[2], c.target[1] = v[3], c.look[0] = v[4], c.look[1] = v[5];
        c.hold = v[6], c.green = v[7] > 0.5f, c.greenFor = 0.15f;
        c.line = idioma::tr(c.step <= 1 ? "Mira al punto y quédate quieto" : "Mira al punto del borde y quédate quieto");
        c.sub = idioma::tr(c.step <= 1 ? "Centro" : c.target[0] < 0.3f ? "Borde izquierdo" : c.target[0] > 0.7f ? "Borde derecho" : c.target[1] < 0.3f ? "Borde de arriba" : "Borde de abajo");
        hud.state().headPosePreview.valid = v[4] >= 0.0f, hud.state().headPosePreview.yaw = v[8], hud.state().headPosePreview.pitch = v[9];
      }
    }
    /* (3.0.30) SPATIALHUB_HUD_SETTINGS=display: that section of Ajustes open (empty or unset: its tiles) */
    if (const char *se = std::getenv("SPATIALHUB_HUD_SETTINGS")) prefs::settingsSection(se);
    {   /* (3.0.44) how long filling the open tab takes, and again warm (the panel fills Ajustes again every second) */
      const auto t0 = std::chrono::steady_clock::now();
      prefs::llenar(hud.state(), prefs::leer(), prefs::allGames(), ids);
      const auto t1 = std::chrono::steady_clock::now();
      prefs::llenar(hud.state(), prefs::leer(), prefs::allGames(), ids);
      const auto t2 = std::chrono::steady_clock::now();
      std::printf("  fill: %.1f ms, again %.1f ms\n", std::chrono::duration<double, std::milli>(t1 - t0).count(),
                  std::chrono::duration<double, std::milli>(t2 - t1).count());
    }
    /* (3.0.40) a plugin's tab that is not there (no plugin installed in this HOME): the first one, said, instead of a crash */
    if ((size_t)hud.state().pestana >= hud.state().pestanas.size() ||
        (hud.state().pestana > 0 && hud.state().pestanas[(size_t)hud.state().pestana].empty())) {
      std::printf("  tab %d does not exist here (%zu tabs): painting tab 0\n", hud.state().pestana, hud.state().pestanas.size());
      hud.state().pestana = 0;
      prefs::llenar(hud.state(), prefs::leer(), prefs::allGames(), ids);
    }
    /* (3.0.56) SPATIALHUB_HUD_DUMP_ROWS=1: each row of the tab as filled (its id, type and label) and the title bar's options, for the
       audit that keeps every setting in one place (tools/rows_once.py) */
    if (std::getenv("SPATIALHUB_HUD_DUMP_ROWS")) {
      for (size_t k = 0; k < hud.state().items.size() && k < ids.size(); k++)
        std::printf("  row\t%d\t%s\t%d\t%s\n", hud.state().pestana, ids[k].c_str(), (int)hud.state().items[k].tipo, hud.state().items[k].rotulo.c_str());
      for (const Hud::State::Tesela &t : hud.state().teselas) std::printf("  option\t%s\t%s\n", t.id.c_str(), t.titulo.c_str());
    }
    /* (1.98) ODYSSEYVK_HUD_MAKO=offer|downloading|done|failed: the MAKO FG offer of the first opening (mako_offer.h) in that
       phase, with MAKO's layer on the machine; «-nomako» after it, without it */
    if (const char *mo = std::getenv("ODYSSEYVK_HUD_MAKO")) {
      const std::string m = mo;
      Hud::State::MakoOffer &offer = hud.state().makoOffer;
      makooffer::start(offer);
      offer.layer = m.find("-nomako") == std::string::npos;
      mako::Instalacion in;   /* what `spatialhub mako install` would have noted */
      if (m.rfind("downloading", 0) == 0) in.enMarcha = true, in.hecho = 8000000, in.total = mako::bytesGenerador();
      else if (m.rfind("done", 0) == 0) in.lista = true;
      else if (m.rfind("failed", 0) == 0) in.error = std::string(idioma::tr("sin conexión: no se llegó a Hugging Face")) + " (curl 6)";
      makooffer::follow(offer, in, 0, 0);
    }
    /* (2.8.2) ODYSSEYVK_HUD_PICKER=choose|chosen|notice|working: the first start's plugin picker in that phase (nothing is started);
       ODYSSEYVK_HUD_PICKER_SCROLL=N scrolls its rows N points, ODYSSEYVK_HUD_PICKER_FOCUS=N puts the controller's ring on row N */
    if (const char *pk = std::getenv("ODYSSEYVK_HUD_PICKER")) {
      prefs::pickerDemo(hud.state(), pk);
      /* ODYSSEYVK_HUD_PICKER_TAPS=2;2;main: those rows (or «main», «skip») answered first, as A or a click would */
      if (const char *pt = std::getenv("ODYSSEYVK_HUD_PICKER_TAPS")) {
        std::stringstream ss(pt);
        for (std::string one; std::getline(ss, one, ';');) {
          const int hit = one == "main" ? (int)Hud::HitPickerMain : one == "skip" ? (int)Hud::HitPickerSkip : (int)Hud::HitPickerRow;
          const bool closed = prefs::pickerAnswer(hud.state(), hit, std::atoi(one.c_str()), nullptr);
          std::printf("  picker %s: %s\n", one.c_str(), closed ? "closed" : hud.state().picker.main.c_str());
        }
      }
      if (const char *ps = std::getenv("ODYSSEYVK_HUD_PICKER_SCROLL")) hud.correr((float)std::atof(ps));
      if (const char *pf = std::getenv("ODYSSEYVK_HUD_PICKER_FOCUS"))
        hud.state().pad = true, hud.state().padHit = (int)Hud::HitPickerRow, hud.state().padItem = -1, hud.state().padSub = std::atoi(pf);
    }
    /* (2.2) ODYSSEYVK_HUD_FULL3D_AVISO=1: the hint inviting to try Full 3D mode (full3d_hint.h), at the first 3D monitor's chip */
    hud.state().full3dHint = std::getenv("ODYSSEYVK_HUD_FULL3D_AVISO") != nullptr;
    /* (v1.79) ODYSSEYVK_HUD_ANCHO=POINTS: the interface that wide */
    if (const char *cw = std::getenv("ODYSSEYVK_HUD_ANCHO")) hud.state().contentW = (float)std::atof(cw);
    /* (3.0.34) ODYSSEYVK_HUD_ESCALA=1.5: the monitor's scale, for how many plugin cards go in a row */
    if (const char *sc = std::getenv("ODYSSEYVK_HUD_ESCALA")) hud.state().cardScale = (float)std::atof(sc);
    /* ODYSSEYVK_HUD_MENU_TESELA=fps_juego opens the FPS tile for a render. */
    if (const char *mt = std::getenv("ODYSSEYVK_HUD_MENU_TESELA"))
      for (size_t k = 0; k < hud.state().teselas.size(); k++)
        if (hud.state().teselas[k].id == mt && hud.state().teselas[k].id == "fps_juego") {
          std::vector<std::string> claves;
          prefs::opcionesMonitor(hud.state().menuOpciones, hud.state().menuMarcadas, claves);
          for (const std::string &c : claves) hud.state().menuRedondas.push_back(c.find(':') != std::string::npos);
          hud.state().teselaMenu = (int)k;
        }
    /* (v1.16) ODYSSEYVK_HUD_DESPLEGADO=lista:red (or lista:redvid): that drop-down open */
    if (const char *dp = std::getenv("ODYSSEYVK_HUD_DESPLEGADO"))
      for (size_t k = 0; k < ids.size(); k++)
        if (ids[k].substr(0, ids[k].find('\x1f')) == dp) hud.state().desplegado = (int)k;
    hud.state().fijado = panelFijado();   /* the pin, as the panel left it (experimental branch) */
    colorResaltadoKde(hud.state().acentoPanel);   /* KDE's accent; ODYSSEYVK_HUD_ACENTO=r,g,b sets it by hand */
    if (const char *ac = std::getenv("ODYSSEYVK_HUD_ACENTO")) {
      int r = 0, g = 0, b = 0;
      if (std::sscanf(ac, "%d,%d,%d", &r, &g, &b) == 3)
        hud.state().acentoPanel[0] = r / 255.0f, hud.state().acentoPanel[1] = g / 255.0f, hud.state().acentoPanel[2] = b / 255.0f;
    }
    /* ODYSSEYVK_HUD_TAMANO=ANCHOxALTO: the panel with that size, as if its corner had been dragged */
    if (const char *tm = std::getenv("ODYSSEYVK_HUD_TAMANO")) {
      float an = 0, al = 0;
      if (std::sscanf(tm, "%fx%f", &an, &al) == 2) hud.state().panelAncho = an, hud.state().panelAlto = al;
    }
    /* ODYSSEYVK_HUD_SESION=1: as with a video or a game in 3D below (without the Juegos tab) */
    /* (v1.16) inside a game: Integraciones in grey and in Juegos only ODYSSEYVK_HUD_JUEGO=appid's in colour */
    if (std::getenv("ODYSSEYVK_HUD_SESION") && hud.state().pestanas.size() > 2) {
      hud.state().pestanaGris.assign(hud.state().pestanas.size(), false);
      hud.state().pestanaGris[2] = true;
      const char *jA = std::getenv("ODYSSEYVK_HUD_JUEGO");
      if (!jA) hud.state().pestanaGris[1] = true;   /* without a game (a video): Juegos in grey too */
      for (size_t k = 0; k < hud.state().items.size() && k < ids.size(); k++)
        if (hud.state().items[k].tipo == Hud::ItemPanel::Juego) {
          hud.state().items[k].ayudas.clear();
          hud.state().items[k].gris = !jA || ids[k] != std::string("juego:") + jA;
        }
    }
    /* (2.0) Fondos is seen at once: there it says nothing (Rodolfo: «si los muestra en tiempo real no aplica el mensaje de se aplica en el sig video») */
    hud.state().pie = !pieCaptura.empty() ? pieCaptura : hud.state().pestana == 6 || hud.state().pestana == panellayout::kGamepadTab ?
        std::string() : std::string(idioma::tr("se aplica desde el siguiente vídeo"));
    hud.state().version = std::string(hubidentity::kProductName) + " " + ODYSSEYVK_VERSION;
    if (const char *co = std::getenv("ODYSSEYVK_HUD_CORRIDA")) hud.state().corrida = (float)std::atof(co), hud.state().settingsJump.clear();   /* (3.0.56) that scroll, not the section's */
    /* ODYSSEYVK_HUD_COPIADO=1 (v1.14): the Copiar button of Juegos' footer just clicked («Copiado») */
    if (std::getenv("ODYSSEYVK_HUD_COPIADO")) hud.state().pieCopiado = true;
    /* ODYSSEYVK_HUD_MENU_IDIOMA=1 (v1.07): with the languages' list open */
    if (std::getenv("ODYSSEYVK_HUD_MENU_IDIOMA")) hud.state().menuIdioma = true;
  }
  /* ODYSSEYVK_HUD_RENDIMIENTO=0|1|2 (experimental branch): the performance mode's pill with that preset set (-1 = values by
     hand); with ODYSSEYVK_HUD_MENU_RENDIMIENTO=1, its menu open */
  if (const char *r = std::getenv("ODYSSEYVK_HUD_RENDIMIENTO")) {
    hud.state().rendimiento = true;
    hud.state().preajuste = std::atoi(r);
    if (hud.state().preajuste >= 0 && hud.state().preajuste < 3) {
      const rendimiento::Preajuste &p = rendimiento::kPreajustes[hud.state().preajuste];
      const float v[4] = {p.mezcla, p.ganancia, p.topes, p.paralaje};
      for (int k = 0; k < 4; k++) hud.state().rendValor[k] = v[k];
    }
    const char *m = std::getenv("ODYSSEYVK_HUD_MENU_RENDIMIENTO");
    hud.state().menuRendimiento = m && m[0] == '1';
  }
  /* the pill with serve.conf's shortcuts (v1.09), as the viewer sets it */
  hud.state().teclas = atajos::renglonPastilla(o.legado);
  hud.state().teclasRendimiento = atajos::renglonPastilla(o.legado, true);
  /* ODYSSEYVK_HUD_FOCO=0|1 (experimental branch): the pill with the automatic Focus's chip, removed or set */
  /* the Auto/Manual button's menu open (without a converter too, v1.12) */
  hud.state().menuNormal = std::getenv("ODYSSEYVK_HUD_MENU_NORMAL") != nullptr;
  if (const char *fo = std::getenv("ODYSSEYVK_HUD_FOCO")) {
    hud.state().focoVisible = true;
    hud.state().focoAuto = fo[0] == '1';
    hud.state().focoPlano = 70, hud.state().focoSalida = 32, hud.state().focoAlcance = 144;   /* what was measured */
    hud.state().focoRelieve = 81;
    /* (v1.50) ODYSSEYVK_HUD_MARGEN=15: over a video, with its margin of reach and the head's parallax */
    if (const char *mg = std::getenv("ODYSSEYVK_HUD_MARGEN")) {
      hud.state().reachMargin = std::max(0, std::min(50, std::atoi(mg)));
      hud.state().headParallax = 60;
      hud.state().focoAlcance = 100 + hud.state().reachMargin;
      /* (v1.68) its presets and its strength (ODYSSEYVK_HUD_FUERZA), over a game with ODYSSEYVK_HUD_JUEGO=1 */
      const char *st = std::getenv("ODYSSEYVK_HUD_FUERZA");
      const bool game = std::getenv("ODYSSEYVK_HUD_JUEGO") != nullptr;
      hud.state().reliefWhose = game ? relief::kGame : relief::kVideo;
      hud.state().reliefStrength = st ? relief::strengthFrom(st) : relief::kStrengthDefault;
      if (game) hud.state().headParallaxMost = oem::kHeadMost, hud.state().headParallax = oem::kHeadDefault;
      hud.state().reliefTakesParallax = true;
      hud.state().reliefPreset = relief::which(hud.state().reliefWhose, hud.state().reachMargin, hud.state().reliefStrength, hud.state().headParallax);
    }
  }
  /* (v1.49) ODYSSEYVK_HUD_OEM=0|1: over a game that gives its depth, the capsule in Native and the OEM mode's pill, off or on */
  if (const char *oe = std::getenv("ODYSSEYVK_HUD_OEM")) {
    hud.state().focoVisible = hud.state().focoAuto = true;
    hud.state().oemPill = true, hud.state().oemBase = 3;
    hud.state().depthSource = oe[0] == '1' ? 4 : 3;
  }
  if (std::getenv("ODYSSEYVK_HUD_OEM") && hud.state().reachMargin >= 0)   /* (v1.56) the OEM mode's own two */
    hud.state().headParallaxMost = oem::kHeadMost, hud.state().headParallax = oem::kHeadDefault, hud.state().focoVisible = false,
    hud.state().reliefWhose = relief::kOem, hud.state().reliefStrength = -1, hud.state().reliefTakesParallax = true,   /* (v1.68) */
    hud.state().reliefPreset = relief::which(relief::kOem, hud.state().reachMargin, relief::kStrengthDefault, hud.state().headParallax);
  /* ODYSSEYVK_HUD_ACTUALIZACION=0.99 (workshop, v0.95): the card at the edge announcing that version */
  if (const char *av = std::getenv("ODYSSEYVK_HUD_ACTUALIZACION")) {
    hud.state().ask = true;
    hud.state().panel = false;
    hud.state().askActualizacion = av;
    hud.state().version = std::string(hubidentity::kProductName) + " " + ODYSSEYVK_VERSION;
  }
  /* ODYSSEYVK_HUD_AVISO=1 (workshop, v1.00): the notice card, with the crash detector's text */
  if (std::getenv("ODYSSEYVK_HUD_AVISO")) {
    hud.state().ask = true;
    hud.state().panel = false;
    hud.state().askAviso = idioma::trf("El juego se cerró a los {} s de entrar en 3D", {"48"});
    hud.state().askAvisoLineas = {idioma::tr("Si se cayó, ábrelo en ventana sin bordes (borderless) y vuelve a probar."),
                                  idioma::tr("A pantalla completa exclusiva choca con el visor al cambiar de modo."),
                                  idioma::tr("Para dejarlo en 2D, cambia su interruptor en la pestaña Juegos.")};
    /* ODYSSEYVK_HUD_AVISO=tapa (v1.12): the «the game covers the 3D» one, with its countdown at 4 (or at
       ODYSSEYVK_HUD_AVISO_CUENTA) */
    /* (v1.18) ODYSSEYVK_HUD_AVISO=steam: the one about the launch options written in Steam */
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "steam")) {
      hud.state().askAviso = idioma::tr("Opciones de lanzamiento escritas en Steam");
      hud.state().askAvisoLineas = {idioma::trf("{} juegos de Steam llevan ya lo de Integraciones.", {"3"}),
                                    idioma::tr("Se escribieron al cerrarse Steam; queda una copia de lo de antes.")};
      hud.state().askAvisoCuenta = 8;
    }
    /* (v1.55) ODYSSEYVK_HUD_AVISO=traspaso: the game that cannot be moved to another monitor */
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "traspaso")) {
      hud.state().askAviso = idioma::trf("El juego no se deja pasar a {}", {"DP-7 · SONY"});
      hud.state().askAvisoLineas = {idioma::tr("Se cierra y se vuelve a abrir en esa pantalla."), idioma::tr("Lo que no tengas guardado en el juego se pierde.")};
      hud.state().askAvisoReabrir = true;
      hud.state().askAvisoCuenta = 15;
    }
    /* (v1.59) ODYSSEYVK_HUD_AVISO=proporcion: the game that does not change of shape while it is open */
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "proporcion")) {
      hud.state().askAviso = idioma::tr("El juego no cambia de proporción en marcha");
      hud.state().askAvisoLineas = {idioma::trf("Para verlo en {} hay que cerrarlo y volver a abrirlo.", {"16:10"}), idioma::tr("Lo que no tengas guardado en el juego se pierde.")};
      hud.state().askAvisoReabrir = hud.state().askAvisoDejar = true;
      hud.state().askAvisoCuenta = 25;
    }
    /* (3.0.2) ODYSSEYVK_HUD_AVISO=plugin: the one a plugin update leaves once installed (`spatialhub plugin updates --auto`) */
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "plugin")) {
      hud.state().askAviso = idioma::trf("Complemento {} actualizado a {}", {"neural", "0.5.2"});
      hud.state().askAvisoLineas.clear();
      hud.state().askAvisoCuenta = 8;
    }
    /* (3.0.8) ODYSSEYVK_HUD_AVISO=plugin-updating: the one the service shows while it relaunches the viewer to install an update */
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "plugin-updating")) {
      hud.state().askAviso = idioma::trf("Actualizando {}…", {"neural"});
      hud.state().askAvisoLineas = {idioma::tr("El visor 3D se cierra y vuelve en un momento.")};
      hud.state().askAvisoCuenta = 4;
    }
    /* (3.0.4) ODYSSEYVK_HUD_AVISO=aplicar: lines waiting for Steam to close, with «Cerrar y aplicar» (=aplicar-juego: a game open) */
    if (!std::strncmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "aplicar", 7)) {
      const bool withGame = !std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "aplicar-juego");
      hud.state().askAviso = idioma::tr("Hay opciones de lanzamiento por aplicar");
      hud.state().askAvisoLineas = {idioma::trf("{} juegos de Steam esperan a que Steam se cierre.", {"8"}),
                                    withGame ? std::string(idioma::tr("Se cierran Steam y el juego abierto, y se vuelven a abrir."))
                                             : std::string(idioma::tr("Se cierra Steam, se escriben y se vuelve a abrir."))};
      hud.state().askAvisoReabrir = true;
      hud.state().askAvisoSi = idioma::tr("Cerrar y aplicar");
      hud.state().askAvisoNo = idioma::tr("Luego");
    }
    if (!std::strcmp(std::getenv("ODYSSEYVK_HUD_AVISO"), "tapa")) {
      hud.state().askAviso = idioma::tr("El juego tapa el 3D");
      hud.state().askAvisoLineas = {idioma::tr("A pantalla completa exclusiva el escritorio pone al juego sobre el visor."),
                                    idioma::tr("Ponlo en ventana sin bordes (borderless): así el 3D se ve encima."),
                                    idioma::tr("Con gamescope igual: también tiene que ir sin bordes.")};
      const char *c = std::getenv("ODYSSEYVK_HUD_AVISO_CUENTA");
      hud.state().askAvisoCuenta = c ? std::atoi(c) : 4;
    }
  }
  /* ODYSSEYVK_HUD_RATON=x,y leaves the pointer still at that point: the highlight of what it has below is seen */
  if (const char *raton = std::getenv("ODYSSEYVK_HUD_RATON")) {
    float rx = -1.0f, ry = -1.0f;
    if (std::sscanf(raton, "%f,%f", &rx, &ry) == 2) {
      hud.begin(W, H);   /* the scale comes out of the first layout */
      hud.setMouse(rx, ry);
      hud.stripSide();   /* (3.1) as the overlay does on each motion: the strip and its gutter go to the side the pointer is near */
    }
  }
  hud.begin(W, H);
  /* (1.98) ODYSSEYVK_HUD_MANDO=STEPS: the controller drives it (gamepad.h). The ring starts where opening the hub puts it, and each
     step, separated by commas, does what its button would: `up`, `down`, `left`, `right`, `lb`, `rb`, `lt`, `rt`, `scroll-up`, `scroll-down`, `view`, `+` / `-` (a slider
     one step), a number K (the K-th control of the list below) and `east` (A and B swapped). `-` alone (or empty) only starts.
     It lists what the controller can reach, with `*` on the one that has the focus */
  if (const char *md = std::getenv("ODYSSEYVK_HUD_MANDO")) {
    hud.state().pad = true;
    if (hud.state().menuFg) hud.state().padGuideCollapsed = true;   /* as the viewer does: the guide folds while the frame generation menu is open */
    /* ODYSSEYVK_HUD_CABEZA=x,y (-1..1): the face seen there, for the cover with the focus (without a camera) */
    /* ODYSSEYVK_HUD_PUNTERO=x,y: the left stick's pointer there (virtual points), with the ring stepped aside */
    if (const char *hp = std::getenv("ODYSSEYVK_HUD_PUNTERO"))
      if (std::sscanf(hp, "%f,%f", &hud.state().padPointerX, &hud.state().padPointerY) == 2)
        hud.state().padPointer = true;
    /* ODYSSEYVK_HUD_CARRUSEL=J: Juegos' carousel up with that letter in front (the strip marks it; the covers are the panel's GL, not drawn here) */
    if (const char *hk = std::getenv("ODYSSEYVK_HUD_CARRUSEL")) hud.state().padCarousel = true, hud.state().padCarouselOk = true, hud.state().padCarouselLetter = hk;
    const char *hc = std::getenv("ODYSSEYVK_HUD_CABEZA");
    if (hc) hud.state().padHead = std::sscanf(hc, "%f,%f", &hud.state().padHeadX, &hud.state().padHeadY) == 2;
    hud.padHome();
    hud.begin(W, H);
    std::stringstream steps(md);
    for (std::string step; std::getline(steps, step, ',');) {
      if (step.empty()) continue;
      const std::vector<Hud::PadTarget> all = hud.padTargets();
      bool done = true;
      if (step == "up") done = hud.padMove(0, -1);
      else if (step == "down") done = hud.padMove(0, 1);
      else if (step == "left") done = hud.padMove(-1, 0);
      else if (step == "right") done = hud.padMove(1, 0);
      else if (step == "lb" || step == "rb") done = hud.padGroup(step == "rb" ? 1 : -1);
      else if (step == "lt" || step == "rt") {
        if (hud.state().effectsFromViewer) done = hud.movePreviewSplit(step == "rt" ? 0.2f : -0.2f);
        else hud.padScroll(step == "rt" ? 300.0f : -300.0f);
      } else if (step == "scroll-up" || step == "scroll-down") {
        hud.padScroll(step == "scroll-down" ? 300.0f : -300.0f);
      } else if (step == "view") {
        hud.state().padGuideCollapsed = !hud.state().padGuideCollapsed;
      } else if (step == "framegen") {
        done = hud.padFocusFrameGeneration();
      }
      else if (step == "+" || step == "-") done = hud.padSlide(step == "+" ? 1 : -1);
      else if (step == "east") hud.state().padConfirmEast = true;
      else if (std::isdigit((unsigned char)step[0]) && (size_t)std::atoi(step.c_str()) < all.size()) {
        const Hud::PadTarget &t = all[(size_t)std::atoi(step.c_str())];
        hud.state().padHit = (int)t.hit, hud.state().padItem = t.item, hud.state().padSub = t.sub;
      }
      hud.begin(W, H);
      Hud::PadTarget t;
      const bool has = hud.padCurrent(&t);
      std::printf("  pad %s:%s hit %d row %d sub %d at %.0f,%.0f %.0fx%.0f\n", step.c_str(), done ? "" : " (did not move)", has ? (int)t.hit : -1,
                  t.item, t.sub, (double)t.x, (double)t.y, (double)t.w, (double)t.h);
    }
    hud.begin(W, H);
    if (hc && std::string(hc) == "onda") {
      /* ODYSSEYVK_HUD_CABEZA=onda: three seconds of the fake face (`headstream --fake`) through attract::Head at 60 per second, as the panel
         feeds it; ODYSSEYVK_HUD_ONDA_PNG=PREFIX leaves each frame's box of the focused cover in PREFIX000.png... and the log its corners */
      hud.animaciones(true);
      attract::Head face;
      const char *pre = std::getenv("ODYSSEYVK_HUD_ONDA_PNG");
      for (int k = 0; k < 180; k++) {
        face.follow(true, 18.0 * std::sin(k * 0.016 * 1.3), 2.5 * std::sin(k * 0.016 * 0.5), 60.0, k ? 1.0 / 60.0 : 0.0);
        hud.state().padHead = true, hud.state().padHeadX = (float)face.x, hud.state().padHeadY = (float)face.y;
        hud.relojDePrueba(200.0 + k / 60.0);
        hud.begin(W, H);
        Hud::PadTarget t;
        if (pre && hud.padCurrent(&t)) {
          const float s = hud.scale();
          const int x0 = std::max(0, (int)((t.x - 30.0f) * s)), y0 = std::max(0, (int)((t.y - 30.0f) * s));
          const int cw = std::min(W - x0, (int)((t.w + 60.0f) * s)), ch = std::min(H - y0, (int)((t.h + 60.0f) * s));
          std::vector<float> acum;
          hud.pintarCpu((float)x0, (float)y0, cw, ch, acum);
          std::vector<uint8_t> rgba((size_t)cw * (size_t)ch * 4u);
          for (size_t q = 0; q < (size_t)cw * (size_t)ch; q++) {
            const float A = acum[q * 4u + 3u];
            for (int c = 0; c < 3; c++) rgba[q * 4u + (size_t)c] = (uint8_t)std::lround(255.0f * std::max(0.0f, std::min(1.0f, A > 0.0001f ? acum[q * 4u + (size_t)c] / A : 0.0f)));
            rgba[q * 4u + 3u] = (uint8_t)std::lround(255.0f * std::max(0.0f, std::min(1.0f, A)));
          }
          char name[512];
          std::snprintf(name, sizeof name, "%s%03d.png", pre, k);
          glPngSave(name, cw, ch, rgba.data());
        }
        std::printf("  wave %3d face %+.3f %+.3f\n", k, face.x, face.y);
      }
    } else if (hc) {   /* the tilt is an animation: a second of them, at 60 per second, by the test's clock */
      hud.animaciones(true);
      for (int k = 0; k < 60; k++) hud.relojDePrueba(200.0 + k / 60.0), hud.begin(W, H);
    }
    if (hud.state().padPointer) {   /* what is under it lights up, and the ring steps aside, as in the panel */
      hud.state().pad = false;
      hud.setMouse(hud.state().padPointerX * hud.scale(), hud.state().padPointerY * hud.scale());
      hud.begin(W, H);
    }
    const std::vector<Hud::PadTarget> all = hud.padTargets();
    Hud::PadTarget cur;
    const bool has = hud.padCurrent(&cur);
    std::printf("  pad: %zu controls within reach\n", all.size());
    for (size_t i = 0; i < all.size(); i++) {
      const Hud::PadTarget &t = all[i];
      const bool here = has && t.hit == cur.hit && t.item == cur.item && t.sub == cur.sub;
      const std::string rot = t.item >= 0 && (size_t)t.item < hud.state().items.size() ? hud.state().items[(size_t)t.item].rotulo : std::string();
      std::printf("   %s%2zu hit %-3d group %-2d row %-3d sub %-4d %4.0f,%4.0f %4.0fx%-3.0f%s %s\n", here ? "*" : " ", i, (int)t.hit, t.group, t.item,
                  t.sub, (double)t.x, (double)t.y, (double)t.w, (double)t.h, t.slider ? " slider" : "", rot.c_str());
    }
  }
  /* (v1.18) ODYSSEYVK_HUD_AUTOCORRER=S: S seconds with the mouse still (ODYSSEYVK_HUD_RATON) on a scroll button of a
     drop-down by groups, at 60 frames per second, like the panel's loop; it says how far each group scrolled */
  if (const char *ac = std::getenv("ODYSSEYVK_HUD_AUTOCORRER")) {
    const int cuadros = (int)(std::atof(ac) * 60.0);
    int movidos = 0;
    for (int k = 0; k < cuadros; k++) {
      if (hud.autodesplazar(1.0f / 60.0f)) movidos++;
      hud.begin(W, H);
    }
    std::printf("  autocorrer: %d de %d cuadros movieron · grupos corridos %.0f y %.0f puntos · corriendo %s\n", movidos, cuadros,
                hud.state().despCorrida[0], hud.state().despCorrida[1], hud.autodesplazando() ? "si" : "no");
  }
  /* (v1.18) ODYSSEYVK_HUD_ANIMA="MS x,y; MS pestana N; MS rueda PUNTOS; MS pica; MS fg": the animations, frame by frame and with
     the clock by hand (60 per second). Each step lasts MS milliseconds: `x,y` takes the mouse there in that time; `pestana
     N` goes to that tab and waits; `rueda PUNTOS` scrolls the list and waits; `pica` changes what is under the mouse (a
     switch, an option, the little 2D | 3D pill) only in what is seen, without storing anything, and waits. In each frame
     only the area that changed is repainted (Hud::zonaCambiada), as the Wayland layer does, and it is compared with the
     frame painted whole: they have to come out equal. ODYSSEYVK_HUD_ANIMA_PNG=PREFIJO leaves each frame in PREFIJO000.png
     (ODYSSEYVK_HUD_ANIMA_RECORTE=x,y,ancho,alto: only that piece; ODYSSEYVK_HUD_ANIMA_CADA=N: one out of every N) */
  if (const char *an = std::getenv("ODYSSEYVK_HUD_ANIMA")) {
    hud.animaciones(!(std::getenv("ODYSSEYVK_HUD_ANIMA_SIN") != nullptr));
    double t = 100.0;
    hud.relojDePrueba(t);
    {
      /* the controller's launcher and guides were already painted above, still: one frame without them, so they come in here */
      auto &st = hud.state();
      const auto wheel = st.padLauncher;
      const auto gameGuide = st.padGameGuide;
      const bool deskHints = st.padDeskHints, keyboard = st.padKeyboard, centered = st.passiveNoticeCentered;
      const std::string notice = st.passiveNotice;
      if (wheel.visible || deskHints || keyboard || centered || gameGuide != pad::GameGuideView::Hidden) {
        st.padLauncher = {}, st.padDeskHints = st.padKeyboard = false, st.padGameGuide = pad::GameGuideView::Hidden;
        if (centered) st.passiveNotice.clear();
        hud.begin(W, H);
        st.padLauncher = wheel, st.padDeskHints = deskHints, st.padKeyboard = keyboard, st.padGameGuide = gameGuide;
        st.passiveNotice = notice;
      }
    }
    float rx = -1.0f, ry = -1.0f;
    if (const char *raton = std::getenv("ODYSSEYVK_HUD_RATON")) std::sscanf(raton, "%f,%f", &rx, &ry);
    hud.begin(W, H);
    std::vector<float> lienzo, trozo, entero;
    float zx = 0, zy = 0, zw = 0, zh = 0;
    hud.zonaCambiada(&zx, &zy, &zw, &zh);
    hud.pintarCpu(0.0f, 0.0f, W, H, lienzo);
    const char *prefijo = std::getenv("ODYSSEYVK_HUD_ANIMA_PNG");
    int rc[4] = {0, 0, W, H};
    if (const char *r = std::getenv("ODYSSEYVK_HUD_ANIMA_RECORTE")) std::sscanf(r, "%d,%d,%d,%d", &rc[0], &rc[1], &rc[2], &rc[3]);
    rc[0] = std::max(0, std::min(W - 1, rc[0])), rc[1] = std::max(0, std::min(H - 1, rc[1]));
    rc[2] = std::max(1, std::min(W - rc[0], rc[2])), rc[3] = std::max(1, std::min(H - rc[1], rc[3]));
    const int cada = std::max(1, std::getenv("ODYSSEYVK_HUD_ANIMA_CADA") ? std::atoi(std::getenv("ODYSSEYVK_HUD_ANIMA_CADA")) : 1);
    int cuadro = 0, guardados = 0, conCambio = 0, animados = 0;
    double areaSuma = 0.0, msParcial = 0.0, msEntero = 0.0;
    float peor = 0.0f;
    auto unCuadro = [&] {
      t += 1.0 / 60.0;
      hud.relojDePrueba(t);
      hud.setMouse(rx, ry);
      hud.begin(W, H);
      if (hud.animando()) animados++;
      const auto t0 = std::chrono::steady_clock::now();
      if (hud.zonaCambiada(&zx, &zy, &zw, &zh)) {
        const int x0 = (int)zx, y0 = (int)zy, w = (int)zw, h = (int)zh;
        hud.pintarCpu((float)x0, (float)y0, w, h, trozo);
        for (int fy = 0; fy < h; fy++)
          std::memcpy(&lienzo[((size_t)(y0 + fy) * (size_t)W + (size_t)x0) * 4u], &trozo[(size_t)fy * (size_t)w * 4u], (size_t)w * 4u * sizeof(float));
        conCambio++;
        areaSuma += (double)w * (double)h / ((double)W * (double)H);
      }
      const auto t1 = std::chrono::steady_clock::now();
      hud.pintarCpu(0.0f, 0.0f, W, H, entero);
      const auto t2 = std::chrono::steady_clock::now();
      msParcial += std::chrono::duration<double, std::milli>(t1 - t0).count();
      msEntero += std::chrono::duration<double, std::milli>(t2 - t1).count();
      for (size_t p = 0; p < entero.size(); p++) peor = std::max(peor, std::fabs(entero[p] - lienzo[p]));
      if (prefijo && cuadro % cada == 0) {
        std::vector<uint8_t> rgba((size_t)rc[2] * (size_t)rc[3] * 4u);
        for (int fy = 0; fy < rc[3]; fy++)
          for (int fx = 0; fx < rc[2]; fx++) {
            const float *o = &lienzo[((size_t)(rc[1] + fy) * (size_t)W + (size_t)(rc[0] + fx)) * 4u];
            uint8_t *d = &rgba[((size_t)fy * (size_t)rc[2] + (size_t)fx) * 4u];
            /* on a desktop's dark grey, to see it as it is seen */
            const float fondo[3] = {40.0f / 255.0f, 44.0f / 255.0f, 52.0f / 255.0f};
            for (int k = 0; k < 3; k++) d[k] = (uint8_t)std::lround(255.0f * std::max(0.0f, std::min(1.0f, o[k] + fondo[k] * (1.0f - o[3]))));
            d[3] = 255;
          }
        char ruta[600];
        std::snprintf(ruta, sizeof ruta, "%s%03d.png", prefijo, guardados);
        glPngSave(ruta, rc[2], rc[3], rgba.data());
        std::printf("  anima: cuadro %03d, raton en %.0f,%.0f\n", guardados++, rx, ry);   /* to draw it when putting the sample together */
      }
      cuadro++;
    };
    std::string todo = an, paso;
    std::stringstream ss(todo);
    while (std::getline(ss, paso, ';')) {
      std::stringstream sp(paso);
      double ms = 0.0;
      std::string que, arg;
      sp >> ms >> que >> arg;
      const int n = std::max(1, (int)std::lround(ms * 60.0 / 1000.0));
      float ax = rx, ay = ry, bx = rx, by = ry;
      /* the controller's: `stick x,y` takes the launcher's stick there in that time (and chooses as it does), `cierra` fades the
         launcher out, `guia` folds or unfolds the controller's guide */
      auto &wheel = hud.state().padLauncher;
      const float stickFromX = wheel.stickX, stickFromY = wheel.stickY;
      float stickToX = stickFromX, stickToY = stickFromY;
      const bool stickStep = que == "stick" && std::sscanf(arg.c_str(), "%f,%f", &stickToX, &stickToY) == 2;
      /* `mueve x,y` carries the launcher there (0..1 of its room), `flechas` puts up or takes down its arrows, `tapa x,y,r`
         takes another surface's launcher there over this one, `aviso` sends the centred notice away */
      const float posFromX = wheel.posX, posFromY = wheel.posY;
      float posToX = posFromX, posToY = posFromY;
      const bool moveStep = que == "mueve" && std::sscanf(arg.c_str(), "%f,%f", &posToX, &posToY) == 2;
      auto &area = hud.state().launcherCover;
      const auto areaFrom = area;
      auto areaTo = area;
      const bool coverStep = que == "tapa" && std::sscanf(arg.c_str(), "%f,%f,%f", &areaTo.x, &areaTo.y, &areaTo.radius) == 3;
      if (coverStep && !areaFrom.on) area = areaTo, area.on = true;
      if (que == "flechas") wheel.moveHint = !wheel.moveHint;
      /* `lanzador`: another surface's launcher opens or closes, away from everything here */
      if (que == "lanzador") area = area.on ? Hud::State::LauncherCover{} : Hud::State::LauncherCover{true, -9.0f, -9.0f, 0.1f};
      /* the on-screen keyboard: `tecla dx,dy` moves its ring, `pulsa` lights the key under it, `suelta` lets it go,
         `teclado` sends it away or brings it back */
      int keyX = 0, keyY = 0;
      if (g_hudKeyboardStep && que == "tecla" && std::sscanf(arg.c_str(), "%d,%d", &keyX, &keyY) == 2) g_hudKeyboardStep(keyX, keyY, false);
      if (g_hudKeyboardStep && que == "pulsa") g_hudKeyboardStep(0, 0, true);
      if (g_hudKeyboardStep && que == "suelta") g_hudKeyboardStep(0, 0, false);
      if (que == "teclado") hud.state().padKbClosing = !hud.state().padKbClosing;
      if (que == "aviso") hud.state().passiveNoticeLeaving = true;
      if (que == "cierra") {
        wheel.closing = true;
      } else if (que == "guia") {
        auto &st = hud.state();
        if (st.padGameGuide != pad::GameGuideView::Hidden)
          st.padGameGuide = st.padGameGuide == pad::GameGuideView::Folded ? pad::GameGuideView::Expanded : pad::GameGuideView::Folded;
        else st.padGuideCollapsed = !st.padGuideCollapsed;
      } else
      if (que == "pestana") {
        hud.state().pestana = std::atoi(arg.c_str());
        hud.state().corrida = 0.0f;
        std::vector<std::string> ids;
        prefs::llenar(hud.state(), prefs::leer(), prefs::allGames(), ids);
      } else if (que == "rueda") {
        hud.correr((float)std::atof(arg.c_str()));
      } else if (que == "pica") {
        int item = -1, sub = 0;
        float frac = 0.0f;
        if (hud.hitDetalle(rx, ry, &item, &sub, &frac) == Hud::HitPanelItem && item >= 0 && (size_t)item < hud.state().items.size()) {
          Hud::ItemPanel &it = hud.state().items[(size_t)item];
          if (it.tipo == Hud::ItemPanel::Opciones) it.elegido = sub;
          else if (it.tipo == Hud::ItemPanel::Deslizador) it.frac = frac;
          else it.valor = !it.valor;
          std::printf("  anima: pica la fila %d (%s), sub %d\n", item, it.rotulo.c_str(), sub);
        } else {
          std::printf("  anima: pica en %.0f,%.0f: ahi no hay fila\n", rx, ry);
        }
      } else if (que == "fg") {   /* (v1.69) the frame generation menu, out of the right edge or back into it */
        hud.state().menuFg = !hud.state().menuFg;
      } else if (std::sscanf(que.c_str(), "%f,%f", &bx, &by) == 2) {
        if (ax < 0.0f) ax = bx, ay = by;
      }
      for (int k = 1; k <= n; k++) {
        const float f = (float)k / (float)n;
        rx = ax + (bx - ax) * f, ry = ay + (by - ay) * f;
        if (moveStep) wheel.posX = posFromX + (posToX - posFromX) * f, wheel.posY = posFromY + (posToY - posFromY) * f;
        if (coverStep && areaFrom.on) {
          area.x = areaFrom.x + (areaTo.x - areaFrom.x) * f, area.y = areaFrom.y + (areaTo.y - areaFrom.y) * f;
          area.radius = areaTo.radius;
        }
        if (stickStep) {
          wheel.stickX = stickFromX + (stickToX - stickFromX) * f, wheel.stickY = stickFromY + (stickToY - stickFromY) * f;
          wheel.selected = wheel.aim(wheel.stickX, wheel.stickY);
        }
        unCuadro();
      }
    }
    /* and still until everything ends (two seconds at most) */
    int cola = 0;
    while (hud.animando() && cola < 120) unCuadro(), cola++;
    std::printf("  anima: %d cuadros (%d con algo en camino, %d de cola hasta parar%s) · %d repintaron, de media el %.1f %% de la ventana\n",
                cuadro, animados, cola, hud.animando() ? ": NO PARO" : "", conCambio, conCambio ? 100.0 * areaSuma / conCambio : 0.0);
    std::printf("  anima: repintar la zona %.2f ms por cuadro · el cuadro entero %.2f ms · diferencia maxima entre los dos %.5f (%s)\n",
                msParcial / std::max(1, cuadro), msEntero / std::max(1, cuadro), peor, peor < 0.004f ? "iguales" : "DISTINTOS");
    if (prefijo) std::printf("  anima: %d cuadros en %s*.png\n", guardados, prefijo);
    hud.relojDePrueba(-1.0);
  }
  /* (3.1) ODYSSEYVK_HUD_TOMA=tab:N | tile:ROW | row: the tab N, the tile of that row of the list, or the tab row's ground in the hand,
     with the mouse at ODYSSEYVK_HUD_RATON; it says what letting go there would do (pinned_tabs.h's Drop) and where it falls. And
     ODYSSEYVK_HUD_RESIZE=x,y: which of the window's edges are under that point and their cursor */
  if (const char *tk = std::getenv("ODYSSEYVK_HUD_TOMA")) {
    const std::string what = tk;
    float rx = 0.0f, ry = 0.0f;
    if (const char *raton = std::getenv("ODYSSEYVK_HUD_RATON")) std::sscanf(raton, "%f,%f", &rx, &ry);
    if (what.rfind("tab:", 0) == 0) {
      const int i = std::atoi(what.c_str() + 4);
      float tx = rx, ty = ry;   /* taken by its middle, then carried to the mouse */
      hud.tabBox(i, &tx, &ty);
      hud.setMouse(tx, ty);
      hud.begin(W, H);
      hud.grabTab(i, tx);
      hud.setMouse(rx, ry);
    } else if (what.rfind("tile:", 0) == 0) {
      hud.grabCard(std::atoi(what.c_str() + 5), rx, ry);
    } else if (what == "row") {
      hud.state().movingRow = true;
    }
    hud.begin(W, H);
    hud.begin(W, H);
    static const char *const drops[] = {"none", "reorder", "unpin", "pin", "full", "to-top", "to-bottom", "to-left", "to-right", "keep-settings"};
    const int d = hud.tabDrop();
    std::printf("  in the hand (%s): letting go would %s · falls at %d · before tab %d\n", tk, d >= 0 && d < 10 ? drops[d] : "?", hud.tabSlot(), hud.dropBefore());
  }
  if (const char *rz = std::getenv("ODYSSEYVK_HUD_RESIZE")) {
    float cx = 0.0f, cy = 0.0f;
    if (std::sscanf(rz, "%f,%f", &cx, &cy) == 2) {
      int item = -1, sub = 0;
      float fr = 0.0f;
      const Hud::Hit h = hud.hitDetalle(cx, cy, &item, &sub, &fr);
      const char *c = h == Hud::HitPanelResize ? panelwindow::cursorFor(sub) : nullptr;
      std::printf("  at %.0f,%.0f: %s\n", (double)cx, (double)cy, c ? c : "no edge");
    }
  }
  /* (v1.79) ODYSSEYVK_HUD_ARRASTRA_OPCION=K,X: the option K taken at X, with the mouse at ODYSSEYVK_HUD_RATON */
  if (const char *ao = std::getenv("ODYSSEYVK_HUD_ARRASTRA_OPCION")) {
    int k = -1;
    float x = 0.0f;
    if (std::sscanf(ao, "%d,%f", &k, &x) == 2) {
      hud.grabTile(k, x);
      hud.begin(W, H);
      std::printf("  option %d taken: it would fall in %d\n", k, hud.tileSlot());
    }
  }
  /* (v1.18) ODYSSEYVK_HUD_MOVIENDO=fila: dragging that effect by its handle, with the mouse at ODYSSEYVK_HUD_RATON; it says
     in which place it would fall (and the image carries the line) */
  if (const char *mv = std::getenv("ODYSSEYVK_HUD_MOVIENDO")) {
    hud.state().moviendoFila = std::atoi(mv);
    hud.begin(W, H);
    hud.begin(W, H);
    std::printf("  moviendo la fila %d: caeria en el puesto %d\n", hud.state().moviendoFila, hud.destinoFila());
  }
  /* (v1.18) ODYSSEYVK_HUD_CLIC=x,y;x,y...: what a click at each point would get (the type, the row with its label and the
     sub), without doing it: to see where each control falls */
  if (const char *cl = std::getenv("ODYSSEYVK_HUD_CLIC")) {
    std::string todo = cl, uno;
    std::stringstream ss(todo);
    while (std::getline(ss, uno, ';')) {
      float cx = -1.0f, cy = -1.0f;
      if (std::sscanf(uno.c_str(), "%f,%f", &cx, &cy) != 2) continue;
      int item = -1, sub = 0;
      float frac = 0.0f;
      const int h = (int)hud.hitDetalle(cx, cy, &item, &sub, &frac);
      const std::string rot = item >= 0 && (size_t)item < hud.state().items.size() ? hud.state().items[(size_t)item].rotulo : std::string("-");
      std::printf("  clic %.0f,%.0f: golpe %d · fila %d (%s) · sub %d\n", cx, cy, h, item, rot.c_str(), sub);
    }
  }
  /* (v1.61, Noa3's PR #5) ODYSSEYVK_HUD_ARRASTRA=x,y,y2: takes the bar on the right at x,y and drags it to y2, as with the mouse; it
     says how far the list scrolls. Without a compositor, to test the arithmetic */
  if (const char *ar = std::getenv("ODYSSEYVK_HUD_ARRASTRA")) {
    float ax = -1.0f, ay = -1.0f, by = -1.0f;
    if (std::sscanf(ar, "%f,%f,%f", &ax, &ay, &by) == 3) {
      int item = -1, sub = 0;
      float frac = 0.0f;
      const Hud::Hit h = hud.hitDetalle(ax, ay, &item, &sub, &frac);
      std::printf("  arrastra %.0f,%.0f -> %.0f: golpe %d", ax, ay, by, (int)h);
      if (h == Hud::HitPanelScroll) {
        hud.arrastraScroll(by, hud.agarreScroll(ay));
        std::printf(" · la lista queda en %.0f puntos", (double)hud.state().corrida);
      }
      std::printf("\n");
    }
  }
  std::printf("[interfaz] ventana %dx%d · atlas %dx%d · texto %s · %d vertices\n", W, H, hud.atlasW(), hud.atlasH(),
              hud.hasText() ? "si" : "no", hud.vertexCount());
  /* ODYSSEYVK_HUD_PNG=ruta leaves the interface painted in a file (transparent background), with the same CPU painting the
     card at the edge uses: it serves to look at it without the panel in front. */
  bool saved = true;
  if (const char *png = std::getenv("ODYSSEYVK_HUD_PNG")) {
    std::vector<float> acum;
    const auto tPinta = std::chrono::steady_clock::now();
    hud.pintarCpu(0.0f, 0.0f, W, H, acum);
    std::printf("  pintado en CPU de %dx%d: %.1f ms\n", W, H,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tPinta).count());
    std::vector<uint8_t> rgba((size_t)W * (size_t)H * 4u);
    for (size_t p = 0; p < (size_t)W * (size_t)H; p++) {
      const float A = acum[p * 4u + 3u];
      for (int c = 0; c < 3; c++)
        rgba[p * 4u + (size_t)c] =
            (uint8_t)std::lround(255.0f * std::max(0.0f, std::min(1.0f, A > 0.0001f ? acum[p * 4u + (size_t)c] / A : 0.0f)));
      rgba[p * 4u + 3u] = (uint8_t)std::lround(255.0f * std::max(0.0f, std::min(1.0f, A)));
    }
    saved = glPngSave(png, W, H, rgba.data());
    std::printf("  volcado a %s: %s\n", png, saved ? "hecho" : "NO SE PUDO");
  }
  if (!hud.state().passiveNotice.empty() || hud.state().padLauncher.visible || hud.state().padDeskHints ||
      hud.state().padGameGuide != pad::GameGuideView::Hidden) {
    float x = 0, y = 0, w = 0, h = 0;
    const bool bounds = hud.askBounds(&x, &y, &w, &h) && x >= 0.0f && y >= 0.0f && x + w <= W && y + h <= H;
    const bool passive = hud.hitDetalle(x + w * 0.5f, y + h * 0.5f, nullptr, nullptr, nullptr) == Hud::HitNone;
    const char *name = hud.state().padLauncher.visible ? "circular launcher" :
                       hud.state().padGameGuide != pad::GameGuideView::Hidden ? "game guide" :
                       hud.state().padDeskHints ? "desktop guide" : "game destination notice";
    std::printf("  %s %.0f x %.0f at %.0f,%.0f · %s\n", name,
                (double)w, (double)h, (double)x, (double)y, passive ? "click-through" : "accepts clicks");
    return bounds && passive && saved && hud.hasText() && hud.vertexCount() > 0 ? 0 : 1;
  }
  if (hud.state().panel) {
    /* the settings panel: how many mouse cells each clickable thing has, and with which marks */
    struct Cuenta { int celdas = 0, subs = 0; float fmin = 9.0f, fmax = -9.0f; };
    std::vector<Cuenta> porFila(hud.state().items.size());
    int cerrar = 0, errorCeldas = 0, pestanas[8] = {0, 0, 0, 0, 0, 0, 0, 0};   /* (v1.18) five with FG */
    for (int y = 0; y < H; y += 2)
      for (int x = 0; x < W; x += 2) {
        int item = -1, sub = 0;
        float fr = 0.0f;
        const Hud::Hit g = hud.hitDetalle((float)x, (float)y, &item, &sub, &fr);
        if (g == Hud::HitNone || g == Hud::HitPanel) continue;   /* outside the panel, or in a gap */
        if (g == Hud::HitPanelError) errorCeldas++;   /* (v1.18) «Informar de un error»; (3.1) in the title bar */
        if (g == Hud::HitPanelCerrar) cerrar++;
        else if (g == Hud::HitPanelPestana) pestanas[sub & 7]++;
        else if (g == Hud::HitPanelItem && item >= 0 && (size_t)item < porFila.size()) {
          Cuenta &c = porFila[(size_t)item];
          c.celdas++;
          c.subs |= 1 << (sub & 7);
          c.fmin = std::min(c.fmin, fr), c.fmax = std::max(c.fmax, fr);
        }
      }
    std::printf("  informar de un error: %d celdas (in the title bar)\n", errorCeldas);
    float bx = 0, by = 0, bw = 0, bh = 0;
    hud.panelBounds(&bx, &by, &bw, &bh);
    std::printf("  panel de ajustes: %.0f x %.0f px en %.0f,%.0f (escala %.2f) · aspa %d celdas · pestanas %d / %d / %d / %d / %d\n",
                (double)bw, (double)bh, (double)bx, (double)by, (double)hud.scale(), cerrar, pestanas[0], pestanas[1],
                pestanas[2], pestanas[3], pestanas[4]);
    static const char *kTipo[] = {"seccion", "interruptor", "opciones", "deslizador", "fila", "juego",
                                  "nota",    "boton",       "info",     "atajo",      "texto", "linea", "desplegable",
                                  "escena", "gamepad", "video", "tarjeta", "mosaico", "avisos", "portada"};
    for (size_t i = 0; i < porFila.size(); i++) {
      const Hud::ItemPanel &it = hud.state().items[i];
      const Cuenta &c = porFila[i];
      std::printf("    %-11s %5d celdas", kTipo[(int)it.tipo], c.celdas);
      if (it.tipo == Hud::ItemPanel::Opciones) std::printf(" · opciones vistas %d%d%d", c.subs & 1, (c.subs >> 1) & 1, (c.subs >> 2) & 1);
      if (it.tipo == Hud::ItemPanel::Deslizador && c.celdas) std::printf(" · recorrido %.2f..%.2f", (double)c.fmin, (double)c.fmax);
      if (it.tipo == Hud::ItemPanel::Fila) std::printf(" · aspa %s", (c.subs & 2) ? "si" : "no");
      std::printf("  %s\n", it.rotulo.c_str());
    }
    hud.correr(10000.0f);
    hud.begin(W, H);
    std::printf("    la rueda: la lista corre hasta %.0f puntos\n", (double)hud.state().corrida);
    return 0;
  }
  /* the list of mouse hits: nothing, switch, two sliders, (the network's button, which no longer exists and has to give
     zero), the card's tiles, its checkbox, the cross, the "?" and the pill's checkbox */
  static const char *nom[] = {"nada",                "interruptor 3D",      "deslizador profundidad",
                              "deslizador salida",   "boton red (quitado)", "tesela video dividido",
                              "tesela arriba/abajo", "tesela plana",        "tesela video normal",
                              "casilla de la tarjeta", "cerrar la tarjeta", "ayuda de la tarjeta",
                              "casilla de la pastilla", "boton video normal", "boton video dividido",
                              "boton dividido suavizado"};
  const int casos = 15;
  int cuenta[16] = {0}, px0[16] = {0}, py0[16] = {0};
  for (int y = 0; y < H; y += 2)
    for (int x = 0; x < W; x += 2) {
      int h = (int)hud.hit((float)x, (float)y);
      if (h < 0 || h > casos) continue;
      if (!cuenta[h]) {
        px0[h] = x;
        py0[h] = y;
      }
      cuenta[h]++;
    }
  for (int h = 1; h <= casos; h++)
    std::printf("  %-24s %6d celdas de raton · primer golpe (%d,%d)\n", nom[h], cuenta[h], px0[h], py0[h]);
  /* (v1.69) the frame generation menu and the strip of the right edge: where they are, how many of its options can be hit, and that
     nothing of it is hit outside its box */
  {
    float mx = 0, my = 0, mw = 0, mh = 0, sx = 0, sy = 0, sw = 0, sh = 0;
    const bool menu = hud.menuFgBounds(&mx, &my, &mw, &mh), strip = hud.fgStripBounds(&sx, &sy, &sw, &sh);
    std::set<int> options;
    long outside = 0, background = 0, onStrip = 0;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        const int h = (int)hud.hit((float)x, (float)y);
        if (hud.onFgStrip((float)x, (float)y)) onStrip++;
        if (h < (int)Hud::HitFgFondo || h > (int)Hud::HitFgOpcionFin) continue;
        if (h == (int)Hud::HitFgFondo) background++;
        else options.insert(h - (int)Hud::HitFgOpcion0);
        outside += !hud.onFgMenu((float)x, (float)y);
      }
    std::printf("  right edge: strip %s%.0f,%.0f %.0fx%.0f (%ld px) · FG menu %s%.0f,%.0f %.0fx%.0f · %zu options · background %ld px · hits outside it %ld\n",
                strip ? "" : "none ", (double)sx, (double)sy, (double)sw, (double)sh, onStrip, menu ? "" : "hidden ", (double)mx, (double)my, (double)mw,
                (double)mh, options.size(), background, outside);
  }

  /* Labels, with the real box where they are drawn. If the letters measure more than their box they go out of the frame.
     The pill: the switch measures 100 (60 are left for the word), each slider 140 (label on the left and number on the
     right) and the keys' line shrinks by itself if it does not fit. The card: 500 wide with 26 of border; each tile
     measures 217. */
  struct Medida {
    const char *texto;
    float px, caja;
  };
  const float tesela = (500.0f - 52.0f - 14.0f) * 0.5f - 16.0f;
  const Medida med[] = {{"ON", 15.0f, 60.0f},
                        {"OFF", 15.0f, 60.0f},
                        {"Profundidad  100", 12.0f, 140.0f},
                        {"Plano de apoyo  100", 12.0f, 140.0f},
                        {"Salida  -50", 12.0f, 140.0f},
                        {"Ctrl+Shift+  1 el 3D · 3/4 profundidad · 5/6 salida · F1 oculta · Esc sale", 10.5f,
                         hud.panelW() - 32.0f},
                        {"¿Qué tipo de vídeo estás viendo?", 18.0f, 500.0f - 26.0f - 92.0f},
                        {"Elige la opción correcta para la conversión 3D.", 13.5f, 448.0f},
                        {"Vídeo normal: una sola imagen; se convierte a 3D.", 12.5f, 448.0f},
                        {"Vídeo dividido: trae dos imágenes, una al lado de la otra.", 12.5f, 448.0f},
                        {"Vídeo normal", 15.0f, tesela},
                        {"Vídeo dividido", 15.0f, tesela},
                        {"una sola imagen", 11.5f, tesela},
                        {"dos imágenes lado a lado", 11.5f, tesela},
                        {"Guardar el tipo de vídeo y no volver a preguntar", 13.0f, 448.0f - 30.0f}};
  for (const Medida &m : med) {
    const float w = hud.mideTexto(m.texto, m.px);
    std::printf("  letra  %4.0fpx %6.1f px de %5.0f  %s  %s\n", (double)m.px, (double)w, (double)m.caja,
                w <= m.caja ? "cabe    " : "SE SALE ", m.texto);
  }

  /* how large the pill came out: 462 x 76 without the checkbox and some 650 with it (before v0.78 they were 824 x 134). If
     the window ends up narrow, the pill shrinks with it. */
  std::printf("  pastilla dibujada: %.0f x %.0f px en ventana de %dx%d (%s, %s)\n", (double)hud.panelW(),
              (double)hud.panelH(), W, H, o.legado ? "modo de legado" : "modo completo",
              hud.state().recordarVisible ? "con la casilla" : "sin la casilla");
  {
    float ax = 0, ay = 0, aw = 0, ah = 0;
    if (hud.askBounds(&ax, &ay, &aw, &ah))
      std::printf("  tarjeta dibujada: %.0f x %.0f px reales en %.0f,%.0f (escala %.2f)\n", (double)aw, (double)ah,
                  (double)ax, (double)ay, (double)hud.scale());
  }

  const int d0 = hud.state().depth, p0 = hud.state().popout;
  hud.dragTo(Hud::HitDepth, (float)(W - 1));
  hud.dragTo(Hud::HitPopout, (float)(W - 1));
  std::printf("  arrastre a la derecha: profundidad %d -> %d · salida %d -> %d\n", d0, hud.state().depth, p0,
              hud.state().popout);
  hud.dragTo(Hud::HitDepth, 0.0f);
  hud.dragTo(Hud::HitPopout, 0.0f);
  std::printf("  arrastre a la izquierda: profundidad %d · salida %d\n", hud.state().depth, hud.state().popout);
  const bool w0 = hud.state().weaveOn;
  hud.toggle3D();
  std::printf("  interruptor ON/OFF: tramado %s -> %s\n", w0 ? "activo" : "apagado",
              hud.state().weaveOn ? "activo" : "apagado");
  const bool o0 = hud.state().overlayOn;
  hud.toggleOverlay();   /* the Ctrl+Shift+F1 key and `ctl pill` fall in here */
  std::printf("  pastilla con Ctrl+Shift+F1: superposicion %s -> %s\n", o0 ? "visible" : "oculta",
              hud.state().overlayOn ? "visible" : "oculta");
  /* with the layer hidden a clickable corner has to be left in its usual place, otherwise whoever hid it from the video no
     longer has a way to bring it back */
  float hx = 0.0f, hy = 0.0f, hw = 0.0f, hh = 0.0f;
  const bool rincon = hud.huecoDeLaPastilla(&hx, &hy, &hw, &hh);
  std::printf("  rincon para traer la pastilla de vuelta: %.0f,%.0f %.0fx%.0f  %s\n", (double)hx, (double)hy,
              (double)hw, (double)hh, (rincon && hw >= 40.0f && hh >= 20.0f) ? "vale" : "NO VALE");
  hud.showOverlay();
  std::printf("  la pastilla vuelve con la tecla PB: %s\n", hud.state().overlayOn ? "si" : "no");
  return 0;
}

/* ---------------- diagnostics ---------------- */

static int cmdDoctor(const ViewerOpts &o, const std::string &waylandSock) {
  int problems = 0;
  std::string s;
  std::printf("== sesion ==\n");
  std::printf("  WAYLAND_DISPLAY : %s\n", getenv("WAYLAND_DISPLAY") ? getenv("WAYLAND_DISPLAY") : "(sin definir)");
  if (!getenv("WAYLAND_DISPLAY") && !waylandSock.empty()) std::printf("  (detectado: %s)\n", waylandSock.c_str());
  std::printf("  XDG_RUNTIME_DIR : %s\n", getenv("XDG_RUNTIME_DIR") ? getenv("XDG_RUNTIME_DIR") : "(sin definir)");
  std::printf("  XDG_SESSION_TYPE: %s\n", getenv("XDG_SESSION_TYPE") ? getenv("XDG_SESSION_TYPE") : "(sin definir)");
  if (!getenv("WAYLAND_DISPLAY")) { std::printf("  ! estas fuera de una sesion Wayland\n"); problems++; }

  std::printf("== lente lenticular ==\n");
  std::vector<uint8_t> chip;   /* whose board it is: for the camera's calibration, below */
  const supported::Monitor *whose = nullptr;
  std::string port = Lens::findAnyPort(&whose);
  if (port.empty()) {
    std::printf("  ! USB %s does not show up (is the monitor's USB-B cable unplugged?)\n", supported::lensIds().c_str());
    problems++;
  } else {
    if (!whose->confirmed)
      std::printf("  monitor: %s, USB %s: a candidate%s\n", whose->name, whose->lens.text().c_str(),
                  supported::usable(*whose) ? ", on trial (`probar_3d = si`)"
                                            : ", it is only looked at; `probar_3d = si` in serve.conf tries its 3D");
    std::printf("  puerto : %s  (accesible: %s)\n", port.c_str(), access(port.c_str(), R_OK | W_OK) == 0 ? "si" : "NO");
    Lens lens;
    if (!lens.open(port)) {
      std::printf("  ! %s\n", lens.lastError().c_str());
      problems++;
    } else {
      for (auto &kv : lens.info()) std::printf("  %-10s: %s\n", kv.first.c_str(), kv.second.c_str());
      std::printf("  %-10s: %s\n", "auth", lens.authenticated() ? "si" : "no");
      std::printf("  %-10s: %s\n", "estado", lens.state() ? "3D" : "2D");
      if (!lens.readFixed("SR+CHIP", 32, 1000, chip)) chip.clear();
    }
  }

  std::printf("== scaler del monitor ==\n");
  std::string dev = Scaler::findDevice();
  const supported::Monitor &monitor3d = *pantallas::monitorOf(o.output);
  if (!monitor3d.scaler) {
    std::printf("  %s: none known (a GCREADER device: %s)\n", monitor3d.name, dev.empty() ? "no" : dev.c_str());
  } else if (dev.empty()) {
    std::printf("  ! no aparece el disco SCSI vendor GCREADER\n");
    problems++;
  } else {
    std::printf("  dispositivo : %s  (accesible: %s)\n", dev.c_str(), access(dev.c_str(), R_OK | W_OK) == 0 ? "si" : "NO");
  }

  /* (v1.65) the lights under the screen: it is only read, and their not answering does not count as a problem (the 3D does not need
     them) */
  std::printf("== luces del monitor (DDC/CI) ==\n");
  {
    ddc::luces::Estado luces;
    std::string e;
    if (!ddc::luces::leerEstado(luces, &e)) {
      std::printf("  not available: %s\n", e.c_str());
    } else {
      std::printf("  bus      : %s\n", luces.bus.c_str());
      std::printf("  light    : %s\n", luces.luz ? "on" : "off");
      std::printf("  EdgeSync : %s%s\n", luces.sincronia ? "on" : "off",
                  luces.habilitado ? "" : "  (the monitor does not heed orders yet: it is enabled with the first one)");
    }
  }

  std::printf("== camara de seguimiento ==\n");
  std::vector<std::string> cams = IrCam::findDevices();
  if (cams.empty()) {
    std::printf("  ! the monitor's camera does not show up (USB %s)\n", supported::cameraIds().c_str());
    std::printf("    si antes estaba: su USB se quedo colgado (dmesg: \"device descriptor read/64,\n");
    std::printf("    error -110\") y vuelve solo apagando y encendiendo el monitor\n");
    std::string alterna;
    if (pickCameraDevice(alterna, nullptr) && !alterna.empty()) {
      std::printf("    hay otra camara (%s): el rastreo puede ir con ella por el tamano de la cara\n",
                  alterna.c_str());
      std::printf("    (approximate: the distance comes from the face's width; adjust it with --track-face)\n");
    }
    problems++;
  } else {
    for (const std::string &c : cams)
      std::printf("  %s  (accesible: %s)\n", c.c_str(), access(c.c_str(), R_OK | W_OK) == 0 ? "si" : "NO");
    std::string nota;
    Camera::keepAwake(cams.front(), &nota);
    std::printf("  energia    : %s  (%s)\n", Camera::powerState(cams.front()).c_str(), nota.c_str());
  }

  std::printf("== panel ==\n");
  if (!Panel::available()) {
    std::printf("  ! kscreen-doctor no esta instalado (kmlload/kscreen): no se puede cambiar el modo\n");
  } else {
    std::string name = Panel::resolveOutput(o.output);
    PanelState st{};
    std::string err;
    if (name.empty() || !Panel::query(name, st, &err)) {
      std::printf("  ! no se pudo leer el estado del panel\n");
      problems++;
    } else {
      std::printf("  salida        : %s\n", st.name.c_str());
      std::printf("  modo activo   : %d %s\n", st.modeIndex, st.modeRes.c_str());
      std::printf("  escala        : %g  (la trama necesita 1)\n", st.scale);
      std::printf("  rotacion      : %s  (la trama necesita normal)\n", rotW(st.rotation));
      std::printf("  HDR           : %s\n", st.hdr ? "activado (se queda asi en el 3D)" : "apagado");
      std::printf("  sincron. adap.: %s\n", st.vrr.empty() ? "(sin dato)" : st.vrr.c_str());
      int idx = Panel::pickMode(st, o.hz);
      std::printf("  modo elegido  : %s\n", idx < 0 ? "(ninguno 3840x2160)" : Panel::modeName(st, idx).c_str());
      if (st.scale != 1.0 || !Panel::isLandscape(st.rotation)) { std::printf("  ! The display is not running pixel-for-pixel. Use `spatialhub ctl panel apply`\n"); }
    }
  }

  std::printf("== datos ==\n");
  std::string a, b;
  const bool maps = findPanelMaps(o.corrDir, a, b);
  const char *dflt = maps && isDefaultCalib(a.substr(0, a.rfind('/'))) ? "  (the default one)" : "";
  std::printf("  correccion A  : %s%s\n", maps ? a.c_str() : "(not found: flat)", dflt);
  std::printf("  correccion B  : %s%s\n", maps ? b.c_str() : "(not found: flat)", dflt);
  const std::string camDir = cameraCalibDir(o.trackCalibDir);
  if (camDir.empty() && cams.empty()) {
    std::printf("  camera        : (not found)\n");
  } else if (camDir.empty()) {
    std::printf("  ! %s\n", marca::pon(idioma::tr("falta la calibración de la cámara: léela una vez con «spatialhub ctl calib»"), false).c_str());
    problems++;
  } else {
    std::printf("  camera        : %s%s\n", camDir.c_str(),
                isDefaultCalib(camDir) ? "  (the default one; `spatialhub ctl calib` reads this monitor's calibration)" : "");
    if (calibOfThisBoard(camDir, chip) == 0)
      std::printf("  ! %s\n", marca::pon(idioma::tr("esa calibración se leyó de otro monitor: léela de este con «spatialhub ctl calib»"), false).c_str());
  }
  std::printf("\n%s\n", problems ? "hay problemas: revisa las lineas con !" : "todo lo esencial esta presente");
  return problems ? 1 : 0;
}

/* ---------------- background service ---------------- */

static volatile sig_atomic_t g_stopServe = 0;
static void onServeSignal(int) { g_stopServe = 1; }

struct ServeCfg {
  std::vector<std::string> ignore;
  int esperaSeg = 40;
  std::string pantalla;           /* dónde poner la tarjeta (DP-4); vacio = reconocer solo */
  std::string hubOutput;
  std::string gameDisplayIdentity;
  bool shaderHub = true;          /* (v1.18) `shaderhub = no`: sin la pastilla de ShaderHub en las pantallas sin 3D */
  /* (3.2.7) `shaderhub_auto = si`: ShaderHub starts by itself on a screen without 3D, as before. With the default `no`,
     a full-screen app on a 2D screen stays in 2D unless it has an explicit `auto = app:<mode>`; ShaderHub never does 3D. */
  bool shaderHubAuto = false;
  std::string modelo;             /* .onnx de profundidad; vacio = la red de siempre */
  std::string nuestra;            /* la otra red (.onnx), la nativa, la del boton 2 del visor */
  std::string modeloVideo;        /* (v1.16) `modelo_video =`: la red solo para videos (vacio = la de siempre tambien) */
  std::string modo = "ask";   /* ask = preguntar; sbs/tb/flat/conv = arrancar sin preguntar */
  /* (v1.61, Noa3's PR #4) `videos_auto = si`: full screen videos (YouTube and the other browsers included) go to 3D by themselves,
     without a card, even with `modo = flat`; what is noted as flat 2D for an application rules. It is turned on and off in the
     tray icon's right click menu */
  bool videosAuto = false;
  int red = -1;               /* GPU donde vive la red que convierte video normal a 3D; -1 = `red = auto` (v1.18): la
                                 secundaria, o la que gane al medir (ver EvalTarjeta en vkview.cpp). Lo de fabrica */
  int cada = 3;               /* cada cuantos cuadros se calcula la profundidad */
  bool rastreo = false;       /* pasar --track al visor: la camara IR del monitor sigue los ojos */
  float suavizado = 0.0f;     /* 0 = el valor de fabrica del visor (0,35); menor = responde antes */
  std::string camara;         /* dispositivo concreto; vacio = elegir el mejor */
  double campo = 65.0;        /* campo horizontal de la webcam, en grados */
  double cara = 140.0;        /* ancho de cara de oreja a oreja: el numero de Samsung (tracker-ft_
                                   user.ini, FaceWidth_mm=140). Ojo: el hub pasa este valor al visor, asi que
                                   mientras estuviera en 150 la correccion del visor no llegaba a ninguna sesion. */
  std::string texto = "auto";  /* rotulos apoyados en la pantalla: si / no / auto (auto = si) */
  /* Legacy mode: the video already arrives as two views, so the weave uses the factory numbers, the converter that
     makes two views out of one stays out and the pill is the simple one (switch, 3D pop-out and screen plane). It is
     turned on and off from the General tab of the workshop or with `ctl legacy`, and is written to serve.conf for the
     next session. */
  bool legado = false;
  /* The lattice's adjustment against THIS unit's lens: they are the same numbers moved live with the keys, but here they
     stay stored and are passed to all sessions. */
  double fase = 0.0;        /* the lattice's phase shift, in cycles (left and right arrows) */
  double paso = 1.0;        /* scale of the lens's pitch (PgUp and PgDn) */
  double filtro = -1.0;     /* the filter's slope (comma and full stop); -1 = the factory one, which is 10 (Samsung's) */
  std::string calib;        /* folder with THIS panel's correction maps */
  std::string volcado;      /* if set, the viewer stores -trama / -profundidad / -origen there */
  /* Three numbers to measure without rebuilding (the viewer reads them from environment variables). They serve to tell the
     causes of a band apart: `relieve = 0` leaves the image completely FLAT, which is not achieved with Ctrl+Shift+5 because
     at 0 of "3D Salida" there are 4 px of separation between the eyes left. */
  double relieve = -1.0;    /* scale of the relief's gain; 0 = no relief at all */
  std::string saliencia;    /* si / no: choosing the support plane with the Hub's saliency (v0.65) */
  std::string cantos;       /* `viejo` = the per-eye distribution of the map from before v0.89; empty = fine edges */
  double pivote = -1.0;     /* 0..0.9: how much the screen's plane is set back from the subject (v0.66) */
  double paralaje = 999.0;  /* gain of the motion parallax, -2..2; 999 = not set (off) (v0.67) */
  double detalle = -1.0;    /* strength of the detail enhancement on the subject, 0..3; -1 = the factory one (0.4) (v0.68) */
  double mapasSeg = -1.0;   /* cap on depth maps per second, 2..60; -1 = the factory one (6) (v0.70) */
  double mapasSegJuego = -1.0;   /* (v1.30) and with the game's depth; -1 = the factory one (24) */
  std::string rastreoFino;  /* no = the tracking from before v0.74 (YuNet's eyes subtracted) */
  std::string barra2d;      /* no = in split video do not weave the rows of the player's bar in 2D (v0.81); entera = weave them as they come, without v0.90's cleaning */
  std::string actualizaciones;  /* no = do not say with the card when there is a new version on GitHub (v0.95) */
  std::string actualizarAuto;   /* si = with a new version, `spatialhub update` without asking (v0.95) */
  bool barraTareas = true;   /* the viewer in the task bar (v1.02) */
  bool videoFocus = true;    /* (v1.67) `foco_al_video = no`: at the start of a video the keyboard stays with the viewer, as before */
  bool bandeja = true;       /* the icon in the system tray (v1.03) */
  /* (v1.65) `edgesync = si|no`: EdgeSync, the lights under the screen following the picture (ddc.h). Empty = the service sends nothing to
     the monitor over DDC/CI */
  std::string edgeSync;
  double actualizacionesCada = 6.0;   /* hours between looks at GitHub (v0.99: `actualizaciones_cada`, 0.25..168) */
  std::string atajosGlobales; /* no = do not register the hub's shortcuts as the desktop's global ones (v0.75) */
  /* the experimental branch (the panel's Experimental tab): each test is passed to the viewer through the environment */
  std::string expRed;             /* the network's input: cuadrado (factory) | 518 | 770 | 1022 (16:9, long side) */
  std::string expMapa;            /* points across the map: 518 (factory) | 770 | 1022 */
  std::string expTope;            /* si = cap on the drag in the smoothing over time */
  /* (v1.13) the games with DLSS: `no` turns each thing off (the settings window, JUEGOS CON DLSS section) */
  std::string profDlss, hudPlano, fpsJuego;
  std::string depthSource;   /* (v1.45) `fuente_profundidad`: no longer used since each game remembers its own (v1.48) */
  bool full3d = false;       /* (2.0) `full3d = si`: Full 3D mode (desk_session.h) */
  std::string oemPill;       /* (v1.48) `pildora_oem = no`: without the OEM mode's pill */
  int capaTope = 0;   /* (v1.14) `capa_fps_tope`: the layer's FPS cap, 0 = no cap */
  double expAnticipacion = desk3d::kHeadLeadDefault;  /* ms of anticipation of the head; the default is shared with Full 3D, a saved 0 = off */
  /* (v1.68) the viewer's queue on the card, over a video and over a game (priority_choice.h): `prioridad_video`, `prioridad_juego` and,
     for whoever had it, `exp_prioridad` */
  std::string priorityVideo, priorityGame, oldPriority;
  std::string hdrNoMix;           /* (v1.66) `hdr_sin_mezcla = si`: with the screen in HDR, the window in HDR10 and no mix of colours after the weave */
  std::string expSinRed;          /* no | suelo | imagen: the depth without a network (performance mode) */
  /* factory values, the most perceptible to start with (Rodolfo: «ajustalo a lo que seria mas perceptible de
     inicio»): relief and parallax doubled, and 35 % of hints from the image over the floor */
  double expSinRedRelieve = 1.0;  /* x0.5..x2: the gain of the relief without a network (medium preset: x1) */
  double expSinRedTopes = 2.75;   /* x1..x4: the per-eye caps without a network (medium: x2.75) */
  double expTopesRed = 1.0;       /* x1..x4: the per-eye caps WITH the network (`exp_topes_red`; x1 = Samsung's) */
  double expSinRedMezcla = 0.35;  /* 0..1: floor <-> hints from the image */
  double expSinRedParalaje = 2.0; /* x1..x4: the head's parallax, exaggerated without a network */
  std::string escala3d;       /* 1 = set the panel to scale 1 on entering 3D, as before v0.76 */
  std::string vrrEn3d;      /* si = leave the adaptive sync on during the 3D; by default it is turned off (v1.11) */
  double hz = -1.0;         /* the panel's refresh rate in 3D; -1 = the factory one (120) (v0.71) */
  double relieveLocal = -1.0; /* the local relief's alpha; -1 = the factory one (1.0), 0 = off (v0.66) */
  double focoIir = -1.0;    /* how far the support plane moves per estimation; -1 = the factory one (0.06) */
  double temblor = -1.0;    /* pixels of shake of the displacement; -1 = the factory one (0.25) */
  double crosstalkBase = -1.0;   /* even compensation of the crosstalk, 0..0.25; -1 = the factory one (0.0129) (v0.83) */
  /* Split videos are seen SMOOTHED (one of their two images and the converter's relief) unless told otherwise here (v0.84).
     It is the only place where it is removed: `dividido_suavizado = no`, or the switch in the program's settings. (Plain
     `suavizado` was already something else: the filter of the head's tracking.) */
  bool divididoSuave = true;
  bool divididoAuto = false;   /* dividido_suavizado = auto: only while the video sticks out (v0.88) */
  double canto = -1.0;      /* width of the edge's bridge; -1 = the factory one (0.004) */
  double faseTemblor = -1.0;/* shake of the lattice's phase, in cycles; -1 = off (0) */
  double rampaX = 999.0;    /* phase ramp in x, cycles per panel pixel; 999 = not adjusted */
  double rampaY = 999.0;    /* the same in y (downwards on the screen) */
  /* Layers by depth: `fondo` how much what is behind the support plane is stretched and `frente` what pops out in front. -1
     = not adjusted (1.0 in both, as always). They move the same as the j/k and u/i keys, but left in writing to compare
     whole mornings. */
  double ganFondo = -1.0;
  double ganFrente = -1.0;
  /* push per layer, in panel points; 999 = not set (0 is valid: it is the neutral one) */
  double empFondo = 999.0;
  double empFrente = 999.0;
  /* Two planes: strength with which the depth map is squashed towards the frame's background and foregrounds. -1 = not
     adjusted (off, the usual continuous relief); from 0.0 to 1.0. It is the same that the `g` key raises and lowers, but
     left in writing. */
  double planos = -1.0;
  /* Samples between the two sheets. -1 = not adjusted (0 = the usual continuous ramp); from 0 to 3. With 1 the frame's
     centre has its own plateau instead of a gradient. */
  int muestras = -1;
  /* How long the browser has to say "Parado" to close the session (seconds). 0 turns the MPRIS watch off. It is needed
     because on leaving a YouTube video the browser's page usually stays full screen: through the window one does not notice
     the video left, and the lattice stays woven over the browser. */
  int paradoSeg = 4;
  /* When the video leaves, the browser's window does NOT stay full screen. Measured on 24/11 at 20:53: we closed the
     session because the video's window left full screen and ONE second later Firefox put it back by itself (it was not us:
     our notice of "we give it back" had only come out on starting). It is turned off with `devolver_fullscreen = no`. */
  bool devolverFull = true;
  std::map<std::string, std::string> porApp;   /* app_id -> mode, so as not to ask again */
};

static void splitList(const std::string &text, std::vector<std::string> &out) {
  std::string item;
  for (char c : text) {
    if (c == ',' || c == ' ' || c == '\t') {
      if (!item.empty()) out.push_back(strLower(strTrim(item)));
      item.clear();
    } else {
      item += c;
    }
  }
  if (!item.empty()) out.push_back(strLower(strTrim(item)));
}

/* "~" at the start of a model path, to be able to write it by hand in the configuration. */
static std::string expansionRuta(std::string r) {
  const char *h = std::getenv("HOME");
  const std::string casa = h ? h : "";
  if (!casa.empty() && (r == "~" || (r.size() > 1 && r.compare(0, 2, "~/") == 0)))
    r = casa + r.substr(1);
  return r;
}

/* ~/.config/spatialhub/serve.conf: lines of key=value (ignore=, espera=, modo=, pantalla=, modelo= button 1's network,
   nuestra= button 2's native one, rastreo= si/no, suavizado= 0,35, calib= folder of this panel's correction maps, fase=
   paso= filtro= the lattice's adjustment). */
static void loadServeCfg(ServeCfg &cfg) {
  std::string txt;
  if (!std::getenv("HOME") || !readSmallFile(rutaConfigOdyssey("serve.conf"), txt)) return;
  std::string line;
  auto eat = [&](bool last) {
    std::string l = strTrim(line);
    line.clear();
    if (l.empty() || l[0] == '#') return;
    size_t eq = l.find('=');
    if (eq == std::string::npos) return;
    std::string k = strLower(strTrim(l.substr(0, eq))), v = strTrim(l.substr(eq + 1));
    /* a comment at the end of the line («vrr_en_3d = no   # prueba») is not part of the value. Without this the value was
       «no   # prueba», which is not «no»: MEASURED 26 Nov, VRR stayed on in the 3D. */
    for (size_t h = v.find('#'); h != std::string::npos; h = v.find('#', h + 1))
      if (h > 0 && (v[h - 1] == ' ' || v[h - 1] == '\t')) {
        v = strTrim(v.substr(0, h));
        break;
      }
    if (k == "ignore") splitList(v, cfg.ignore);
    else if (k == "espera") cfg.esperaSeg = std::max(5, std::atoi(v.c_str()));
    else if (k == "red") cfg.red = strLower(v) == "auto" ? -1 : std::max(0, std::atoi(v.c_str()));
    else if (k == "cada") cfg.cada = std::max(1, std::atoi(v.c_str()));
    else if (k == "modo") cfg.modo = strLower(v);
    else if (k == "videos_auto") cfg.videosAuto = (strLower(v) == "si" || strLower(v) == "on" || v == "1");
    else if (k == "pantalla") cfg.pantalla = v;
    else if (k == "pantalla_hub") cfg.hubOutput = v;
    else if (k == "game_display_identity") cfg.gameDisplayIdentity = v;
    else if (k == "shaderhub") cfg.shaderHub = !(strLower(v) == "no" || v == "0" || strLower(v) == "off");
    else if (k == "shaderhub_auto") cfg.shaderHubAuto = (strLower(v) == "si" || strLower(v) == "on" || v == "1");
    else if (k == "modelo") cfg.modelo = expansionRuta(v);
    else if (k == "modelo_video") cfg.modeloVideo = v.empty() ? std::string() : expansionRuta(v);
    else if (k == "nuestra") cfg.nuestra = expansionRuta(v);
    else if (k == "rastreo") cfg.rastreo = (v == "si" || v == "on" || v == "1" || v == "track");
    else if (k == "camara") cfg.camara = v;
    else if (k == "texto") {
      const std::string t = strLower(v);
      cfg.texto = (t == "si" || t == "no" || t == "auto") ? t : "auto";
    }
    else if (k == "legado") {
      const std::string s = strLower(v);
      cfg.legado = (s == "si" || s == "on" || s == "1" || s == "encendido" || s == "puesto");
    }
    else if (k == "devolver_fullscreen") {
      const std::string s = strLower(v);
      cfg.devolverFull = !(s == "no" || s == "off" || s == "0" || s == "apagado");
    }
    else if (k == "campo") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      cfg.campo = (d >= 20.0 && d <= 170.0) ? d : 65.0;
    }
    else if (k == "cara") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      cfg.cara = (d >= 80.0 && d <= 260.0) ? d : 140.0;
    }
    else if (k == "suavizado") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      cfg.suavizado = (float)std::atof(numero.c_str());
    }
    else if (k == "calib") cfg.calib = expansionRuta(v);
    else if (k == "volcado") cfg.volcado = expansionRuta(v);
    else if (k == "saliencia") cfg.saliencia = v;
    else if (k == "cantos") cfg.cantos = v;
    else if (k == "rastreo_fino") cfg.rastreoFino = v;
    else if (k == "barra_2d") cfg.barra2d = v;
    else if (k == "actualizaciones") cfg.actualizaciones = v;
    else if (k == "actualizar_auto") cfg.actualizarAuto = v;
    else if (k == "barra_tareas") cfg.barraTareas = !(strLower(v) == "no" || v == "0");
    else if (k == "foco_al_video") cfg.videoFocus = !(strLower(v) == "no" || v == "0");
    else if (k == "bandeja") cfg.bandeja = !(strLower(v) == "no" || v == "0");
    else if (k == "edgesync") {
      const std::string t = strLower(v);
      cfg.edgeSync = (t == "si" || t == "on" || t == "1") ? "si" : ((t == "no" || t == "off" || t == "0") ? "no" : "");
    }
    else if (k == "actualizaciones_cada") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      cfg.actualizacionesCada = (d >= 0.25 && d <= 168.0) ? d : 6.0;
    }
    else if (k == "atajos_globales") cfg.atajosGlobales = v;
    else if (k == "exp_red") cfg.expRed = strLower(v);
    else if (k == "exp_mapa") cfg.expMapa = v;
    else if (k == "exp_tope_arrastre") cfg.expTope = strLower(v);
    else if (k == "profundidad_dlss") cfg.profDlss = strLower(v);
    else if (k == "fuente_profundidad") cfg.depthSource = strLower(v);
    else if (k == "pildora_oem") cfg.oemPill = strLower(v);
    else if (k == "full3d") cfg.full3d = strLower(v) == "si" || v == "1" || strLower(v) == "on";   /* (2.0) */
    else if (k == "hud_plano") cfg.hudPlano = strLower(v);
    else if (k == "fps_juego") cfg.fpsJuego = strLower(v);
    else if (k == "capa_fps_tope") cfg.capaTope = std::max(0, std::min(240, std::atoi(v.c_str())));
    else if (k == "exp_prioridad") cfg.oldPriority = strLower(v);
    else if (k == "prioridad_video") cfg.priorityVideo = strLower(v);
    else if (k == "prioridad_juego") cfg.priorityGame = strLower(v);
    else if (k == "hdr_sin_mezcla") cfg.hdrNoMix = strLower(v);
    else if (k == "exp_sin_red") cfg.expSinRed = strLower(v);
    else if (k == "exp_sin_red_mezcla") {
      std::string t = v;
      for (char &c : t) if (c == ',') c = '.';
      cfg.expSinRedMezcla = std::max(0.0, std::min(1.0, std::atof(t.c_str())));
    }
    else if (k == "exp_sin_red_relieve" || k == "exp_sin_red_paralaje" || k == "exp_sin_red_topes") {
      std::string t = v;
      for (char &c : t) if (c == ',') c = '.';
      const double x = std::atof(t.c_str());
      if (k == "exp_sin_red_relieve") cfg.expSinRedRelieve = std::max(0.5, std::min(2.0, x));
      else if (k == "exp_sin_red_topes") cfg.expSinRedTopes = std::max(1.0, std::min(4.0, x));
      else cfg.expSinRedParalaje = std::max(1.0, std::min(4.0, x));
    }
    else if (k == "exp_topes_red") {
      std::string t = v;
      for (char &c : t) if (c == ',') c = '.';
      cfg.expTopesRed = std::max(1.0, std::min(4.0, std::atof(t.c_str())));
    }
    else if (k == "exp_anticipacion") {
      std::string t = v;
      for (char &c : t) if (c == ',') c = '.';
      cfg.expAnticipacion = std::max(0.0, std::min(60.0, std::atof(t.c_str())));
    }
    else if (k == "escala_3d") cfg.escala3d = v;
    else if (k == "vrr_en_3d") cfg.vrrEn3d = v;
    else if (k == "hz") {
      const double d = std::atof(v.c_str());
      cfg.hz = (d >= 50.0 && d <= 250.0) ? d : -1.0;
    }
    else if (k == "pivote" || k == "relieve_local" || k == "paralaje" || k == "detalle" ||
             k == "mapas_por_segundo" || k == "mapas_por_segundo_juego") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      if (k == "pivote") cfg.pivote = (d >= 0.0 && d <= 0.9) ? d : -1.0;
      else if (k == "paralaje") cfg.paralaje = (d >= -2.0 && d <= 2.0) ? d : 999.0;
      else if (k == "detalle") cfg.detalle = (d >= 0.0 && d <= 3.0) ? d : -1.0;
      else if (k == "mapas_por_segundo") cfg.mapasSeg = (d >= 2.0 && d <= 60.0) ? d : -1.0;
      else if (k == "mapas_por_segundo_juego") cfg.mapasSegJuego = (d >= 2.0 && d <= 60.0) ? d : -1.0;
      else cfg.relieveLocal = (d >= 0.0 && d <= 3.0) ? d : -1.0;
    }
    else if (k == "foco_iir") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      cfg.focoIir = (d > 0.0 && d <= 1.0) ? d : -1.0;
    }
    else if (k == "dividido_suavizado") {
      const std::string s = strLower(v);
      cfg.divididoAuto = (s == "auto" || s == "automatico");
      cfg.divididoSuave = !(s == "no" || s == "0" || s == "off" || s == "apagado" || s == "quitado");
    }
    else if (k == "crosstalk_base") {
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      cfg.crosstalkBase = (d >= 0.0 && d <= 0.25) ? d : -1.0;
    }
    else if (k == "fase" || k == "paso" || k == "filtro" ||
             k == "relieve" || k == "temblor" || k == "canto" || k == "fase_temblor" ||
             k == "rampa_x" || k == "rampa_y" || k == "fondo" || k == "frente" ||
             k == "empuje_fondo" || k == "empuje_frente" || k == "planos" || k == "muestras" ||
             k == "video_parado") {
      /* the lattice goes out of line with half a percent, so these numbers carry decimals */
      std::string numero = v;
      for (char &c : numero)
        if (c == ',') c = '.';
      const double d = std::atof(numero.c_str());
      if (k == "fase") cfg.fase = d;
      else if (k == "paso") cfg.paso = (d > 0.5 && d < 2.0) ? d : 1.0;
      else if (k == "filtro") cfg.filtro = d;
      else if (k == "relieve") cfg.relieve = d;
      else if (k == "temblor") cfg.temblor = d;
      else if (k == "canto") cfg.canto = d;
      else if (k == "rampa_x") cfg.rampaX = (d > -0.05 && d < 0.05) ? d : 999.0;
      else if (k == "rampa_y") cfg.rampaY = (d > -0.05 && d < 0.05) ? d : 999.0;
      else if (k == "fondo") cfg.ganFondo = (d >= 0.2 && d <= 2.0) ? d : -1.0;
      else if (k == "frente") cfg.ganFrente = (d >= 0.2 && d <= 2.0) ? d : -1.0;
      /* push of each layer, in panel points (positive = out of the screen) */
      else if (k == "empuje_fondo") cfg.empFondo = (d >= -15.0 && d <= 15.0) ? d : 999.0;
      else if (k == "empuje_frente") cfg.empFrente = (d >= -15.0 && d <= 15.0) ? d : 999.0;
      /* hardness of the two planes: 0 = off, 1 = flat sheets; outside that range it is not used */
      else if (k == "planos") cfg.planos = (d >= 0.0 && d <= 1.0) ? d : -1.0;
      /* samples in between: 0 = continuous ramp, 1..3 extra levels between the sheets */
      else if (k == "muestras") cfg.muestras = (d >= 0.0 && d <= 3.0) ? (int)d : -1;
      /* seconds the browser has to say "Parado" to close the session; 0 = off */
      else if (k == "video_parado") cfg.paradoSeg = (d >= 0.0 && d <= 600.0) ? (int)d : 4;
      else cfg.faseTemblor = d;
    }
    else if (k == "auto") {
      /* auto = mpv:sbs, haruna:tb  -> those windows go straight in, without asking */
      std::vector<std::string> pares;
      splitList(v, pares);
      for (const std::string &par : pares) {
        size_t dd = par.find(':');
        if (dd == std::string::npos) continue;
        std::string app = strLower(strTrim(par.substr(0, dd))), md = strLower(strTrim(par.substr(dd + 1)));
        if (!app.empty() && (md == "sbs" || md == "tb" || md == "flat" || md == "conv" || md == "suave")) cfg.porApp[app] = md;
      }
    }
    (void)last;
  };
  for (char c : txt) {
    if (c == '\n') eat(false);
    else line += c;
  }
  eat(true);
  // Keep older app IDs excluded even when the configured ignore list overrides the defaults.
  for (const char *propia : {hubidentity::kAppId, hubidentity::kLegacyAppId, "odyssey3d"}) {
    bool puesta = false;
    for (const std::string &ig : cfg.ignore)
      if (ig == propia) puesta = true;
    if (!puesta) cfg.ignore.push_back(propia);
  }
}

static std::string selfPath() {
  char buf[4096];
  ssize_t n = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
  if (n <= 0) return hubidentity::kAppId;
  buf[n] = 0;
  return buf;
}

static bool ignoredApp(const WindowInfo &w, const std::vector<std::string> &list) {
  std::string app = strLower(w.appId), title = strLower(w.title);
  /* We set our windows' title ourselves: "OdysseyVK" since v0.57 and the long name before. Both are checked so as not to go
     blind with the old name. */
  if (hubidentity::isAppId(app) || title == hubidentity::kAppId ||
      title.find(hubidentity::kLegacyAppId) != std::string::npos || title.find("odyssey 3d") != std::string::npos)
    return true;
  for (const std::string &ig : list) {
    if (ig.empty()) continue;
    if (app == ig || app.find(ig) != std::string::npos) return true;
  }
  /* (v1.16) those that capture or record the screen never go into 3D (Rodolfo: «excluye las aplicaciones de captura de
     pantalla del 3d»): Spectacle, for instance, covers the whole screen while the area is chosen. They are fixed, apart
     from `ignore` in serve.conf. OBS goes by its whole name (plain «obs» would also catch Obsidian) */
  if (app == "obs" || app == "com.obsproject.studio") return true;
  static const char *kCaptura[] = {"spectacle", "flameshot", "ksnip", "obsproject", "org.gnome.screenshot", "gnome-screenshot",
                                   "kooha", "gpu-screen-recorder", "gpu_screen_recorder", "simplescreenrecorder", "peek",
                                   "vokoscreen", "kazam", "shutter", "satty", "swappy", "xdg-desktop-portal"};
  for (const char *c : kCaptura)
    if (app.find(c) != std::string::npos) return true;
  return false;
}

static bool appStaysIn2D(const ServeCfg &cfg, const std::string &app) {
  const auto rule = cfg.porApp.find(app);
  return rule != cfg.porApp.end() && rule->second == "flat";
}

static panelhandoff::Fd viewerPanelChannel;
static bool viewerOverGame = false;  /* Launch classification shared by priority and runtime status. */
static std::string g_modoVisor;   /* the mode of the last launched viewer (sbs, conv...), to reopen it after updating (v0.95) */
/* (v1.18) The session being launched is ShaderHub's: the game is on a screen without 3D (Rodolfo: «ya sin el modo 3d
   tambien escrube un pill hub para operar todo lo de los shaders y el framegen»). The viewer goes without a lattice,
   without touching the panel, the lens or the scaler, and without tracking: it captures the game, passes the effects over
   it and presents it with its pill */
static bool g_sesionSin3D = false;
static bool viewerUsesMainHub = false;
static bool g_full3d = false;   /* (2.0) the one being launched is Full 3D mode's */
/* Whether the last viewer launched was given the camera (--track). Full 3D mode's viewer lives for hours, so when the
   head setting changes it is relaunched instead of waiting for a next video that never comes. */
static bool g_viewerTracks = false;
static pid_t spawnViewer(const std::string &exe, const std::string &uuid, const std::string &modoPedido, int red = 0,
                        int cada = 3, const std::string &modelo = std::string(),
                        const std::string &pantalla = std::string(),
                        const std::string &alterno = std::string(), bool rastreo = false,
                        float suavizado = 0.0f, ServeCfg *pila = nullptr, bool escritorio = false,
                        const std::string &recordar = std::string(), bool recordado = false, bool video = false, bool overGame = true, bool keepPanel = false) {
  /* The legacy mode is changed from the settings window without restarting the service, and the watcher read serve.conf
     only once on starting: we look at it again right before launching the viewer, so that the mode seen as set in the
     window is the one that comes out on screen. Only this value is refreshed; the others go on with the starting ones (and
     with the command line's flags), which is what the README says: those numbers ask for restarting the service. */
  /* `detectar` (experimental branch): it starts as normal video and the viewer decides in the first seconds */
  applyDuePluginUpdates("the viewer");   /* (3.0.2) before it loads viewer.so */
  const bool detectar = modoPedido == "detectar";
  g_modoVisor = detectar ? std::string("conv") : modoPedido;
  if (pila) {
    const std::map<std::string, std::string> conf = ajuste::leerServeConf();
    if (const auto it = conf.find("legado"); it != conf.end()) {
      const std::string v = strLower(it->second);
      pila->legado = (v == "si" || v == "on" || v == "1" || v == "encendido" || v == "puesto");
    }
    /* and the same with the smoothing of split videos, which is also changed from the settings */
    if (const auto it = conf.find("dividido_suavizado"); it != conf.end()) {
      const std::string v = strLower(it->second);
      pila->divididoAuto = (v == "auto" || v == "automatico");
      pila->divididoSuave = !(v == "no" || v == "0" || v == "off" || v == "apagado" || v == "quitado");
    } else {
      pila->divididoSuave = true;
      pila->divididoAuto = false;
    }
  }
  /* The mode that is really launched. «Split» (`sbs`, and the `suave` that 0.83 stored) is ONE choice; whether it comes out
     smoothed or as it is, the program's settings say. */
  const std::string modo = detectar ? std::string("conv")
                           : (pila && (modoPedido == "sbs" || modoPedido == "suave"))
                               ? std::string(pila->divididoSuave && !pila->divididoAuto ? "suave" : "sbs")
                               : modoPedido;
  /* (v1.68) real time over a video, high over a game, unless the user changed it (priority_choice.h). It is not the same as `video`
     (that chooses the network, and goes by the window's app id): a native Linux game is a game here. The forced overlay of the desktop
     goes as over a game; (2.0) Full 3D mode's, in real time */
  const std::string wanted = !pila                    ? std::string(priority::kNormal)
                             : escritorio && g_full3d ? priority::overDesk(pila->priorityVideo, pila->priorityGame, pila->oldPriority)
                             : overGame               ? priority::overGame(pila->priorityGame, pila->oldPriority)
                                                      : priority::overVideo(pila->priorityVideo, pila->oldPriority);
  int channel[2]{-1, -1};
  if (!escritorio && !g_sesionSin3D && modo != "flat" &&
      !panelhandoff::create(channel))
    std::fprintf(stderr, "[full3d] cannot prepare the monitor handoff socket: %s\n", std::strerror(errno));
  const bool useMainHub = !overGame && (g_sesionSin3D || modo == "flat");
  panelhandoff::Fd serviceChannel(channel[0]), videoChannel(channel[1]);
  /* SIGTERM and SIGINT are held across the fork: until the exec the child still has the service's handler, which only sets
     its own copy of g_stopServe, so a SIGTERM sent right after the launch was swallowed and the viewer never left. The child
     sets them back to their default and unblocks them, so a pending one ends it before it touches anything. Measured on
     6 Dec at 10:10:18: the head tracking relaunch sent SIGTERM 0.5 ms after the fork, the viewer stayed for good, and the
     service, waiting for it to leave, no longer handed a full screen video over to its 3D mode */
  sigset_t terminating, previousMask;
  sigemptyset(&terminating);
  sigaddset(&terminating, SIGTERM);
  sigaddset(&terminating, SIGINT);
  ::sigprocmask(SIG_BLOCK, &terminating, &previousMask);
  const pid_t pid = ::fork();
  if (pid == 0) {
    std::signal(SIGTERM, SIG_DFL);
    std::signal(SIGINT, SIG_DFL);
  }
  ::sigprocmask(SIG_SETMASK, &previousMask, nullptr);
  if (pid != 0) {
    if (pid > 0) {
      /* recorded here, in the service: set after the fork it only reached the child, and Full 3D mode's viewer was
         relaunched every second and a half while head tracking was on (6 Dec, 2.7.5: it closed the debug view) */
      g_viewerTracks = rastreo && !g_sesionSin3D;
      viewerOverGame = !escritorio && overGame;
      viewerUsesMainHub = useMainHub;
      viewerPanelChannel.reset(serviceChannel.release());
    }
    return pid;
  }
  const int inherited = keepPanel ? viewerPanelChannel.release() : videoChannel.release();
  viewerPanelChannel.reset();
  serviceChannel.reset();
  if (inherited >= 0 && ::fcntl(inherited, F_SETFD, 0) == 0)
    ::setenv(panelhandoff::kChannel, std::to_string(inherited).c_str(), 1);
  else
    ::unsetenv(panelhandoff::kChannel);
  /* `escritorio = true` is the overlay FORCED over the monitor's desktop: there is no video window to capture (capturing
     the monitor's output would bite its own tail: it would weave its own lattice), so the viewer weaves its usual lattice
     pattern. It is the same path as `spatialhub test`: panel in 3D, lens, pill and tracking included, only without a video
     image behind. */
  std::vector<std::string> args =
      escritorio && g_full3d ? std::vector<std::string>{exe, "full3d"}
      : escritorio ? std::vector<std::string>{exe, "test", "--always"}
                 : std::vector<std::string>{exe, "capture3d", "--uuid", uuid};
  if (!pantalla.empty()) { args.push_back("--output"); args.push_back(pantalla); }
  if (modo == "sbs") args.push_back("--sbs");
  if (modo == "tb") args.push_back("--tb");
  if (modo == "flat") args.push_back("--2d");
  /* without a lattice (`--2d`), without touching the panel, the lens or the scaler; and with the depth network (the mode is
     `conv`: Rodolfo, «considera que solo necesita profundidad, ya no un grid 3d»): the depth is for the effects, not for
     two views */
  if (g_sesionSin3D) args.insert(args.end(), {"--2d", "--no-panel", "--no-lens", "--no-scaler"});
  if (detectar) args.push_back("--detect");
  /* the «do not ask again» checkbox inside the video: `aplicacion:modo`, and whether it is already noted */
  if (!recordar.empty()) {
    args.push_back("--remember");
    args.push_back(recordar);
    if (recordado) args.push_back("--remembered");
  }
  /* the legacy mode: the viewer puts the lattice together with the factory numbers, does not open the converter that takes
     two views out of one and paints the simple pill. Up here neither the phase, nor the pitch, nor the filter, nor the
     planes are passed on purpose: there the lattice carries the factory ones. */
  const bool legadoPuesto = pila && pila->legado;
  if (legadoPuesto) {
    args.push_back("--legacy");
    if (modo == "conv" || modo == "suave")
      std::fprintf(stderr, "[serve] modo de legado: `modo = conv` no va ahi (aqui el video ya llega en"
                           " dos vistas); se pregunta el formato al arrancar\n");
    else
      std::fprintf(stderr, "[serve] modo de legado puesto: trama de fabrica, sin conversor y pastilla sencilla\n");
  }
  if (pila && !legadoPuesto) {
    char valor[32];
    /* the lattice's fine adjustment against this unit's lens, if it is in serve.conf. In legacy mode this is not passed:
       there the lattice carries the factory numbers. */
    if (pila->fase != 0.0) {
      std::snprintf(valor, sizeof valor, "%.6f", pila->fase);
      args.push_back("--align");
      args.push_back(valor);
    }
    if (pila->paso != 1.0) {
      std::snprintf(valor, sizeof valor, "%.6f", pila->paso);
      args.push_back("--pitch");
      args.push_back(valor);
    }
    if (pila->filtro >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.3f", pila->filtro);
      args.push_back("--filter");
      args.push_back(valor);
    }
    if (pila->planos >= 0.0) {
      /* `planos = 0,6` in serve.conf: the image comes out in two sheets with their own displacement instead of the
         continuous relief; 0 leaves it as always */
      std::snprintf(valor, sizeof valor, "%.3f", pila->planos);
      args.push_back("--planes");
      args.push_back(valor);
      std::fprintf(stderr, "[serve] dos planos = %s (0 = relieve continuo, 1 = laminas planas)\n", valor);
    }
    if (pila->muestras >= 0) {
      /* `muestras = 1` in serve.conf: the centre's stretch gets its own sample, so it is seen solid instead of graded; 0 is
         the usual continuous ramp */
      const std::string vm = std::to_string(pila->muestras);
      args.push_back("--samples");
      args.push_back(vm);
      std::fprintf(stderr, "[serve] muestras intermedias = %s (0 = rampa continua)\n", vm.c_str());
    }
  }
  if (pila) {
    /* the folder of this panel's correction maps and the debug dump if they are in serve.conf: those two are not numbers of
       the lattice, so they also go in legacy mode */
    if (!pila->calib.empty()) { args.push_back("--calib-dir"); args.push_back(pila->calib); }
    /* the panel's refresh rate during the 3D: `hz = 165` in serve.conf (the viewer chooses the 4K mode closest to it
       without going over). Without the line, 120 as always. */
    if (pila->hz > 0.0) {
      char hzTxt[24];
      std::snprintf(hzTxt, sizeof hzTxt, "%.2f", pila->hz);
      args.push_back("--hz");
      args.push_back(hzTxt);
    }
    if (!pila->volcado.empty()) {
      /* `volcado = /tmp/chk` in serve.conf: the viewer stores the lattice, the depth map and the source, and does NOT
         leave: the session stays on the panel while it is being looked at. */
      args.push_back("--dump");
      args.push_back(pila->volcado);
      args.push_back("--dump-follow");
    }
  }
  if (rastreo && !g_sesionSin3D) {
    /* the monitor's IR camera follows the eyes and the lattice is recomputed; without this the lattice lives for the
       factory's nominal eye position */
    args.push_back("--track");
    if (suavizado > 0.0f) {
      char valor[32];
      std::snprintf(valor, sizeof valor, "%.3f", suavizado);
      args.push_back("--track-smoothing");
      args.push_back(valor);
    }
    if (pila) {
      if (!pila->camara.empty()) { args.push_back("--track-dev"); args.push_back(pila->camara); }
    }
    if (pila && !legadoPuesto) {
      /* with an ordinary webcam the distance comes from the face's size: the field and the face width can be adjusted from
         serve.conf without rebuilding. In legacy mode none of this is passed: there the face is measured with the two views
         of the monitor's camera, with the wide margin of reprojection error. */
      char valor[32];
      std::snprintf(valor, sizeof valor, "%.1f", pila->campo);
      args.push_back("--track-fov");
      args.push_back(valor);
      std::snprintf(valor, sizeof valor, "%.1f", pila->cara);
      args.push_back("--track-face");
      args.push_back(valor);
    }
  }
  /* tests of the service in a compositor apart: what its viewers must not touch (`--no-panel --no-lens --no-scaler`) */
  if (const char *extra = std::getenv("ODYSSEYVK_SERVE_VIEWER_ARGS")) {
    std::stringstream words(extra);
    for (std::string one; words >> one;) args.push_back(one);
  }
  if (escritorio && g_full3d) {   /* (2.0) the network of the videos inside the windows */
    if (!modelo.empty()) args.insert(args.end(), {"--model", modelo});
    args.insert(args.end(), {"--net-gpu", red < 0 ? std::string("auto") : std::to_string(red)});
  }
  /* normal video: the depth network decides how far to displace each eye */
  if (modo == "conv") args.push_back("--convert");
  /* smoothed split video (v0.83): the converter, but only with the window's left image */
  if (modo == "suave") args.push_back("--smooth");
  /* and the pill's split video button does the same as the settings */
  if (pila && !pila->divididoSuave) args.push_back("--no-smoothing");
  if (pila && pila->divididoAuto) args.push_back("--auto-smoothing");
  /* The network and its numbers also travel with split video (v0.79): from the pill it is possible to go to normal video
     live, and without this the viewer opened the other network, not serve.conf's. Passing them opens nothing: the network
     is only loaded when the converter is turned on. */
  if (modo == "conv" || modo == "suave" || ((modo == "sbs" || modo == "tb") && !legadoPuesto)) {
    /* `--model` turns the converter on by itself: with split video it has to wait off (this was missing in 0.79 and split
       video started converted as if it were normal) */
    if (modo != "conv" && modo != "suave") args.push_back("--converter-standby");
    args.push_back("--every");
    args.push_back(std::to_string(cada));
    args.push_back("--net-gpu");
    args.push_back(red < 0 ? std::string("auto") : std::to_string(red));
    if (!modelo.empty()) {
      args.push_back("--model");
      args.push_back(modelo);
    }
    if (!alterno.empty()) {   /* the other network, for the viewer's button 1 / 2 */
      args.push_back("--alt-model");
      args.push_back(alterno);
    }
    /* (v1.16) the video network, only if what is below is a video (not a game): whoever calls decides it, as they know
       which application the window is of */
    if (video && pila && !pila->modeloVideo.empty() && fileExists(pila->modeloVideo)) {
      args.push_back("--video-model");
      args.push_back(pila->modeloVideo);
    }
    if (pila && !pila->texto.empty() && pila->texto != "auto") {
      /* texto = no in serve.conf leaves the signs with the depth the network gives them; it serves to compare the
         subtitles' sliding on the panel */
      args.push_back("--text-on-panel");
      args.push_back(pila->texto == "si" ? "yes" : pila->texto);   // serve.conf keeps its own si/no
    }
  }
  std::vector<char *> av;
  for (std::string &a : args) av.push_back(const_cast<char *>(a.c_str()));
  av.push_back(nullptr);
  ::setenv("ODYSSEYVK_SERVE_VIEWER", "1", 1);
  if (useMainHub) ::setenv("ODYSSEYVK_MAIN_HUB_GUIDE", "1", 1);
  else ::unsetenv("ODYSSEYVK_MAIN_HUB_GUIDE");
  if (!escritorio && !overGame) ::setenv("ODYSSEYVK_SERVE_VIDEO", "1", 1);
  else ::unsetenv("ODYSSEYVK_SERVE_VIDEO");
  if (!escritorio && !g_sesionSin3D && !overGame && inherited >= 0 && pila && pila->full3d)
    ::setenv("ODYSSEYVK_SAME_VIEWER_RETURN", "1", 1);
  else
    ::unsetenv("ODYSSEYVK_SAME_VIEWER_RETURN");
  if (keepPanel) ::setenv("ODYSSEYVK_FULL3D_TAKE_PANEL", "1", 1);
  else ::unsetenv("ODYSSEYVK_FULL3D_TAKE_PANEL");
  ::setenv("GLFW_APPLICATION_ID", hubidentity::kAppId, 1);
  if (pila) {
    /* the measuring numbers go through the environment because the viewer already reads them that way; there is no need to
       rebuild or to launch the viewer by hand to try an A/B on the panel */
    char valor[32];
    if (pila->relieve >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->relieve);
      ::setenv("ODYSSEYVK_RELIEVE", valor, 1);
    }
    if (!pila->saliencia.empty())
      ::setenv("ODYSSEYVK_SALIENCIA", (pila->saliencia == "si" || pila->saliencia == "1") ? "1" : "0", 1);
    /* fine edges (v0.89): the default. `cantos = viejo` goes back to the earlier path, to compare */
    if (!pila->cantos.empty()) ::setenv("ODYSSEYVK_CANTOS", pila->cantos.c_str(), 1);
    /* v1.11: adaptive sync is turned OFF by default during the 3D. MEASURED 26 Nov with Cyberpunk: with VRR on, the refresh
       followed the game and the viewer waited for its free image for 15-35 ms; 25 % of the presentations were late with the
       game under 100 frames. Off: a fixed 165 Hz, 0.1 % late, and Rodolfo noticed it fluid. `vrr_en_3d = si` leaves it as
       on the desktop. */
    /* experimental branch: with the performance mode (`exp_sin_red`) VRR stays as the desktop has it; without it, whatever
       `vrr_en_3d` says (off by default). The key is not touched, so on removing the performance mode what the user had
       comes back. */
    const bool rendimientoPuesto = pila->expSinRed == "si" || pila->expSinRed == "suelo" || pila->expSinRed == "imagen";
    ::setenv("ODYSSEYVK_VRR_3D", (rendimientoPuesto || pila->vrrEn3d == "si" || pila->vrrEn3d == "1") ? "1" : "0", 1);
    if (!pila->barra2d.empty())
      ::setenv("ODYSSEYVK_BARRA_2D",
               (pila->barra2d == "no" || pila->barra2d == "0") ? "0" : (pila->barra2d == "entera" ? "entera" : "1"), 1);
    if (!pila->rastreoFino.empty())
      ::setenv("ODYSSEYVK_RASTREO_FINO", (pila->rastreoFino == "no" || pila->rastreoFino == "0") ? "0" : "1", 1);
    if (!pila->escala3d.empty())
      ::setenv("ODYSSEYVK_ESCALA_3D", (pila->escala3d == "1" || pila->escala3d == "1,0" || pila->escala3d == "1.0") ? "1" : "escritorio", 1);
    if (!pila->atajosGlobales.empty())
      ::setenv("ODYSSEYVK_ATAJOS", (pila->atajosGlobales == "no" || pila->atajosGlobales == "0") ? "0" : "1", 1);
    /* the experimental branch: what is not set is REMOVED from the environment, as the service is the same process from one
       session to the next and a test turned off in the panel has to stop arriving */
    {
      const int L = std::atoi(pila->expRed.c_str());
      if (L >= 294) {
        const int w = (L / 14) * 14, h = (int)std::lround((double)L * 9.0 / 16.0 / 14.0) * 14;
        std::snprintf(valor, sizeof valor, "%dx%d", w, h);
        ::setenv("ODYSSEYVK_RED_ENTRADA", valor, 1);
      } else {
        ::unsetenv("ODYSSEYVK_RED_ENTRADA");
      }
      const int M = std::atoi(pila->expMapa.c_str());
      if (M >= 294 && M != 518) ::setenv("ODYSSEYVK_MAPA", std::to_string((M / 14) * 14).c_str(), 1);
      else ::unsetenv("ODYSSEYVK_MAPA");
      if (pila->expTope == "si" || pila->expTope == "1") ::setenv("ODYSSEYVK_TOPE_ARRASTRE", "1", 1);
      else ::unsetenv("ODYSSEYVK_TOPE_ARRASTRE");
      /* (v1.13) the games with DLSS: what was turned off in the settings */
      auto apagado = [](const std::string &v) { return v == "no" || v == "0"; };
      /* (v1.48) neither `fuente_profundidad` nor the old `profundidad_dlss` command any more: each game remembers its own mode
         (depth_memory.h) */
      ::unsetenv("ODYSSEYVK_PROFUNDIDAD_JUEGO"), ::unsetenv("ODYSSEYVK_FUENTE_PROF");
      if (apagado(pila->oemPill)) ::setenv("ODYSSEYVK_PILDORA_OEM", "0", 1);
      else ::unsetenv("ODYSSEYVK_PILDORA_OEM");
      if (apagado(pila->hudPlano)) ::setenv("ODYSSEYVK_HUD_PLANO", "0", 1);
      else ::unsetenv("ODYSSEYVK_HUD_PLANO");
      if (apagado(pila->fpsJuego)) ::setenv("ODYSSEYVK_FPS_JUEGO", "0", 1);
      else ::unsetenv("ODYSSEYVK_FPS_JUEGO");
      if (pila->capaTope > 0) ::setenv("ODYSSEYVK_CAPA_TOPE", std::to_string(pila->capaTope).c_str(), 1);
      else ::unsetenv("ODYSSEYVK_CAPA_TOPE");
      if (pila->expSinRed == "si" || pila->expSinRed == "suelo" || pila->expSinRed == "imagen")
        ::setenv("ODYSSEYVK_SIN_RED", pila->expSinRed == "si" ? "imagen" : pila->expSinRed.c_str(), 1);
      else
        ::unsetenv("ODYSSEYVK_SIN_RED");
      if (pila->expSinRedMezcla >= 0.0) {
        std::snprintf(valor, sizeof valor, "%.2f", pila->expSinRedMezcla);
        ::setenv("ODYSSEYVK_SIN_RED_MEZCLA", valor, 1);
      } else {
        ::unsetenv("ODYSSEYVK_SIN_RED_MEZCLA");
      }
      std::snprintf(valor, sizeof valor, "%.2f", pila->expSinRedRelieve);
      ::setenv("ODYSSEYVK_SIN_RED_RELIEVE", valor, 1);
      std::snprintf(valor, sizeof valor, "%.2f", pila->expSinRedTopes);
      ::setenv("ODYSSEYVK_SIN_RED_TOPES", valor, 1);
      std::snprintf(valor, sizeof valor, "%.2f", pila->expSinRedParalaje);
      ::setenv("ODYSSEYVK_SIN_RED_PARALAJE", valor, 1);
      /* (`exp_topes_red` is no longer passed: since 1.12 the viewer computes the reach in Auto and in Manual) */
      ::unsetenv("ODYSSEYVK_TOPES_RED");
      if (wanted != priority::kNormal) ::setenv("ODYSSEYVK_PRIORIDAD", wanted.c_str(), 1);
      else ::unsetenv("ODYSSEYVK_PRIORIDAD");
      if (pila->hdrNoMix == "si" && hdreyes::here())   /* (v1.82) only for the monitors it is for */
        ::setenv("ODYSSEYVK_HDR10", "1", 1);
      else
        ::unsetenv("ODYSSEYVK_HDR10");
      if (pila->expAnticipacion > 0.0) {
        std::snprintf(valor, sizeof valor, "%.1f", pila->expAnticipacion);
        ::setenv("ODYSSEYVK_ANTICIPACION", valor, 1);
      } else {
        ::unsetenv("ODYSSEYVK_ANTICIPACION");
      }
    }
    if (pila->pivote >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->pivote);
      ::setenv("ODYSSEYVK_PIVOTE", valor, 1);
    }
    if (pila->relieveLocal >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->relieveLocal);
      ::setenv("ODYSSEYVK_RELIEVE_LOCAL", valor, 1);
    }
    if (pila->mapasSeg > 0.0) {
      std::snprintf(valor, sizeof valor, "%.2f", pila->mapasSeg);
      ::setenv("ODYSSEYVK_MAPAS_SEG", valor, 1);
    }
    if (pila->mapasSegJuego > 0.0) {   /* (v1.30) */
      std::snprintf(valor, sizeof valor, "%.2f", pila->mapasSegJuego);
      ::setenv("ODYSSEYVK_MAPAS_SEG_JUEGO", valor, 1);
    }
    if (pila->detalle >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->detalle);
      ::setenv("ODYSSEYVK_DETALLE", valor, 1);
    }
    if (pila->paralaje < 900.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->paralaje);
      ::setenv("ODYSSEYVK_PARALAJE", valor, 1);
    }
    if (pila->focoIir > 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->focoIir);
      ::setenv("ODYSSEYVK_FOCO_IIR", valor, 1);
    }
    if (pila->crosstalkBase >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.5f", pila->crosstalkBase);
      ::setenv("ODYSSEYVK_CROSSTALK_BASE", valor, 1);
    }
    if (pila->temblor >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->temblor);
      ::setenv("ODYSSEYVK_DITHER", valor, 1);
    }
    if (pila->canto > 0.0) {
      std::snprintf(valor, sizeof valor, "%.5f", pila->canto);
      ::setenv("ODYSSEYVK_CANTO", valor, 1);
    }
    if (pila->faseTemblor >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.4f", pila->faseTemblor);
      ::setenv("ODYSSEYVK_FASE_TEMBLOR", valor, 1);
    }
    /* `rampa_x` / `rampa_y`: tightens or loosens the pitch of the written grid, in cycles per panel pixel. It serves to
       match it with the real pitch of THIS panel's lens; the value measured for ours is -0.00283 (see
       tools/paso_rejilla.py). It is not the same as `paso`. */
    if (pila->rampaX < 900.0) {
      std::snprintf(valor, sizeof valor, "%.6f", pila->rampaX);
      ::setenv("ODYSSEYVK_RAMPA_X", valor, 1);
      std::fprintf(stderr, "[serve] rampa_x = %s ciclos por pixel de panel\n", valor);
    }
    if (pila->rampaY < 900.0) {
      std::snprintf(valor, sizeof valor, "%.6f", pila->rampaY);
      ::setenv("ODYSSEYVK_RAMPA_Y", valor, 1);
      std::fprintf(stderr, "[serve] rampa_y = %s ciclos por pixel de panel\n", valor);
    }
    /* `fondo` / `frente`: how much the relief is stretched on each side of the support plane (1 = as always). With `fondo =
       1,4` the background goes further back without touching the foregrounds; it is the pair the Windows program carries
       inside, in the bands of its config. */
    if (pila->ganFondo >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.3f", pila->ganFondo);
      ::setenv("ODYSSEYVK_GAN_FONDO", valor, 1);
      std::fprintf(stderr, "[serve] capa fondo = %s (1 = sin cambiar)\n", valor);
    }
    if (pila->ganFrente >= 0.0) {
      std::snprintf(valor, sizeof valor, "%.3f", pila->ganFrente);
      ::setenv("ODYSSEYVK_GAN_FRENTE", valor, 1);
      std::fprintf(stderr, "[serve] capa frente = %s (1 = sin cambiar)\n", valor);
    }
    /* `empuje_fondo` / `empuje_frente`: fixed displacement of each layer, in panel points. It is what in the Windows config
       is `far_diff_popup` in the bands and `depth_offset` in the overlaid graphics layer: taking a whole band to a given
       plane. */
    if (pila->empFondo <= 15.0) {
      std::snprintf(valor, sizeof valor, "%.3f", pila->empFondo);
      ::setenv("ODYSSEYVK_EMP_FONDO", valor, 1);
      std::fprintf(stderr, "[serve] empuje fondo = %s puntos (0 = sin cambiar)\n", valor);
    }
    if (pila->empFrente <= 15.0) {
      std::snprintf(valor, sizeof valor, "%.3f", pila->empFrente);
      ::setenv("ODYSSEYVK_EMP_FRENTE", valor, 1);
      std::fprintf(stderr, "[serve] empuje frente = %s puntos (0 = sin cambiar)\n", valor);
    }
  }
  if (pila && wanted != priority::kNormal) {
    /* (v1.64) with a priority asked for, through the one that has the permission for it (src/linux/priority.cpp). If it is not there or
       does not start, the viewer as always */
    const size_t bar = exe.rfind("/bin/");
    const std::string helper = bar == std::string::npos ? std::string() : exe.substr(0, bar) + "/lib/odysseyvk/odysseyvk-priority";
    if (!helper.empty() && ::access(helper.c_str(), X_OK) == 0) ::execv(helper.c_str(), av.data());
  }
  ::execvp(exe.c_str(), av.data());
  ::_exit(127);
}

#ifdef HAVE_WAYLAND_WM
/* Leaves the hub's card on top of any window, full-screen ones included, and leaves it in sight for a while. With --dump it
   stores the canvas exactly as it was painted, so the drawing can be checked without looking at the screen. */
/* Measures at what pace the compositor sends new frames of a window, without opening any window of ours. It serves to tell
   two different things apart: the compositor's flow being cut, versus the image freezing inside our window. */
/* An order for the compositor about a desktop window. */
static int cmdVentana(int argc, char **argv) {
  const char *act = argc > 0 ? argv[0] : "";
  std::string uuid = flag(argc, argv, "--uuid");
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  wm.settle();
  WindowInfo wi;
  std::string u = uuid;
  if (u.empty()) {
    if (!wm.fullscreenCandidate(wi, {})) {
      std::fprintf(stderr, "no hay ventana a pantalla completa (usa --uuid con `ctl windows`)\n");
      return 1;
    }
    u = wi.uuid;
  } else if (!wm.find(u, wi)) {
    std::fprintf(stderr, "no se encontró la ventana %s\n", u.c_str());
    return 1;
  }
  std::printf("ventana: %s | %s | %s uuid=%s\n", wi.appId.c_str(), wi.title.c_str(),
              WindowInfo::stateList(wi.states).c_str(), u.c_str());
  bool ok = false;
  if (!std::strcmp(act, "fullscreen")) ok = wm.setState(u, WindowInfo::Fullscreen, true, &err);
  else if (!std::strcmp(act, "normal")) ok = wm.setState(u, WindowInfo::Fullscreen, false, &err);
  else if (!std::strcmp(act, "maximize")) ok = wm.setState(u, WindowInfo::Maximized, true, &err);
  /* unminimize: it is what `ctl show-viewer` does with the viewer's window, and it serves to tie the PB key to a
     global shortcut of the desktop. */
  else if (!std::strcmp(act, "unminimize")) ok = wm.setState(u, WindowInfo::Minimized, false, &err);
  else if (!std::strcmp(act, "minimize")) ok = wm.setState(u, WindowInfo::Minimized, true, &err);
  /* above / below: the compositor has no order to "bring to the front", but it does have one to keep the window always
     above (KeepAbove). It is what prevents the viewer from coming back BEHIND the video after the window manager minimised
     it. */
  else if (!std::strcmp(act, "above")) ok = wm.setState(u, WindowInfo::KeepAbove, true, &err);
  else if (!std::strcmp(act, "below")) {
    wm.setState(u, WindowInfo::KeepAbove, false, &err);
    ok = wm.setState(u, WindowInfo::KeepBelow, true, &err);
  } else if (!std::strcmp(act, "free")) {
    wm.setState(u, WindowInfo::KeepAbove, false, &err);
    ok = wm.setState(u, WindowInfo::KeepBelow, false, &err);
  }
  /* output DP-4: giving the window back to THE Odyssey's output. KWin places it where it pleases and the lattice needs the
     panel's output pixel by pixel. */
  else if (!std::strcmp(act, "output")) {
    std::string nom = flag(argc, argv, "--output");
    if (nom.empty() && argc > 1) nom = argv[1];
    if (nom.empty()) {
      std::fprintf(stderr, "missing output name: ctl window output DP-4 [--uuid ID]\n");
      for (const std::string &p : wm.outputNames()) std::fprintf(stderr, "  salida: %s\n", p.c_str());
      return 2;
    }
    ok = wm.sendToOutput(u, nom, &err);
  }
  else if (!std::strcmp(act, "close")) ok = wm.close(u, &err);
  else {
    std::fprintf(stderr,
                 "usage: spatialhub ctl window [fullscreen|normal|maximize|minimize|unminimize|above|below|free|output"
                 " NAME|close] [--uuid ID]\n");
    return 2;
  }
  if (!ok) {
    std::fprintf(stderr, "%s\n", err.c_str());
    return 1;
  }
  wm.settle(120, 12);
  WindowInfo desp;
  if (wm.find(u, desp))
    std::printf("estado ahora: %s\n", WindowInfo::stateList(desp.states).c_str());
  else
    std::printf("la ventana ya no está\n");
  return 0;
}

/* ctl show-viewer: the viewer's window in sight again, whoever has the focus. It is the answer to the PB key when the video is
   the one in command: no key of ours reaches the viewer, but the hub can order the compositor to bring the window back. It
   can be tied to a global shortcut of the desktop (System Settings -> Keyboard shortcuts -> new action) with the command
   `spatialhub ctl show-viewer`. */
static int cmdAparece(int, char **) {
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "[aparece] %s\n", err.c_str());
    return 1;
  }
  wm.settle();
  WindowInfo nuestra{};
  bool encontrada = false;
  for (const WindowInfo &w : wm.windows()) {
    if (!hubidentity::isViewerWindow(w.appId, w.title)) continue;  /* the viewer, not the card */
    nuestra = w;
    encontrada = true;
  }
  if (!encontrada) {
    std::fprintf(stderr, "[aparece] no hay ninguna sesion del visor abierta\n");
    return 1;
  }
  if (!nuestra.minimized()) {
    std::printf("[aparece] la ventana del visor ya estaba a la vista (%s)\n",
                WindowInfo::stateList(nuestra.states).c_str());
    return 0;
  }
  if (!wm.setState(nuestra.uuid, WindowInfo::Minimized, false, &err)) {
    std::fprintf(stderr, "[aparece] %s\n", err.c_str());
    return 1;
  }
  /* KWin does not activate the window when unminimising it, so it stays behind the video: we put it on top. (This protocol
     brings no order to activate windows.) */
  wm.setState(nuestra.uuid, WindowInfo::KeepAbove, true, &err);
  /* We also give it back to ITS output and full screen: KWin places it where it pleases, and if it lands on another screen
     or its full-screen state is taken away the lattice stops being pixel by pixel and the panel comes out with loose
     pieces. */
  ServeCfg cfg;
  loadServeCfg(cfg);
  /* (2.4.1) not Full 3D mode's (the one left out of the captures): it places itself over the desktop, and at full screen KWin may give it another
     screen's size (see the service's watch) */
  if (!nuestra.fullscreen() && !(nuestra.states & WindowInfo::ExcludeFromCapture)) wm.setState(nuestra.uuid, WindowInfo::Fullscreen, true, &err);
  if (!cfg.pantalla.empty()) {
    if (!wm.sendToOutput(nuestra.uuid, cfg.pantalla, &err))
      std::fprintf(stderr, "[aparece] %s\n", err.c_str());
  }
  wm.settle(120, 12);
  WindowInfo desp;
  if (wm.find(nuestra.uuid, desp) && desp.minimized()) {
    std::fprintf(stderr, "[aparece] el compositor no quiso devolver la ventana: prueba con la barra de tareas\n");
    return 1;
  }
  std::printf("[aparece] la ventana del visor vuelve a la vista\n");
  return 0;
}

/* ctl stacking: the stacking order the compositor has, from bottom to top (or the other way round: it is checked with
   the window one knows to be in front). It is the only way to really check whether the viewer ended up above the video. */
static int cmdApilamiento(int, char **) {
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "[apilamiento] %s\n", err.c_str());
    return 1;
  }
  wm.settle();
  std::vector<std::string> orden;
  if (!wm.stackingOrder(&orden, &err)) {
    std::fprintf(stderr, "[apilamiento] %s\n", err.c_str());
    return 1;
  }
  /* Measured on this machine with KWin 6.8: the list goes from BOTTOM to TOP. With `ctl window above` the window jumps to
     the last place and with `libre` it goes back to its gap, and the desktop's background is always the first. */
  std::printf("[apilamiento] %zu ventanas, de abajo (1) hacia arriba (%zu), en el orden que manda el compositor\n",
              orden.size(), orden.size());
  for (size_t i = 0; i < orden.size(); ++i) {
    WindowInfo w{};
    const bool sab = wm.find(orden[i], w);
    std::printf("  %2zu  %-34s  %-20s  %-24s  %s\n", i + 1, orden[i].c_str(),
                sab ? w.appId.c_str() : "?", sab ? WindowInfo::stateList(w.states).c_str() : "?",
                sab ? w.title.c_str() : "?");
  }
  return 0;
}

/* ctl outputs: names and geometries of the outputs, to know where each monitor is in the compositor's global space (the
   position windows then report). */
static int cmdSalidas(int, char **) {
  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "[salidas] %s\n", err.c_str());
    return 1;
  }
  wm.settle();
  std::vector<WindowMonitor::Salida> salidas = wm.outputs();
  std::printf("[salidas] %zu salidas (posicion y tamano logicos en el espacio global)\n", salidas.size());
  for (const WindowMonitor::Salida &s : salidas)
    std::printf("  %-10s %d,%d  %dx%d  (%dx%d pixels)\n", s.name.c_str(), s.x, s.y, s.w, s.h, s.pw, s.ph);
  return 0;
}

/* (v1.55) ctl moveto CONNECTOR: the order the settings leave on clicking another monitor (handover.h). The service carries it out */
static int cmdMoveTo(int argc, char **argv) {
  if (argc < 1 || !argv[0] || argv[0][0] == '-') {
    std::fprintf(stderr, "usage: spatialhub ctl moveto OUTPUT   (list outputs with spatialhub ctl outputs)\n");
    return 2;
  }
  if (!handover::order(argv[0])) {
    std::fprintf(stderr, "[traspaso] %s: %s\n", handover::orderPath().c_str(), std::strerror(errno));
    return 1;
  }
  return 0;
}

/* (v1.57) ctl gamescope [WxH]: the size the game of each gamescope sees, and to change it (gamescope_mode.h) */
static int cmdGamescope(int argc, char **argv) {
  gsmode::Size s;
  if (argc > 0 && argv[0]) std::sscanf(argv[0], "%dx%d", &s.w, &s.h);
  int n = 0;
  std::error_code ec;
  for (const auto &e : std::filesystem::directory_iterator("/proc", ec)) {
    const long pid = std::atol(e.path().filename().c_str());
    if (pid <= 0 || !gsmode::isGamescope(pid)) continue;
    const std::string display = gsmode::displayOf(pid);
    if (display.empty()) continue;
    n++;
    const gsmode::Size before = gsmode::get(display);
    std::printf("%ld %s: %dx%d (line %dx%d%s%s)", pid, display.c_str(), before.w, before.h, gsmode::lineOfPid(pid).own.w, gsmode::lineOfPid(pid).own.h,
                gsmode::lineOfPid(pid).scaler.empty() ? "" : ", ", gsmode::lineOfPid(pid).scaler.c_str());
    if (s.valid()) std::printf(" -> %dx%d: %s", s.w, s.h, gsmode::set(display, s) ? "asked" : "it does not answer");
    std::printf("\n");
  }
  if (!n) std::printf("no gamescope\n");
  return n ? 0 : 1;
}

/* ctl video [status|pause|play|toggle] · pausing and resuming the video without removing the 3D layer. Zen, Firefox and
   Chrome publish an MPRIS player in the session, and that is the only way left while the viewer keeps the screen's keyboard
   and mouse. */
static int cmdVideo(int argc, char **argv) {
  std::string accion = "status";
  if (argc > 0 && argv[0] && argv[0][0] != '-') accion = argv[0];
  Mpris m;
  std::string err;
  if (!m.open(&err)) {
    std::fprintf(stderr, "[video] %s\n", err.c_str());
    return 1;
  }
  std::string st;
  if (accion == "status") {
    if (!m.status(&st, &err)) {
      std::fprintf(stderr, "[video] %s\n", err.c_str());
      return 1;
    }
    std::printf("[video] %s · %s\n", m.playerName().c_str(), st.c_str());
    return 0;
  }
  if (accion == "toggle") {
    if (!m.playPause(&err)) {
      std::fprintf(stderr, "[video] %s\n", err.c_str());
      return 1;
    }
    m.status(&st);
    std::printf("[video] %s · %s\n", m.playerName().c_str(), st.empty() ? "cambiado" : st.c_str());
    return 0;
  }
  if (accion == "play") {
    if (!m.status(&st, &err)) {
      std::fprintf(stderr, "[video] %s\n", err.c_str());
      return 1;
    }
    if (st == "Playing") {
      std::printf("[video] ya estaba en marcha (%s)\n", m.playerName().c_str());
      return 0;
    }
    if (!m.resumeIfNeeded(&err)) {
      std::fprintf(stderr, "[video] %s\n", err.c_str());
      return 1;
    }
    std::printf("[video] en marcha (%s)\n", m.playerName().c_str());
    return 0;
  }
  if (accion == "pause") {
    if (m.status(&st) && st != "Playing") {
      std::printf("[video] ya estaba parado (%s)\n", st.c_str());
      return 0;
    }
    if (!m.playPause(&err)) {
      std::fprintf(stderr, "[video] %s\n", err.c_str());
      return 1;
    }
    std::printf("[video] en pausa (%s)\n", m.playerName().c_str());
    return 0;
  }
  std::fprintf(stderr, "accion desconocida: %s (status|pause|play|toggle)\n", accion.c_str());
  return 2;
}

static int cmdFlujo(int argc, char **argv) {
#ifndef HAVE_CAPTURE
  (void)argc; (void)argv;
  std::fprintf(stderr, "compilado sin soporte de captura (hace falta libpipewire-0.3 y plasma-wayland-protocols)\n");
  return 1;
#else
  int secs = 12;
  if (std::string v = flag(argc, argv, "--seconds"); !v.empty()) secs = std::max(2, std::atoi(v.c_str()));
  std::string uuid;
  WindowInfo win;
  bool haveWin = false;
  if (!pickWindow(argc, argv, uuid, win, haveWin)) return 1;

  std::signal(SIGTERM, onServeSignal);
  std::signal(SIGINT, onServeSignal);

  std::string err;
  WindowCapture cap;
  std::string cls = flag(argc, argv, "--class");
  if (!cls.empty()) cap.setStreamClass(cls);
  if (!cap.start(uuid, &err)) {
    std::fprintf(stderr, "[flujo] %s\n", err.c_str());
    return 1;
  }
  std::printf("[flujo] midiendo %s | %s\n", win.appId.c_str(), win.title.c_str());
  std::fflush(stdout);

  auto reloj = [] {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
  };
  const double inicio = reloj();
  double ultimo = inicio;
  uint64_t previo = 0;
  while (!g_stopServe && reloj() - inicio < (double)secs) {
    struct pollfd pfd{cap.fd(), POLLIN, 0};
    ::poll(&pfd, 1, 100);
    cap.pump();
    double ahora = reloj();
    if (ahora - ultimo >= 1.0) {
      const uint64_t n = cap.frameCount();
      std::printf("[flujo] %5.1f s  acumulado %6llu  ultimo segundo %4llu  flujo %s\n", ahora - inicio,
                  (unsigned long long)n, (unsigned long long)(n - previo), cap.stateText().c_str());
      if (!cap.streamCreated()) std::printf("[flujo] still: %s\n", cap.describe().c_str());
      std::fflush(stdout);
      previo = n;
      ultimo = ahora;
    }
  }
  const uint64_t total = cap.frameCount();
  const double dur = reloj() - inicio;
  std::printf("[flujo] %llu fotogramas en %.1f s = %.1f fotogramas por segundo\n", (unsigned long long)total, dur,
              dur > 0 ? (double)total / dur : 0.0);
  cap.stop();
  return total > 0 ? 0 : 1;
#endif
}

/* (v1.18) `spatialhub ctl veil-test [SEGUNDOS]`: what KWin does with a confined cursor when the veil is put on top of it,
   without a game. A full-screen window that confines the cursor like a game (GLFW_CURSOR_DISABLED: Wayland's pointer
   constraints, the same XWayland asks for a Proton game); after 2 s the veil is put up alone (Overlay::ponSoloVelo, the
   pill's) and after SEGUNDOS it is removed. It says whether the window keeps the focus and whether the mouse went to the
   veil. For the question of «no puedo usar las settings mientras el juego anda» */
static int cmdVeloPrueba(int argc, char **argv) {
  const double dura = argc > 0 ? std::max(1.0, std::atof(argv[0])) : 4.0;
  if (!glfwInit()) {
    std::fprintf(stderr, "sin GLFW\n");
    return 1;
  }
  GLFWmonitor *mon = glfwGetPrimaryMonitor();
  if (const char *pista = entornoOdyssey("ODYSSEYVK_PANTALLA")) {
    int n = 0;
    GLFWmonitor **todos = glfwGetMonitors(&n);
    for (int i = 0; i < n; i++)
      if (std::strstr(glfwGetMonitorName(todos[i]), pista)) mon = todos[i];
  }
  const GLFWvidmode *vm = mon ? glfwGetVideoMode(mon) : nullptr;
  if (!vm) {
    std::fprintf(stderr, "sin monitor\n");
    glfwTerminate();
    return 1;
  }
  glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);
#ifdef GLFW_WAYLAND_APP_ID
  glfwWindowHintString(GLFW_WAYLAND_APP_ID, hubidentity::kAppId);
#endif
  GLFWwindow *w = glfwCreateWindow(vm->width, vm->height, "SpatialHub cursor veil test", mon, nullptr);
  if (!w) {
    std::fprintf(stderr, "sin ventana\n");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(w);
  static int entradas = 0, salidas = 0, focos = 0, desenfoques = 0, movimientos = 0;
  glfwSetCursorEnterCallback(w, [](GLFWwindow *, int dentro) { dentro ? ++entradas : ++salidas; });
  glfwSetWindowFocusCallback(w, [](GLFWwindow *, int f) { f ? ++focos : ++desenfoques; });
  glfwSetCursorPosCallback(w, [](GLFWwindow *, double, double) { ++movimientos; });
  glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
  Overlay velo;
  velo.setPantalla(glfwGetMonitorName(mon));
  std::string e;
  const bool hayCapa = velo.open(&e);
  std::printf("[velo-prueba] ventana en %s %dx%d · capa %s\n", glfwGetMonitorName(mon), vm->width, vm->height, hayCapa ? "si" : e.c_str());
  const double t0 = glfwGetTime();
  int fase = 0;
  auto cuenta = [&](const char *que) {
    std::printf("[velo-prueba] %-22s foco %d (ganado %d, perdido %d) · el raton entro %d, salio %d · movimientos %d · velo: %s\n", que,
                glfwGetWindowAttrib(w, GLFW_FOCUSED), focos, desenfoques, entradas, salidas, movimientos,
                velo.veloPuesto() ? (velo.ratonEnVelo() ? "puesto, con el raton" : "puesto, sin el raton") : "no");
    std::fflush(stdout);
  };
  while (!glfwWindowShouldClose(w)) {
    glfwSwapBuffers(w);
    glfwPollEvents();
    if (hayCapa) velo.waitAndDispatch(0);
    for (Overlay::Raton r; hayCapa && velo.takeRaton(r);) std::printf("[velo-prueba] the veil's mouse: %d at %.1f,%.1f\n", r.que, r.x, r.y);
    const double t = glfwGetTime() - t0;
    if (fase == 0 && t >= 2.0) {
      cuenta("antes del velo:");
      if (hayCapa && argc > 1 && !std::strcmp(argv[1], "centro")) velo.cursorToCentre();   /* (v1.59) */
      if (hayCapa) velo.ponSoloVelo();
      fase = 1;
    } else if (fase == 1 && t >= 2.6) {
      cuenta("con el velo (0,6 s):");
      fase = 2;
    } else if (fase == 2 && t >= 2.0 + dura) {
      cuenta("antes de quitarlo:");
      velo.quitarVelo();
      fase = 3;
    } else if (fase == 3 && t >= 3.0 + dura) {
      cuenta("un segundo despues:");
      break;
    }
  }
  glfwDestroyWindow(w);
  glfwTerminate();
  return 0;
}

static int cmdOverlay(int argc, char **argv) {
  int segundos = 12;
  if (std::string v = flag(argc, argv, "--seconds"); !v.empty()) segundos = std::max(1, std::atoi(v.c_str()));
  const std::string volcado = flag(argc, argv, "--dump");
  std::string titulo;   /* empty = the card's factory question */
  std::string cuerpo = "Nombre del vídeo de prueba — Navegador";
  if (std::string v = flag(argc, argv, "--title"); !v.empty()) titulo = v;
  if (std::string v = flag(argc, argv, "--body"); !v.empty()) cuerpo = v;

  std::signal(SIGTERM, onServeSignal);
  std::signal(SIGINT, onServeSignal);

  const std::string pista = flag(argc, argv, "--output");
  Overlay ov;
  if (!pista.empty()) ov.setPantalla(pista);
  std::string err;
  if (!ov.open(&err)) {
    std::fprintf(stderr, "[capa] %s\n", err.c_str());
    return 1;
  }
  std::printf("[capa] %s · escala %.2f%s\n", ov.outputName().c_str(), ov.scale(),
              ov.pantallaReconocida() ? "" : "  (no reconocido como el Odyssey)");
  for (const std::string &p : ov.pantallas()) std::printf("[capa] pantalla anunciada: %s\n", p.c_str());
  std::fflush(stdout);
  ov.showAsk(titulo, cuerpo);
  if (!ov.askVisible()) {
    std::fprintf(stderr, "[capa] el compositor no puso la tarjeta: %s\n", ov.lastError().c_str());
    return 1;
  }
  std::printf("[capa] tarjeta puesta %d s · mueve el ratón sobre los botones\n", segundos);
  std::fflush(stdout);

  auto reloj = [] {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
  };
  const double inicio = reloj();
  bool volcadoHecho = false;
  while (!g_stopServe && reloj() - inicio < (double)segundos) {
    ov.waitAndDispatch(100);
    if (ov.corrigeColocacion() && ov.hayAvisoColocacion())
      std::printf("[capa] %s\n", ov.lastError().c_str());
    if (std::string a = ov.takeAction(); !a.empty()) {
      std::printf("[capa] elegido: %s\n", a.c_str());
      std::fflush(stdout);
      if (a != "close") break;
    }
    if (!volcadoHecho && !volcado.empty() && reloj() - inicio > 1.0) {
      if (ov.dumpPng(volcado, &err))
        std::printf("[capa] lienzo guardado en %s\n", volcado.c_str());
      else
        std::fprintf(stderr, "[capa] %s\n", err.c_str());
      volcadoHecho = true;
    }
  }
  ov.hideAsk();
  return 0;
}
#endif

/* The viewer cannot see what the window manager does with its own window: that protocol only admits one client at a time
   and the hub has it. We tell it through a file in ~/.local/state/odysseyvk with the monotonic clock's time; it expires, so
   if the hub leaves the viewer draws on its own again. With "oculta" the viewer stops drawing and asking for frames, and on
   going to "visible" it hooks the capture up again, which is what removes the misplaced pieces. */
static void escribirMarcaVentana(const char *estado, double ahora) {
  std::ofstream os(rutaEstadoOdyssey("ventana"), std::ios::trunc);
  if (os) os << estado << ' ' << ahora << "\n";
}
/* (v1.18) The viewer has taken the cursor away from the game on purpose (the pill or the panel in use): it leaves it said
   in cursor-visor and refreshes its time every half second (vkview.cpp, marcaCursor). If the viewer leaves abruptly, it
   expires */
static bool visorTieneElCursor() {
  struct stat st {};
  if (::stat(rutaEstadoOdyssey("cursor-visor").c_str(), &st) != 0) return false;
  return std::time(nullptr) - st.st_mtime <= 3;
}
static void borrarMarcaVentana() {
  std::error_code ec;
  std::filesystem::remove(rutaEstadoOdyssey("ventana"), ec);
}

/* Giving the panel back to 2D if there is a snapshot left unconsumed. The viewer creates the snapshot when it sets the
   monitor to 3D mode and deletes it when restoring, so if it still exists a session left abruptly: the viewer crashed, we
   killed it, or the service stopped too soon. Without this the monitor stays in 3D mode, with the lens on and the scaler in
   3D until someone closes it by hand. */
static void devolverPanelHuerfano(const char *motivo) {
  PanelState snap{};
  std::vector<Placement> otras;
  std::string snapPath, e;
  if (!Panel::loadSnapshot(snap, &snapPath, &e, &otras)) return;
  std::printf("[serve] %s: quedaba el panel guardado en modo 3D (modo %d %s, escala %g): lo devolvemos\n",
              motivo, snap.modeIndex, snap.modeRes.c_str(), snap.scale);
  std::fflush(stdout);
  const std::string lp = Lens::findPort();
  Lens lens;
  if (!lp.empty() && lens.open(lp)) {
    if (!lens.authenticated()) lens.authenticate();
    if (lens.off()) std::printf("[lente] devuelta a 2D\n");
  }
  const std::string sd = pantallas::monitorOf(snap.name)->scaler ? Scaler::findDevice() : std::string();
  Scaler sc;
  if (!sd.empty() && sc.open(sd)) {
    if (sc.set3d(false)) std::printf("[scaler] modo 3D apagado\n");
  }
  if (Panel::restore(snap, &e, otras.empty() ? nullptr : &otras)) {
    std::printf("[panel] restaurado\n");
    for (const Placement &q : otras)
      std::printf("[panel] %s devuelta a %d,%d\n", q.name.c_str(), q.x, q.y);
  } else {
    std::fprintf(stderr, "[aviso] no se pudo restaurar el panel: %s\n", e.c_str());
  }
  std::fflush(stdout);
  std::fflush(stderr);
}

/* (v1.65) EdgeSync from the service. With `edgesync = si` in serve.conf (the settings' switch) the monitor is asked over DDC/CI for the
   lights under the screen to follow the picture; with `no` it is turned off and they go back to how they were. It is sent when the
   setting changes, when starting and some seconds after leaving the 3D; and each time it is first looked at how it is: if it is already
   as asked nothing is written. MEASURED on 28 Nov: the monitor keeps it when it is turned off and on (what it loses is the Enable) and with
   the scaler in 3D mode, so during the 3D session it is not spoken to: not when entering nor every so often, as a DDC
   conversation (half a second of bus) is not wanted in the middle of a game. It goes in a thread of its own (turning it on
   takes a second and a half) so as not to stop the loop. */
struct LucesServe {
  std::atomic<bool> ocupado{false};
  bool seco = false;                /* (2.4.1) `ctl edgesync watch --dry`: it says what it would send, without the monitor */
  std::atomic<bool> fallo{false};   /* the settings' order could not be carried out: the loop says so */
  int pedido = -1;                  /* -1 nothing; 0 off; 1 on */
  bool conAviso = false;
  double desde = 0.0;
  const char *motivo = "";
  bool arrancado = false, enSesion = false;
  void pedir(bool encender, double cuando, bool avisar, const char *porQue) {
    /* over an order of the settings that is still waiting, the new one takes away neither its notice nor its haste */
    if (pedido >= 0 && conAviso) avisar = true, cuando = std::min(cuando, desde);
    pedido = encender ? 1 : 0, desde = cuando, conAviso = avisar, motivo = porQue;
  }
  /* the setting changed (serve.conf): it is valid at once. Empty = leave the monitor as it is */
  void cambio(double now, const std::string &quiere) {
    if (!quiere.empty()) pedir(quiere == "si", now, true, "asked for in the settings");
  }
  /* once per turn of the loop: `quiere` is serve.conf's, `hijo` the viewer (> 0 = there is a 3D session) */
  void vuelta(double now, const std::string &quiere, pid_t hijo) {
    const bool sesion = hijo > 0;
    if (!arrancado) {
      arrancado = true, enSesion = sesion;
      if (quiere == "si") pedir(true, now + 6.0, false, "at the start");
    }
    if (sesion != enSesion) {
      enSesion = sesion;
      if (!sesion && quiere == "si") pedir(true, now + 4.0, false, "on leaving the 3D");
    }
    if (pedido < 0 || now < desde || ocupado.load()) return;
    /* (2.4.1) and not while a 3D session is on, unless it was asked for in the settings. The one «at the start» (6 s after the service) and
       the one «on leaving the 3D» (4 s after a video) came with Full 3D mode already on, which starts with the service and comes back 3 s
       after a video: MEASURED on 2 Dec, each DDC read with the viewer on held the Odyssey's picture 50 to 135 ms (28 of the day's 40 stalls;
       one read by hand, 7 frames of up to 49 ms), the blink of the whole screen on coming back from a video (Rodolfo: «un parpadeo
       extraño», «toda la pantalla»). And every time it was already on: the monitor keeps it. It waits for the session to end */
    if (sesion && !conAviso) return;
    const bool encender = pedido == 1, avisar = conAviso;
    const std::string por = motivo;
    pedido = -1, conAviso = false;
    ocupado.store(true);
    if (seco) {
      std::printf("[edgesync] %s: it would look at the monitor and turn it %s (dry: nothing sent)\n", por.c_str(), encender ? "on" : "off");
      std::fflush(stdout);
      ocupado.store(false);
      return;
    }
    std::thread([this, encender, avisar, por] {
      std::string err, hecho;
      ddc::luces::Estado e;
      const bool ok = ddc::luces::edgeSync(encender, &e, &err, &hecho);
      if (ok && hecho.empty())
        std::printf("[edgesync] %s: it was already %s (0xF8 = 0x%02X)\n", por.c_str(), encender ? "on" : "off", e.crudo & 0xff);
      else if (ok)
        std::printf("[edgesync] %s: %s on %s (%s; 0xF8 = 0x%02X)\n", por.c_str(), encender ? "on" : "off",
                    e.bus.c_str(), hecho.c_str(), e.crudo & 0xff);
      else
        std::printf("[edgesync] %s: could not turn it %s: %s%s%s\n", por.c_str(), encender ? "on" : "off", err.c_str(),
                    hecho.empty() ? "" : " · sent: ", hecho.c_str());
      std::fflush(stdout);
      if (!ok && avisar) fallo.store(true);
      ocupado.store(false);
    }).detach();
  }
};
static LucesServe g_luces;

/* (v1.65) `ctl edgesync watch [--seconds N] [--session A,B] [--dry]` ((2.4.1) --dry: without the monitor): EdgeSync's part of the service, alone. It reads serve.conf as the service does
   and sends the monitor the same it would send (it is the same code), without windows or cards: to test it without
   starting another service. `--session A,B` fakes a 3D session between seconds A and B. */
static int cmdEdgeSyncVigia(int argc, char **argv) {
  const std::string seg = flag(argc, argv, "--seconds"), ses = flag(argc, argv, "--session");
  for (int i = 0; i < argc; i++) if (!std::strcmp(argv[i], "--dry")) g_luces.seco = true;   /* (2.4.1) without the monitor */
  const double tope = seg.empty() ? 60.0 : std::max(1.0, std::atof(seg.c_str()));
  double sesA = -1.0, sesB = -1.0;
  if (!ses.empty() && std::sscanf(ses.c_str(), "%lf,%lf", &sesA, &sesB) != 2) sesA = sesB = -1.0;
  ServeCfg cfg;
  loadServeCfg(cfg);
  auto ahora = [] {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
  };
  auto marcaDe = [] {
    struct stat sb {};
    return ::stat(ajuste::rutaServeConf().c_str(), &sb) == 0
               ? (long long)sb.st_mtim.tv_sec * 1000000000LL + (long long)sb.st_mtim.tv_nsec + (long long)sb.st_size
               : -1LL;
  };
  long long marcaConf = marcaDe();
  const double t0 = ahora();
  std::printf("[vigia] edgesync = %s in %s; %.0f s\n", cfg.edgeSync.empty() ? "(not set)" : cfg.edgeSync.c_str(),
              ajuste::rutaServeConf().c_str(), tope);
  std::fflush(stdout);
  for (double now = t0; now - t0 < tope || g_luces.ocupado.load(); now = ahora()) {
    const double t = now - t0;
    g_luces.vuelta(now, cfg.edgeSync, (sesA >= 0.0 && t >= sesA && t < sesB) ? 1 : -1);
    if (g_luces.fallo.exchange(false)) std::printf("[vigia] (here the service says so on the desktop)\n");
    if (const long long marca = marcaDe(); marca != marcaConf) {
      marcaConf = marca;
      ServeCfg nuevo;
      loadServeCfg(nuevo);
      if (nuevo.edgeSync != cfg.edgeSync) {
        cfg.edgeSync = nuevo.edgeSync;
        std::printf("[vigia] %.1f s: serve.conf changed, edgesync = %s\n", t, cfg.edgeSync.empty() ? "(not set)" : cfg.edgeSync.c_str());
        g_luces.cambio(now, cfg.edgeSync);
      }
    }
    std::fflush(stdout);
    ::usleep(250000);
  }
  return 0;
}

/* (2.0) the service's controller (see cmdServe): read in a thread of its own; the loop says when it may listen (`listen`: the central
   button) and when the desktop is the controller's (`mouse`), and collects the central button's taps */
struct PadDesk {
  struct PlacementInput {
    float lx = 0, ly = 0, rx = 0, ry = 0;
    enum Decision { None, Apply, Cancel } decision = None;
  };
  std::atomic<bool> listen{false}, mouse{false}, stop{false};
  std::atomic<bool> wheelGuide{false};
  std::atomic<bool> video{false}, gameInput{false};
  std::atomic<bool> youtube{false};
  std::atomic<int> guide{0}, effects{0};
  std::atomic<pad::GameGuideView> gameGuide{pad::GameGuideView::Hidden};
  std::atomic<int> toggleGuide{0};
  std::atomic<bool> guideBack{false}, collapseGuide{false};
  std::atomic<bool> depthBack{false}, closeDepth{false}, depthInputAllowed{false};
  std::mutex depthMutex;
  depthdiag::Divider depthSplit;
  bool depthPointerActive = false;
  int depthWidth = 0, depthHeight = 0;
  std::string depthOutput;
  std::atomic<bool> changeWindowSize{false};
  std::atomic<bool> controlsActive{false}, controllerPointer{false};
  /* The guide and window controls still use the time of the last interaction. */
  std::atomic<double> lastPad{-1.0}, otherInputAt{-1.0};
  const int inputActivityFd = ::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  /* (2.0) the on-screen keyboard (teclado.h): `lead` from the main loop (the controller is the one in use on the desktop); the keyboard is
     there, and on the screen */
  std::atomic<bool> lead{false}, kbLinked{false}, kbShown{false}, kbText{false};
  std::mutex mediaMutex;
  WindowInfo mediaWindow;
  padguide::VideoBackRequest videoBack;
  std::atomic<unsigned> mediaRevision{0};
  std::mutex gameGuideMutex;
  std::string gameGuideWindow;
  std::atomic<unsigned> gameGuideRevision{0};
  std::atomic<bool> placingWindow{false};
  std::mutex placementMutex;
  PlacementInput placement;
  std::mutex windowControlsMutex;
  bool windowControlsPointed = false, windowGrip = false, windowClose = false;
  padframe::Control windowFocus = padframe::Control::None, windowConfirm = padframe::Control::None;
  std::thread th;
  void wakeInput() const {
    const uint64_t wake = 1;
    if (inputActivityFd >= 0) (void)::write(inputActivityFd, &wake, sizeof wake);
  }
  void windowControls(bool pointed, bool grip, bool close) {
    std::lock_guard<std::mutex> lock(windowControlsMutex);
    windowControlsPointed = pointed;
    windowGrip = grip;
    windowClose = close;
    if (!grip || (windowFocus == padframe::Control::Close && !close))
      windowFocus = windowConfirm = padframe::Control::None;
  }
  void clearWindowFocus() {
    std::lock_guard<std::mutex> lock(windowControlsMutex);
    if (windowFocus == padframe::Control::None) return;
    windowFocus = windowConfirm = padframe::Control::None;
    wakeInput();
  }
  std::pair<padframe::Control, padframe::Control> takeWindowControl() {
    std::lock_guard<std::mutex> lock(windowControlsMutex);
    return {windowFocus, std::exchange(windowConfirm, padframe::Control::None)};
  }
  bool windowControlPress(pad::Button button) {
    using padframe::Control;
    std::lock_guard<std::mutex> lock(windowControlsMutex);
    const bool direction = button == pad::Up || button == pad::Down || button == pad::Left || button == pad::Right;
    if (windowGrip && direction && (windowControlsPointed || windowFocus != Control::None)) {
      windowFocus = padframe::selectControl(windowFocus, button == pad::Right || button == pad::Down, windowClose);
    } else if (windowFocus != Control::None && (button == pad::A || button == pad::B)) {
      if (button == pad::A) windowConfirm = windowFocus;
      windowFocus = Control::None;
    } else {
      return false;
    }
    wakeInput();
    return true;
  }
  void setPlacement(bool enabled) {
    std::lock_guard<std::mutex> lock(placementMutex);
    placement = {};
    placingWindow = enabled;
  }
  PlacementInput takePlacementInput() {
    std::lock_guard<std::mutex> lock(placementMutex);
    auto input = placement;
    placement.decision = PlacementInput::None;
    return input;
  }
  depthdiag::Divider desktopDepthControls(const WindowMonitor::Salida *screen) {
    std::lock_guard<std::mutex> lock(depthMutex);
    if (!screen || screen->name != depthOutput) {
      depthSplit = {};
      depthPointerActive = false;
    }
    depthOutput = screen ? screen->name : std::string{};
    depthWidth = screen ? screen->w : 0;
    depthHeight = screen ? screen->h : 0;
    depthBack = screen != nullptr && !closeDepth;
    return depthSplit;
  }
  void desktopDepthPointer(const DesktopDepthPointer &pointer) {
    std::lock_guard<std::mutex> lock(depthMutex);
    depthPointerActive = pointer.active;
    if (pointer.position) {
      depthSplit.set(*pointer.position);
      depthSplit.hideCursor();
    }
  }
  void desktopDepthSplit(float position) {
    std::lock_guard<std::mutex> lock(depthMutex);
    if (!depthSplit.dragging && !depthPointerActive) depthSplit.set(position);
  }
  float desktopDepthSplit() {
    std::lock_guard<std::mutex> lock(depthMutex);
    return depthSplit.position;
  }
  bool setMediaWindow(WindowInfo window, const std::string &backSource = {}, pid_t viewer = -1) {
    const bool isYoutube = videoprofile::youtubeTitle(window.title);
    if (!isYoutube) window = {};
    std::lock_guard<std::mutex> lock(mediaMutex);
    if (window.uuid != mediaWindow.uuid || window.pid != mediaWindow.pid || window.title != mediaWindow.title) {
      mediaWindow = std::move(window);
      ++mediaRevision;
    }
    youtube = isYoutube;
    return videoBack.setTarget(backSource, viewer);
  }
  bool requestVideoBack() {
    std::lock_guard<std::mutex> lock(mediaMutex);
    if (!videoBack.press()) return false;
    wakeInput();
    return true;
  }
  void setGameGuideWindow(const std::string &window) {
    std::lock_guard<std::mutex> lock(gameGuideMutex);
    if (gameGuideWindow == window) return;
    gameGuideWindow = window;
    gameGuide = pad::GameGuideView::Hidden;
    ++gameGuideRevision;
  }
  void applyWindowSize(WindowMonitor &wm, const WindowInfo &window, bool desktopControls) {
    if (!changeWindowSize.exchange(false) || !desktopControls || window.uuid.empty() || window.fullscreen() ||
        (window.states & (WindowInfo::SkipTaskbar | WindowInfo::SkipSwitcher)) ||
        hubidentity::isAppId(window.appId) || window.appId == "org.kde.plasmashell") return;
    wm.setState(window.uuid, WindowInfo::Maximized, !(window.states & WindowInfo::Maximized));
  }
  void start() {
    if (!th.joinable()) th = std::thread([this] { run(); });
  }
  ~PadDesk() {
    stop = true;
    if (th.joinable()) th.join();
    if (inputActivityFd >= 0) ::close(inputActivityFd);
  }
  void drainActivity() const {
    uint64_t count;
    if (inputActivityFd >= 0) (void)::read(inputActivityFd, &count, sizeof count);
  }
  static const char *keyName(pad::Button b) {
    switch (b) {
      case pad::A: return "a";
      case pad::B: return "b";
      case pad::X: return "x";
      case pad::Y: return "y";
      case pad::LB: return "lb";
      case pad::RB: return "rb";
      case pad::Menu: return "menu";
      case pad::View: return "view";
      case pad::Up: return "up";
      case pad::Down: return "down";
      case pad::Left: return "left";
      case pad::Right: return "right";
      default: return nullptr;
    }
  }
  void run() {
    std::unique_ptr<Gamepads> pads;
    VirtualInput vin;
    deskmouse::Driver drive;
    deskmouse::MediaTriggers mediaTriggers;
    Mpris mediaPlayer;
    unsigned lastMediaRevision = 0;
    bool wasVideo = false;
    pad::GuideTap tap;
    pad::GameGuide gameHelp;
    unsigned lastGameGuideRevision = 0;
    std::string gameGuideMarker;
    const auto resetGameHelp = [&] {
      if (gameHelp.view() == pad::GameGuideView::Expanded) padguide::remember(gameGuideMarker, true);
      gameHelp.reset();
      gameGuide = pad::GameGuideView::Hidden;
    };
    KeyboardLink kb;
    IdleWatch activity;
    bool activityTried = false, activityOk = false, watchingActivity = false;
    bool mouseWas = false, noDevice = false, guideDown = false, placementWas = false, releasePlacement = false;
    bool fieldClick = false;
    std::array<bool, pad::kButtons> handled{};
    /* another program has the controller (the hub's panel, the viewer's hub): nothing comes here, and the mouse must not go on with the
       last tilt it saw. Looked at when nothing came for a moment; it ends with the next thing that comes (and all is read again) */
    bool elsewhere = false;
    double lookedElsewhere = 0.0;
    pad::Button heldVolume = pad::LB;
    double nextVolume = -1.0;
    auto volume = [&](pad::Button button) { vin.tap(button == pad::RB ? KEY_VOLUMEUP : KEY_VOLUMEDOWN); };
    /* ⊙ + Y over a game: the controller is the keyboard's (taken from the game) until it hides and nothing is held */
    bool kbGame = false, guideGrab = false, depthGrab = false, depthReady = false;
    double kbAsked = -1.0;
    padprofiles::Profiles gamepadProfiles;
    double readGamepadProfilesAt = -1.0;
    auto clock = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
    deskmouse::PointerOwner pointer;
    auto updatePointer = [&](bool enabled, bool used, bool emitted) {
      constexpr int quiet = deskmouse::PointerOwner::quietMs;
      const double now = clock();
      if (used) lastPad = now;
      pointer.afterController(enabled, used, emitted, now);
      if (pointer.controller() && !activityTried) {
        activityTried = true;
        activityOk = activity.open(nullptr, true);
      }
      if (!activityOk && pointer.controller() && now - lastPad.load() >= 45.0)
        pointer.afterController(false, false, false, now);
      if (activityOk && pointer.controller() != watchingActivity) {
        watchingActivity = pointer.controller();
        activity.watch(watchingActivity ? std::vector<int>{0, quiet} : std::vector<int>{});
      }
      if (watchingActivity) {
        activity.step(0);
        if (pointer.handOff(now, activity.takeResumed(0), activity.takeResumed(quiet), activity.idle(quiet))) {
          otherInputAt = now;
          clearWindowFocus();
        }
      }
      if (controllerPointer != pointer.controller()) {
        controllerPointer = pointer.controller();
        wakeInput();
      }
    };
    double last = clock();
    while (!stop) {
      if (!listen) {
        tap = {};
        guideDown = false;
        updatePointer(false, false, false);
        if (pads) pads.reset(), vin.close(), mouseWas = false, kbGame = false;
        resetGameHelp();
        elsewhere = false;
        if (depthReady) {
          std::lock_guard<std::mutex> lock(depthMutex);
          depthSplit.hideCursor();
          wakeInput();
        }
        guideGrab = depthGrab = depthReady = false;
        placementWas = releasePlacement = false;
        nextVolume = -1.0;
        mediaTriggers.reset();
        controlsActive = false;
        kbText = false;
        handled.fill(false);
        fieldClick = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        last = clock();
        continue;
      }
      if (!pads) {
        pads = std::make_unique<Gamepads>();
        pads->leftStickArrows(false);
      }
      const double now = clock(), dt = std::min(0.05, now - last);
      last = now;
      kb.step(now);
      kbLinked = kb.linked(), kbShown = kb.shown();
      kbText = kb.shown() && kb.field();
      if (now >= readGamepadProfilesAt) {
        gamepadProfiles = padprofiles::load();
        readGamepadProfilesAt = now + 1.0;
      }
      pads->setBindings(mouse && !gameInput && !kb.shown() && !kbGame ?
          gamepadProfiles[video ? padprofiles::Video : padprofiles::Desktop] : pad::Bindings());
      std::vector<pad::Event> evs;
      const bool input = pads->poll(now, evs);
      if (placingWindow && !placementWas && mouse && !gameInput && elsewhere) {
        pads->settle();
        elsewhere = false;
        evs.clear();
      }
      const bool returning = input && elsewhere;
      if (returning) {
        pads->settle();
        elsewhere = false;
        std::printf("[mando] the controller is back: the desktop's mouse again\n");
        std::fflush(stdout);
      } else if (!input && !elsewhere && !kbGame && now - lookedElsewhere >= 0.05) {
        lookedElsewhere = now;
        if (pads->takenElsewhere()) {
          elsewhere = true;
          tap = {};
          guideDown = false;
          vin.releaseAll();
          std::printf("[mando] another program has the controller: the desktop's mouse rests\n");
          std::fflush(stdout);
        }
      }
      const bool m = mouse && pads->count() > 0 && !elsewhere;
      kb.lead(m && lead);
      if (!m && mouseWas) {
        vin.releaseAll();
        fieldClick = false;
        drive = {};
        std::printf("[mando] the desktop's mouse rests (a game or a window at full screen has the controller)\n");
        std::fflush(stdout);
      }
      if (m && !vin.isOpen() && !noDevice) {
        std::string err;
        if (vin.open(&err)) std::printf("[mando] desktop controls: left stick for the pointer, right stick for scrolling\n");
        else noDevice = true, std::printf("[mando] no mouse with the controller (%s)\n", err.c_str());
        std::fflush(stdout);
      }
      mouseWas = m;
      const bool mouseOn = m && vin.isOpen();
      controlsActive = mouseOn;
      bool padUsed = false, emitted = false;
      const bool keyboardOwnsInput = kb.shown() || kbGame;
      const bool shortcutsOn = mouseOn && !keyboardOwnsInput && !gameInput;
      const bool placing = placingWindow && shortcutsOn;
      if (placing != placementWas) {
        vin.releaseAll();
        emitted = true;
        drive = {};
        mediaTriggers.reset();
        nextVolume = -1.0;
        releasePlacement = !placing;
        placementWas = placing;
        if (placing) {
          padUsed = true;
          pads->grab(true);
          pads->settle();
          evs.clear();
        }
      }
      if (releasePlacement && pads->idle()) {
        releasePlacement = false;
        if (!kbGame && !guideGrab) pads->grab(false);
      }
      const bool videoOn = video;
      const bool canOpenGameHub = gameInput && !keyboardOwnsInput && !elsewhere;
      const bool acceptGuide = wheelGuide && !returning && !elsewhere && pads->count() > 0;
      if (!acceptGuide) tap = {};
      if (gameGuideRevision != lastGameGuideRevision) {
        resetGameHelp();
        std::lock_guard<std::mutex> lock(gameGuideMutex);
        lastGameGuideRevision = gameGuideRevision;
        gameGuideMarker = padguide::marker(padguide::Mode::Game, gameGuideWindow);
      }
      if (!canOpenGameHub || pads->count() == 0) resetGameHelp();
      if (guideGrab && gameHelp.view() != pad::GameGuideView::Expanded && pads->idle()) {
        guideGrab = false;
        if (!kbGame && !placing && !releasePlacement) pads->grab(false);
      }
      if (!shortcutsOn) nextVolume = -1.0;
      if (kbGame && !kb.shown() && (!kb.linked() || now - kbAsked > 1.5) && pads->idle()) {
        kbGame = false;
        if (!guideGrab && !placing && !releasePlacement) pads->grab(false);
        std::printf("[teclado] the controller goes back to the game\n");
        std::fflush(stdout);
      }
      const bool depthAllowed = depthInputAllowed && !keyboardOwnsInput && !gameInput &&
                                !placing && !releasePlacement && !guideGrab && !elsewhere;
      const bool depthActive = depthAllowed && depthBack && pads->count() > 0;
      if (depthActive && !depthGrab) {
        depthGrab = true;
        pads->grab(true);
        vin.releaseAll();
        emitted = true;
        drive = {};
        fieldClick = false;
        tap = {};
        guideDown = false;
        nextVolume = -1.0;
        mediaTriggers.reset();
        evs.clear();
      }
      if (!depthActive && depthGrab && (!depthAllowed || pads->idle())) {
        depthGrab = false;
        if (!keyboardOwnsInput && !placing && !releasePlacement && !guideGrab) pads->grab(false);
        pads->settle();
        evs.clear();
      }
      if ((!depthActive || !pads->ownsGrab()) && depthReady) {
        depthReady = false;
        std::lock_guard<std::mutex> lock(depthMutex);
        depthSplit.hideCursor();
        wakeInput();
      }
      if (depthGrab) {
        if (depthActive && pads->ownsGrab()) {
          if (!depthReady) {
            depthReady = true;
            pads->settle();
            evs.clear();
          }
          float lx = 0, ly = 0, lt = 0, rt = 0;
          pads->leftStick(&lx, &ly);
          pads->triggers(&lt, &rt);
          std::lock_guard<std::mutex> lock(depthMutex);
          const auto before = depthSplit;
          for (const auto &event : evs) {
            if (event.button == pad::B && event.kind == pad::Event::Press) {
              closeDepth = true;
              depthBack = false;
              wakeInput();
              break;
            }
            if (!depthPointerActive && event.button == pad::A && event.kind != pad::Event::Repeat)
              depthSplit.hold(event.kind == pad::Event::Press, depthWidth);
          }
          if (depthBack && !depthPointerActive) depthSplit.step(lx, ly, lt, rt, (float)dt, depthWidth, depthHeight);
          if (depthSplit != before) {
            padUsed = true;
            wakeInput();
          }
        }
        updatePointer(mouseOn, padUsed, emitted);
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
        continue;
      }
      for (const pad::Event &e : evs) {
        if (e.button == pad::Guide) guideDown = e.kind != pad::Event::Release;
        if (acceptGuide && tap.step(e)) {
          clearWindowFocus();
          resetGameHelp();
          guide++;
          wakeInput();
          if (kb.shown()) kb.hide();   /* the hub comes: the keyboard goes */
          continue;
        }
        if (e.button == pad::Effects) {
          if (e.kind == pad::Event::Release) {
            clearWindowFocus();
            effects++;
            if (kb.shown()) kb.hide();
          }
          continue;
        }
        const bool down = e.kind != pad::Event::Release, press = e.kind == pad::Event::Press;
        if (!press && handled[e.button]) {
          if (!down) handled[e.button] = false;
          continue;
        }
        if (placing) {
          padUsed = true;
          if (press && (e.button == pad::A || e.button == pad::B)) {
            std::lock_guard<std::mutex> lock(placementMutex);
            if (placingWindow)
              placement.decision = e.button == pad::A ? PlacementInput::Apply : PlacementInput::Cancel;
          }
          continue;
        }
        if (releasePlacement) continue;
        /* ⊙ + Y: the keyboard anywhere; over a game, with the controller taken from it while it is up */
        if (guideDown && press && e.button == pad::Y && kb.linked()) {
          if (!mouseOn && !kbGame) {
            pads->grab(true);
            kbGame = true;
            std::printf("[teclado] ⊙ + Y over a game: the keyboard has the controller\n");
            std::fflush(stdout);
          }
          kbAsked = now;
          kb.show();
          padUsed = true;
          continue;
        }
        if (kb.shown() || kbGame) {
          /* the keyboard is up: the buttons are its own (what the mouse had pressed before it came is let go all the same) */
          if (const char *n = keyName(e.button)) kb.pad(n, press ? 'p' : down ? 'r' : 'x');
          if (!down && e.button == pad::A) vin.button(BTN_LEFT, false);
          if (!down && e.button == pad::B) vin.button(BTN_RIGHT, false);
          padUsed = true;
          continue;
        }
        if (canOpenGameHub) {
          if (gameHelp.step(e, now)) {
            gameGuide = gameHelp.view();
            padguide::remember(gameGuideMarker, gameHelp.view() == pad::GameGuideView::Folded);
            if (gameHelp.view() == pad::GameGuideView::Expanded) {
              guideGrab = true;
              pads->grab(true);
            }
          }
          continue;
        }
        // The video viewer keeps its grab through the closing release. A new Back press
        // can be the first input the service sees after the viewer gives up that grab.
        if (!elsewhere && press && e.button == pad::View && requestVideoBack()) continue;
        if (!mouseOn) continue;
        padUsed = true;
        if (press && e.button == pad::B && guideBack.exchange(false)) {
          collapseGuide = true;
          handled[e.button] = true;
          wakeInput();
          continue;
        }
        if (press && windowControlPress(e.button)) {
          handled[e.button] = true;
          continue;
        }
        switch (e.button) {
          case pad::A:
            if (press) {
              {
                std::lock_guard<std::mutex> lock(windowControlsMutex);
                fieldClick = !windowControlsPointed;
              }
              if (fieldClick) kb.fieldPress();
            }
            vin.button(BTN_LEFT, down);
            if (!down && std::exchange(fieldClick, false)) kb.fieldClick();
            break;
          case pad::B: vin.button(BTN_RIGHT, down); break;
          case pad::Up: if (down) vin.tap(KEY_UP); break;
          case pad::Down: if (down) vin.tap(KEY_DOWN); break;
          case pad::Left: if (down) vin.tap(KEY_LEFT); break;
          case pad::Right: if (down) vin.tap(KEY_RIGHT); break;
          case pad::Menu:
            if (press && videoOn) vin.tap(KEY_ENTER);
            else if (press) changeWindowSize = true;
            break;
          case pad::View:
            if (press) {
              ++toggleGuide;
              wakeInput();
            }
            break;
          case pad::Y: if (press && kb.linked()) kb.pad("y", 'p'); break;   /* the keyboard */
          case pad::LB:
          case pad::RB:
            if (press) {
              heldVolume = e.button;
              nextVolume = now + 0.40;
              volume(heldVolume);
            } else if (!down && e.button == heldVolume) {
              nextVolume = -1.0;
            }
            break;
          default: break;
        }
      }
      if (nextVolume >= 0.0 && now >= nextVolume) {
        volume(heldVolume);
        nextVolume = now + 0.25;
        emitted = true;
      }
      if (placing) {
        PlacementInput sticks;
        pads->leftStick(&sticks.lx, &sticks.ly);
        pads->rightStick(&sticks.rx, &sticks.ry);
        if (std::max({std::fabs(sticks.lx), std::fabs(sticks.ly), std::fabs(sticks.rx), std::fabs(sticks.ry)}) > deskmouse::kDead)
          padUsed = true;
        std::lock_guard<std::mutex> lock(placementMutex);
        if (placingWindow) {
          sticks.decision = placement.decision;
          placement = sticks;
        }
      } else if (mouseOn && !releasePlacement) {
        float lx = 0.0f, ly = 0.0f, rx = 0.0f, ry = 0.0f, lt = 0.0f, rt = 0.0f;
        pads->leftStick(&lx, &ly);
        pads->rightStick(&rx, &ry);
        if (std::max(std::fabs(lx), std::fabs(ly)) > deskmouse::kDead) clearWindowFocus();
        const unsigned revision = mediaRevision;
        const bool seek = youtube;
        if (revision != lastMediaRevision || videoOn != wasVideo) mediaTriggers.reset();
        lastMediaRevision = revision;
        wasVideo = videoOn;
        if (shortcutsOn) {
          pads->triggers(&lt, &rt);
          if (seek || !videoOn) {
            const int direction = mediaTriggers.step(lt, rt, now, seek);
            lt = rt = 0.0f;
            if (direction && seek) {
              WindowInfo window;
              {
                std::lock_guard<std::mutex> lock(mediaMutex);
                if (mediaRevision == revision) window = mediaWindow;
              }
              if (mediaPlayer.seekVideo(window.pid, window.title, int64_t(direction) * 5000000)) padUsed = true;
            } else if (direction) {
              vin.tap(direction < 0 ? KEY_PREVIOUSSONG : KEY_NEXTSONG);
              padUsed = true;
            }
          }
        } else {
          mediaTriggers.reset();
        }
        int dx = 0, dy = 0, wheel = 0, horizontal = 0;
        drive.step(lx, ly, rx, ry, lt, rt, dt, &dx, &dy, &wheel, &horizontal);
        vin.move(dx, dy);
        vin.wheel(wheel);
        vin.hwheel(horizontal);
        if (dx || dy || wheel || horizontal) padUsed = true;
      } else {
        mediaTriggers.reset();
      }
      updatePointer(mouseOn, padUsed, emitted);
      std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    if (kbGame && pads) pads->grab(false);
    vin.close();
  }
};

/* (2.0) the settings panels the service opened (the tray, its shortcut, the controller's central button): collected once closed. They
   stayed as <defunct> under the service (seen on 1 Dec: three from the central button, at 21:46 and 21:48) */
static std::vector<pid_t> g_panelsOpened;
static int reapPanels(pid_t watched) {
  int result = -1;
  for (size_t k = 0; k < g_panelsOpened.size();) {
    const pid_t pid = g_panelsOpened[k];
    int status = 0;
    const pid_t exited = ::waitpid(pid, &status, WNOHANG);
    if (exited == 0 || (exited < 0 && errno == EINTR)) {
      ++k;
      continue;
    }
    if (pid == watched) result = exited == pid && WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    g_panelsOpened.erase(g_panelsOpened.begin() + (long)k);
  }
  return result;
}

static bool isGameApp(const std::string &appId) {
  const std::string a = strLower(appId);
  return a.rfind("steam_app_", 0) == 0 || a == "gamescope";
}

static bool priorityGame(const WindowInfo &w) {
  const std::string app = strLower(w.appId);
  if (app.empty() || hubidentity::isAppId(app) || app == "steam" || app == "plasmashell" || app == "org.kde.plasmashell") return false;
  return isGameApp(app) || !handover::steamIdOf(app, w.pid, 0).empty() || !stores::gameIdOfProcess(w.pid).empty();
}

// Only read a focused process's environment when its window or identity changes.
struct PadGameFocus {
  std::string uuid, appId;
  uint32_t pid = 0;
  bool game = false;

  bool matches(const WindowInfo &active) {
    if (active.uuid != uuid || active.pid != pid || active.appId != appId) {
      uuid = active.uuid;
      pid = active.pid;
      appId = active.appId;
      game = !uuid.empty() && priorityGame(active);
    }
    return game;
  }
};

static bool padBigPicture(const WindowInfo &active) {
  return active.fullscreen() && strLower(active.appId) == "steam";
}

static bool padVideoWindow(const WindowInfo &window) {
  const std::string app = strLower(window.appId);
  return videoprofile::youtubeTitle(window.title) || app == "mpv" || app == "vlc" || app == "org.videolan.vlc" ||
         app == "org.kde.haruna" || app == "org.gnome.totem" || app == "io.github.celluloid_player.celluloid";
}

static WindowInfo padActiveWindow(const WindowMonitor &wm) {
  for (const WindowInfo &window : wm.windows())
    if (window.active() && window.mapped && !window.minimized()) return window;
  return {};
}

static bool padCanPlaceWindow(const WindowInfo &window) {
#ifdef HAVE_SDBUS
  return window.active() && window.mapped && !window.uuid.empty() && (window.states & WindowInfo::Movable) &&
         !(window.states & (WindowInfo::Fullscreen | WindowInfo::Maximized | WindowInfo::Minimized |
                            WindowInfo::SkipTaskbar | WindowInfo::SkipSwitcher | WindowInfo::ExcludeFromCapture)) &&
         !hubidentity::isAppId(window.appId) && window.appId != "org.kde.plasmashell" &&
         window.appId != "plasmashell" && window.w > 0 && window.h > 0 && std::getenv("XDG_RUNTIME_DIR");
#else
  (void)window;
  return false;
#endif
}

class PadWindowOverlay {
public:
  int fd() const { return overlay_ ? overlay_->fd() : -1; }
  int pollTimeout(int fallback) const {
    if (waitingRedraw_ || !original_.uuid.empty()) fallback = std::min(fallback, 16);
    const auto now = Clock::now();
    for (const auto deadline : {motionEnds_, placementHintEnds_}) {
      if (deadline == Clock::time_point{}) continue;
      const int remaining = (int)std::chrono::ceil<std::chrono::milliseconds>(deadline - now).count();
      fallback = std::clamp(remaining, 0, fallback);
    }
    return fallback;
  }

  void followMotion(const WindowInfo &window) {
    if (!overlay_ || painted_.preview() || !painted_.window.w || window.uuid != target_ ||
        !window.mapped || !window.active() || window.minimized() || window.fullscreen() ||
        (window.states & WindowInfo::Maximized) || (int)window.w != lastWindow_.w || (int)window.h != lastWindow_.h) return;
    const int dx = window.x - lastWindow_.x, dy = window.y - lastWindow_.y;
    if (!dx && !dy) return;
    const bool anchored = overlay_->padWindowHasAnchor();
    if (anchored) motionEnds_ = Clock::now() + std::chrono::milliseconds(120);
    if (!painted_.fullCanvas) return;
    auto canvas = painted_.canvas;
    canvas.x += dx;
    canvas.y += dy;
    if (anchored ? !outputBounds_.overlaps(canvas) : !outputBounds_.contains(canvas)) return;
    // Move the currently displayed buffer directly from KWin's geometry event.
    overlay_->movePadWindowFrame(canvas.x, canvas.y);
    painted_.canvas = canvas;
    lastWindow_.x = window.x;
    lastWindow_.y = window.y;
  }

  void step(WindowMonitor &wm, PadDesk &pad, const WindowInfo &window, const WindowMonitor::Salida *output,
            bool flat, uint32_t desktopPid, bool typing, bool allowPlacement, bool requestedPlacement, double now, const marca::Accent &accent) {
    waitingRedraw_ = false;
    const auto tick = Clock::now();
    if (tick >= motionEnds_) motionEnds_ = {};
    if (tick >= placementHintEnds_) placementHintEnds_ = {};
    if (!output || window.uuid.empty() || window.fullscreen() ||
        (window.states & (WindowInfo::SkipTaskbar | WindowInfo::SkipSwitcher)) ||
        (!typing && (window.states & WindowInfo::Maximized)) ||
        hubidentity::isAppId(window.appId) || window.appId == "org.kde.plasmashell") {
      pad.windowControls(false, false, false);
      overlay_.reset();
      motionEnds_ = {};
      placementHintEnds_ = {};
      endPlacement(pad, "the active window is no longer available");
      return;
    }
    if (window.uuid != target_) {
      motionEnds_ = {};
      placementHintEnds_ = {};
    }
    if (window.uuid != target_ || output->name != output_) {
      pad.windowControls(false, false, false);
      endPlacement(pad, "the window or output changed");
      overlay_.reset();
      target_ = window.uuid;
      output_ = output->name;
      retryAt_ = now;
    }
    if (now < retryAt_) return;
    const padframe::Rect geometry{window.x, window.y, (int)window.w, (int)window.h};
    const padframe::Rect screen{output->x, output->y, output->w, output->h};
    const auto &area = window.client;
    const padframe::Rect client{area.x, area.y, (int)area.w, (int)area.h};
    const bool canPlace = allowPlacement && !typing && padCanPlaceWindow(window);
    if (!original_.uuid.empty()) {
      if (!canPlace || !(screen == placementScreen_)) {
        endPlacement(pad, "controller input or the output changed");
      } else {
        // Client-drawn decorations can update frame geometry between the launcher's exit and the preview.
        if (!(geometry == padframe::Rect{original_.x, original_.y, (int)original_.w, (int)original_.h})) {
          placement_ = padframe::adjustPlacement(geometry, screen, placement_.x - original_.x, placement_.y - original_.y,
                                                  placement_.w - (int)original_.w, placement_.h - (int)original_.h);
          original_ = window;
        }
        updatePlacement(wm, pad, now);
      }
    }
    if (requestedPlacement && canPlace && original_.uuid.empty()) beginPlacement(pad, window, screen, now);
    const bool preview = !original_.uuid.empty();
    const auto &viewer = wm.desktopViewerAt(preview || typing ? 0 : desktopPid, *output);
    if (viewer != captureViewer_) {
      overlay_.reset();
      motionEnds_ = {};
      captureViewer_ = viewer;
    }
    const bool closeable = !preview && (window.states & WindowInfo::Closeable);
    // Keep the buffer steady during a drag and bring the controls back into view once it stops.
    const bool translating = motionEnds_ != Clock::time_point{} && overlay_ && overlay_->padWindowHasAnchor();
    auto frame = preview ? padframe::previewLayout(placement_, screen, original_.states & WindowInfo::Resizable)
                         : padframe::layout(geometry, screen, closeable, client, typing, !translating);
    if (!preview && canPlace) {
      frame.adjustment = padframe::Adjustment::Available;
      if (!translating) {
        const auto hint = padframe::placementHint(frame);
        if (hint.w && hintedWindow_ != window.uuid) {
          hintedWindow_ = window.uuid;
          placementHintEnds_ = tick + std::chrono::seconds(4);
        }
        if (placementHintEnds_ != Clock::time_point{}) frame.placementHint = hint;
      }
    }
    if (frame.canvas.w <= 0) {
      pad.windowControls(false, false, false);
      overlay_.reset();
      endPlacement(pad, "the preview left the output");
      return;
    }
    if (!overlay_) {
      overlay_ = std::make_unique<Overlay>();
      overlay_->setPantalla(output_);
      if (!overlay_->open()) {
        pad.windowControls(false, false, false);
        overlay_.reset();
        endPlacement(pad, "could not open the preview layer");
        retryAt_ = now + 1.0;
        return;
      }
      painted_ = {};
      nextRedrawAt_ = now;
    }
    overlay_->controllerCursor(pad.controllerPointer.load());
    const bool grip = frame.gripTarget().w > 0;
    pad.windowControls(overlay_->padWindowPointerOnControl(), grip, frame.close.w > 0);
    auto [focus, confirm] = pad.takeWindowControl();
    frame.focus = focus;
    const bool redraw = !frame.sameContent(painted_);
    // Only content changes share the redraw budget.
    waitingRedraw_ = redraw && now < nextRedrawAt_;
    if (!waitingRedraw_) {
      if (!overlay_->showPadWindowFrame(frame, flat, accent, captureViewer_)) {
        pad.windowControls(false, false, false);
        overlay_.reset();
        endPlacement(pad, "could not show the preview layer");
        retryAt_ = now + 1.0;
        return;
      }
      if (redraw) nextRedrawAt_ = now + 1.0 / 60.0;
      painted_ = frame;
      lastWindow_ = geometry;
      outputBounds_ = {0, 0, output->w, output->h};
    }
    if (overlay_->waitAndDispatch(0) < 0) {
      pad.windowControls(false, false, false);
      overlay_.reset();
      endPlacement(pad, "the preview layer closed");
      return;
    }
    pad.windowControls(overlay_->padWindowPointerOnControl(), grip, frame.close.w > 0);
    const std::string action = overlay_->takeAction();
    if (confirm != padframe::Control::None || !action.empty()) {
      wm.waitAndDispatch(0);
      WindowInfo current;
      if (wm.find(window.uuid, current) && current.mapped && current.active() && !current.fullscreen() &&
          !(current.states & (WindowInfo::Minimized | WindowInfo::Maximized))) {
        if ((confirm == padframe::Control::Grip || action == "place") && grip && canPlace && padCanPlaceWindow(current))
          beginPlacement(pad, current, screen, now);
        else if ((confirm == padframe::Control::Close || action == "close") && frame.close.w > 0 && (current.states & WindowInfo::Closeable))
          wm.close(window.uuid);
      }
    }
  }

private:
  void beginPlacement(PadDesk &pad, const WindowInfo &window, padframe::Rect screen, double now) {
    original_ = window;
    placement_ = {window.x, window.y, (int)window.w, (int)window.h};
    placementScreen_ = screen;
    motionRemainder_ = {};
    lastPlacementAt_ = now;
    pad.lastPad = now;
    pad.setPlacement(true);
    std::printf("[mando] window placement preview opened\n");
  }

  void endPlacement(PadDesk &pad, const char *reason) {
    if (original_.uuid.empty()) return;
    original_ = {};
    pad.setPlacement(false);
    std::printf("[mando] window placement ended: %s\n", reason);
  }

  void updatePlacement(WindowMonitor &wm, PadDesk &pad, double now) {
    const auto input = pad.takePlacementInput();
    const double dt = std::clamp(now - lastPlacementAt_, 0.0, 0.05);
    lastPlacementAt_ = now;
    const auto step = [&](std::size_t axis, float lean, double speed) {
      double &remaining = motionRemainder_[axis];
      if (std::fabs(lean) <= deskmouse::kDead) remaining = 0.0;
      remaining += std::copysign(deskmouse::speedFor(std::fabs(lean)), lean) * speed * dt;
      const int whole = (int)std::trunc(remaining);
      remaining -= whole;
      return whole;
    };
    const bool resize = original_.states & WindowInfo::Resizable;
    placement_ = padframe::adjustPlacement(placement_, placementScreen_, step(0, input.lx, 0.75), step(1, input.ly, 0.75),
                                            step(2, resize ? input.rx : 0.0f, 0.48), step(3, resize ? input.ry : 0.0f, 0.48));
    if (input.decision == PadDesk::PlacementInput::None) return;
    if (input.decision == PadDesk::PlacementInput::Cancel) {
      endPlacement(pad, "canceled with B");
      return;
    }
    if (placement_ == padframe::Rect{original_.x, original_.y, (int)original_.w, (int)original_.h}) {
      endPlacement(pad, "applied with no geometry change");
      return;
    }
    wm.waitAndDispatch(0);
    endPlacement(pad, wm.placeWindow(original_, placement_) ? "sent new geometry to KWin" : "KWin request rejected");
  }

  using Clock = std::chrono::steady_clock;
  std::unique_ptr<Overlay> overlay_;
  std::string target_, output_, captureViewer_;
  padframe::Layout painted_;
  padframe::Rect lastWindow_, outputBounds_;
  double retryAt_ = 0.0, nextRedrawAt_ = 0.0;
  Clock::time_point motionEnds_{}, placementHintEnds_{};
  std::string hintedWindow_;
  bool waitingRedraw_ = false;
  WindowInfo original_;
  padframe::Rect placement_, placementScreen_;
  std::array<double, 4> motionRemainder_{};
  double lastPlacementAt_ = 0.0;
};

class PadOutputWatch {
public:
  ~PadOutputWatch() {
#ifdef HAVE_SDBUS
    sd_bus_slot_unref(request_);
    sd_bus_unref(bus_);
#endif
  }

  int fd() const {
#ifdef HAVE_SDBUS
    return request_ ? sd_bus_get_fd(bus_) : -1;
#else
    return -1;
#endif
  }

  // The keyboard shortcut needs the current output even after a long idle period.
  std::string atKeyPress() {
#ifdef HAVE_SDBUS
    sd_bus_message *message = nullptr, *reply = nullptr;
    std::string output;
    if (activeOutputRequest(&message) >= 0 && sd_bus_call(bus_, message, 100000, nullptr, &reply) >= 0) {
      const char *name = nullptr;
      if (sd_bus_message_read(reply, "s", &name) > 0 && name) output = name;
    }
    sd_bus_message_unref(reply);
    sd_bus_message_unref(message);
    return output;
#else
    return {};
#endif
  }

  const std::string &step(double now, bool pointing) {
#ifdef HAVE_SDBUS
    if (bus_ && request_) {
      if (sd_bus_process(bus_, nullptr) < 0) {
        request_ = sd_bus_slot_unref(request_);
        bus_ = sd_bus_unref(bus_);
        output_.clear();
        next_ = now + 2.0;
      }
    }
    if (pointing && !request_ && now >= next_) {
      next_ = now + 0.20;
      sd_bus_message *message = nullptr;
      int result = activeOutputRequest(&message);
      if (result >= 0) result = sd_bus_call_async(bus_, &request_, message, outputReply, this, 200000);
      sd_bus_message_unref(message);
      if (result < 0) next_ = now + 2.0;
    }
#endif
    return output_;
  }

private:
  std::string output_;
#ifdef HAVE_SDBUS
  sd_bus *bus_ = nullptr;
  sd_bus_slot *request_ = nullptr;
  double next_ = 0.0;

  int activeOutputRequest(sd_bus_message **message) {
    if (!bus_) {
      const int result = abrirBusUsuario(&bus_);
      if (result < 0) return result;
    }
    return sd_bus_message_new_method_call(bus_, message, "org.kde.KWin", "/KWin", "org.kde.KWin", "activeOutputName");
  }

  static int outputReply(sd_bus_message *message, void *data, sd_bus_error *) {
    auto &watch = *static_cast<PadOutputWatch *>(data);
    const char *output = nullptr;
    if (sd_bus_message_read(message, "s", &output) > 0 && output) watch.output_ = output;
    watch.request_ = sd_bus_slot_unref(watch.request_);
    return 1;
  }
#endif
};

/* The controller's round pointer on the desktop while its stick is the mouse: KDE's cursor
   theme, put by plasma-apply-cursortheme in a thread of its own (it takes a moment) and taken back when a real mouse is used. The one there
   was is kept in the state's `cursor-anterior`: if the service ended with ours on, it is put back on starting */
struct DeskCursor {
  std::thread th;
  std::mutex mu;
  std::condition_variable cv;
  std::string wanted, put;   /* the theme to put, and the one put */
  bool stop = false;
  std::string previous;
  bool checked = false;
  ~DeskCursor() {
    {
      std::lock_guard<std::mutex> l(mu);
      stop = true;
    }
    cv.notify_all();
    if (th.joinable()) th.join();
    if (cursortheme::isOurs(put) && !previous.empty()) apply(previous);   /* on the way out, the user's */
  }
  static std::string current() {
    std::string out;
    if (FILE *p = ::popen("kreadconfig6 --file kcminputrc --group Mouse --key cursorTheme 2>/dev/null", "r")) {
      char b[256];
      while (std::fgets(b, sizeof b, p)) out += b;
      ::pclose(p);
    }
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r')) out.pop_back();
    return out.empty() ? std::string("breeze_cursors") : out;
  }
  static void apply(const std::string &theme, const std::string &icons = {}) {
    const char *search = std::getenv("XCURSOR_PATH");
    const std::string prefix = icons.empty() ? "" :
        "XCURSOR_PATH=" + comilla(icons + ":" + (search && *search ? search :
                                      "~/.icons:/usr/local/share/icons:/usr/share/icons:/usr/share/pixmaps")) + " ";
    const std::string cmd = prefix + "plasma-apply-cursortheme " + comilla(theme) + " >/dev/null 2>&1";
    const int r = std::system(cmd.c_str());
    std::printf("[mando] the desktop's cursor: %s%s\n", theme.c_str(), r == 0 ? "" : " (plasma-apply-cursortheme failed)");
    std::fflush(stdout);
  }
  /* the user's theme: the one KDE has, or (if it is ours: the service ended with it on) the one kept */
  void learn() {
    const std::string kept = rutaEstadoOdyssey("cursor-anterior"), now = current();
    if (!cursortheme::isOurs(now)) {
      previous = now;
      if (FILE *f = std::fopen(kept.c_str(), "we")) std::fprintf(f, "%s\n", now.c_str()), std::fclose(f);
      return;
    }
    char b[256] = {0};
    if (FILE *f = std::fopen(kept.c_str(), "re")) {
      if (std::fgets(b, sizeof b, f)) b[std::strcspn(b, "\r\n")] = 0;
      std::fclose(f);
    }
    previous = b[0] && !cursortheme::isOurs(b) ? b : "breeze_cursors";
    want(previous);   /* it was left on: back */
    std::printf("[mando] the desktop's cursor was left as ours: back to %s\n", previous.c_str());
    std::fflush(stdout);
  }
  void want(const std::string &theme) {
    {
      std::lock_guard<std::mutex> l(mu);
      if (theme == wanted) return;
      wanted = theme;
    }
    if (!th.joinable()) th = std::thread([this] { run(); });
    cv.notify_all();
  }
  void run() {
    std::unique_lock<std::mutex> l(mu);
    while (!stop) {
      cv.wait(l, [this] { return stop || wanted != put; });
      if (stop) break;
      const std::string t = wanted;
      l.unlock();
      int style = 1;
      float rgb[3];
      bool ok = true;
      std::string icons;
      if (cursortheme::parse(t, &style, rgb)) {   /* written (again) each time: inheriting the user's theme of now */
        const char *h = std::getenv("HOME");
        const char *x = std::getenv("XDG_DATA_HOME");
        icons = x && *x ? std::string(x) + "/icons" : std::string(h ? h : "") + "/.local/share/icons";
        std::string e;
        ok = cursortheme::write(icons, style, rgb, previous, &e);
        if (ok) cursortheme::addLegacyEntry(h ? h : "", icons, t);
        else std::printf("[mando] the cursor's theme could not be written (the desktop keeps its own): %s\n", e.c_str()), std::fflush(stdout);
      }
      l.lock();
      if (wanted == t && !stop) {
        if (ok) {
          l.unlock();
          apply(t, icons);
          l.lock();
        }
        put = t;
      }
    }
  }
  void step(bool controllerPointing, const float rgb[3]) {
    if (!checked) checked = true, learn();
    if (controllerPointing) {
      want(cursortheme::nameOf(2, rgb));
    } else if (!previous.empty()) {
      bool restore;
      {
        std::lock_guard<std::mutex> lock(mu);
        restore = cursortheme::isOurs(wanted) || cursortheme::isOurs(put);
      }
      if (restore) want(previous);
    }
  }
};

struct DeskAccent {
  marca::Accent tone = marca::accent(false);
  std::string output;
  pid_t viewer = -1;
  double readAt = -10.0;
  bool performance = false;

  const marca::Accent &step(double now, const std::string &screen, const std::string &fallback3d, pid_t pid, bool fast) {
    if (screen != output || pid != viewer || fast != performance || now - readAt >= 1.0) {
      output = screen;
      viewer = pid;
      performance = fast;
      readAt = now;
      tone = marca::accentForOutput(screen, fallback3d, fast, rutaEstadoOdyssey("acento-cursor"), pid);
    }
    return tone;
  }
};

/* (2.0) the line of the controller's buttons on the desktop, at the right edge: while it is used as the mouse, and away as soon as something
   else is used (a mouse, a keyboard: the compositor counts activity that this mouse did not send) or after 45 s without it */
struct PadDeskHints {
  std::unique_ptr<Overlay> hints;
  padprofiles::Profiles gamepadProfiles;
  std::string guideOutput;
  bool withKeyboard = false, keyboardWasUp = false, column = true, guideWasAvailable = false;
  bool withVideo = false, withYoutube = false, collapsed = false;
  padguide::Passive visibility;
  std::string guidePath, videoWindow;
  bool guideReady = false;
  DeskAccent color;
  DeskCursor cursor;

  double looked = -100.0, retryGuideAt = -1.0;
  void step(PadDesk &pd, double now, const std::string &screen, const std::string &fallback3d, pid_t viewer,
            bool performance, bool gameGuide, const std::string &activeVideoWindow, bool viewerHandlesBack = false) {
    if (now - looked >= 2.0) {   /* `mando_columna = no` (the Mando tile's menu): no column */
      looked = now;
      const auto conf = ajuste::leerServeConf();
      gamepadProfiles = padprofiles::fromSettings(conf);
      const auto it = conf.find("mando_columna");
      column = it == conf.end() || (it->second != "no" && it->second != "0");
    }
    const double used = pd.lastPad.load();
    const bool recent = used > 0.0 && now - used < 45.0;
    const bool pointing = pd.mouse && pd.controlsActive && pd.controllerPointer;
    const bool lead = pointing && recent;
    const bool available = !viewerHandlesBack && column && pd.mouse && pd.controlsActive;
    pd.lead = lead;   /* (2.0) and A on a text field brings the on-screen keyboard */
    const bool changedContext = !guideReady || activeVideoWindow != videoWindow;
    if (changedContext) {
      if (visibility.update(false, now)) padguide::remember(guidePath, true);
      videoWindow = activeVideoWindow;
      guidePath = videoWindow.empty() ? padguide::marker(padguide::Mode::Desktop)
                                      : padguide::marker(padguide::Mode::Video, videoWindow);
      visibility = {};
      guideReady = true;
    }
    if ((changedContext || (available && !guideWasAvailable)) && padguide::folded(guidePath)) visibility.fold();
    guideWasAvailable = available;
    const bool toggle = pd.toggleGuide.exchange(0) % 2 != 0;
    const bool close = pd.collapseGuide.exchange(false) && !changedContext;
    if (available && toggle && !close) {
      visibility.toggle();
      padguide::remember(guidePath, !visibility.expanded());
    } else if (close || visibility.update(visibility.visible(available, recent, lead), now)) {
      visibility.fold();
      padguide::remember(guidePath, true);
    }
    const bool show = visibility.visible(available, recent, lead);
    pd.guideBack = show && visibility.manuallyOpen();
    if (pointing || show || gameGuide) color.step(now, screen, fallback3d, viewer, performance);
    const auto &tone = color.tone;
    cursor.step(pointing, tone.data());
    const bool keyboard = pd.kbLinked, keyboardUp = pd.kbShown, video = pd.video;
    const bool youtube = pd.youtube;
    const pad::Bindings &bindings = gamepadProfiles[video ? padprofiles::Video : padprofiles::Desktop];
    const bool hideRows = !visibility.expanded();
    if (guideOutput != screen) {
      guideOutput = screen;
      hints.reset();
      retryGuideAt = now;
    }
    if (show && !hints && now >= retryGuideAt) {
      retryGuideAt = now + 1.0;
      hints = std::make_unique<Overlay>();
      if (!screen.empty()) hints->setPantalla(screen);
      std::string e;
      if (!hints->open(&e)) {
        hints.reset();
        std::printf("[mando] could not open the controller guide: %s\n", e.c_str());
        std::fflush(stdout);
        return;
      }
      hints->hud().state().padGuideBindings = bindings;
      hints->hud().state().controllerAccent = tone;
      hints->showPadHints(keyboard, keyboardUp, video, youtube, hideRows);
    } else if (!show) {
      hints.reset();
    } else if (hints && (keyboard != withKeyboard || keyboardUp != keyboardWasUp || video != withVideo || youtube != withYoutube || hideRows != collapsed ||
                        hints->hud().state().padGuideBindings.input != bindings.input || hints->hud().state().controllerAccent != tone)) {
      hints->hud().state().padGuideBindings = bindings;
      hints->hud().state().controllerAccent = tone;
      hints->showPadHints(keyboard, keyboardUp, video, youtube, hideRows);
    }
    withKeyboard = keyboard;
    keyboardWasUp = keyboardUp;
    withVideo = video;
    withYoutube = youtube;
    collapsed = hideRows;
    if (hints && (hints->waitAndDispatch(0) < 0 || !hints->askVisible())) hints.reset();
  }

  void handOffGuide(double now) {
    if (visibility.update(false, now)) padguide::remember(guidePath, true);
  }
};

/* (2.8.0) the services of the installed plugins that are on (plugin.conf's `service`), as children of serve (service_children.h).
   `service_when`: always, desktop (a graphical session: what serve itself needs) or session3d (while a viewer runs) */
static void addPluginServices(svcchildren::Registry &children, std::function<bool()> session3d) {
  plugins::Facts facts;
  facts.desktop = std::string(plugins::envOr("XDG_CURRENT_DESKTOP", "")).find("KDE") != std::string::npos ? "kde" : "";
  facts.wayland = std::getenv("WAYLAND_DISPLAY") != nullptr;
  facts.layer = plugins::layerWithEnv("ODYSSEYVK");
  facts.nvidia = ::access("/proc/driver/nvidia/version", F_OK) == 0;
  facts.rtx40 = plugins::neuralCardHere();   /* (3.0.12) */
  facts.monitor3d = true;   /* the hub decides the 3D-only sections; a service runs where its plugin is on */
  const std::vector<plugins::Installed> inst = plugins::installed();
  for (const plugins::Item &item : plugins::catalogue(inst, facts, plugins::choices())) {
    if (!item.installed || !item.shown() || !item.installed->abiOk || item.installed->manifest.service.empty()) continue;
    const plugins::Manifest &m = item.installed->manifest;
    const std::string exe = item.installed->module(m.service);
    if (exe.empty() || ::access(exe.c_str(), X_OK) != 0) {
      std::fprintf(stderr, "[serve] plugin %s: its service %s is not there\n", m.id.c_str(), m.service.c_str());
      continue;
    }
    svcchildren::Process p;
    p.id = "plugin:" + m.id, p.argv = {exe};
    p.env = {{"SPATIALHUB_PLUGIN_ID", m.id}, {"SPATIALHUB_PLUGIN_DIR", item.installed->dir}, {"SPATIALHUB_CONFIG", plugins::settingsPath(m.id)},
             {"SPATIALHUB_STATE", plugins::stateDir(m.id)}};
    if (m.serviceWhen == "session3d") p.wanted = session3d;
    children.addProcess(std::move(p));
    std::fprintf(stderr, "[serve] plugin %s: service %s (%s)\n", m.id.c_str(), exe.c_str(), m.serviceWhen.c_str());
  }
}

/* (2.8.0) the user's own nvngx_dlssnr.dll left in Downloads: checked and extracted once, apart (dlss_import.h). Only with the neural
   plugin installed; what was extracted before is not extracted nor announced again */
static void importDlssFromDownloads() {
  if (!plugins::find(plugins::installed(), "neural")) return;
  std::thread([] {
    const dlssimport::Result found = dlssimport::scan();
    if (found.verdict == dlssimport::Verdict::Missing || found.outcome == dlssimport::Outcome::AlreadyDone) return;
    if (found.outcome == dlssimport::Outcome::WrongFile) {
      std::printf("[neural] %s is not NVIDIA's DLSS library (check %d of dlss_import.h failed): left as it is\n", found.path.c_str(), (int)found.verdict);
      return;
    }
    const dlssimport::Result r = dlssimport::extract(found);
    if (r.outcome == dlssimport::Outcome::Extracted) {
      std::printf("[neural] extracted %s into %s (%s)\n", r.path.c_str(), r.folder.c_str(), r.detail.empty() ? "extracted" : r.detail.c_str());
      avisoEscritorio(idioma::tr("Renderizado neuronal"),
                      idioma::tr("Extrajimos el modelo de DLSS de tu carpeta de Descargas; ya puedes borrar el archivo, SpatialHub conserva la extracción."));
    } else if (r.outcome == dlssimport::Outcome::NeedsExtractor) {
      std::printf("[neural] %s is there, but extracting it needs the neural plugin's extract.so (0.4.3 or later) or Neural Forge's command line\n", r.path.c_str());
    } else if (r.outcome == dlssimport::Outcome::Failed) {
      std::printf("[neural] extracting %s failed: %s\n", r.path.c_str(), r.detail.c_str());
      avisoEscritorio(idioma::tr("Renderizado neuronal"), idioma::tr("No se pudo extraer el modelo de DLSS de tu carpeta de Descargas."));
    }
  }).detach();
}

/* (3.0.2) Full 3D mode's viewer stays open for days with a plugin's viewer.so mapped, so an update would wait for ever.
   (3.0.8) Rodolfo: «si lo haces tú mejor pon actualizando». When an update that may go in («Aplicar solas», or «Actualizar»
   pressed) waits only for that viewer and no game is on screen, the service relaunches the viewer at once and the update goes in
   right before the new one starts (applyDuePluginUpdates), with «Actualizando…» on the 3D screen meanwhile. No longer after ten
   idle minutes. One that nothing holds any more (the game that held it closed) is installed here without waiting for the next
   look. Looked at once a minute, and at once when `plugin update` asks (pluginupdates::requestViewerRelaunch). An automatic
   relaunch that did not let it in is not tried again for half an hour */
class PluginUpdateRestart {
public:
  enum class Act { None, Relaunch, ApplyNow, Waits };
  /* `relaunchable`: the Full 3D viewer `viewer` is up over the desktop with no game on screen */
  Act due(double now, pid_t viewer, bool relaunchable, std::vector<std::string> *ids) {
    const bool asked = pluginupdates::takeViewerRelaunchRequest();
    if (!asked && now - lookedAt_ < 60.0) return Act::None;
    lookedAt_ = now;
    ids->clear();
    const pluginupdates::DueHold h = pluginupdates::dueHold(viewer > 0 ? (long)viewer : 0, ids);
    if (h == pluginupdates::DueHold::Free) return Act::ApplyNow;
    if (h == pluginupdates::DueHold::OnlyViewer && relaunchable && (asked || now - restartedAt_ >= 1800.0)) {
      restartedAt_ = now;
      return Act::Relaunch;
    }
    return asked && h != pluginupdates::DueHold::Nothing ? Act::Waits : Act::None;
  }

private:
  double lookedAt_ = -1e9, restartedAt_ = -1e9;
};
static int cmdServe(int argc, char **argv) {
#ifndef HAVE_WAYLAND_WM
  (void)argc; (void)argv;
  std::fprintf(stderr, "compilado sin soporte de ventanas Wayland (hace falta wayland-client)\n");
  return 1;
#else
  ServeCfg cfg;
  cfg.ignore = {hubidentity::kAppId, hubidentity::kLegacyAppId, "plasmashell", "plasma", "kscreen", "polkit", "xwayland", "krunner", "dolphin"};
  {
    std::string err;
    const std::string done = lenstuning::retireOnce(ajuste::rutaServeConf(), lenstuning::markPath(), &err);
    if (!done.empty())
      std::printf("[serve] the lens field is right since 1.63 and these made up for its error: out of serve.conf (%s); the earlier file is in serve.conf.antes-1.63\n", done.c_str());
    if (!err.empty()) std::fprintf(stderr, "[serve] the lens settings from before 1.63 stay in serve.conf: %s\n", err.c_str());
  }
  loadServeCfg(cfg);
  bool dry = hasFlag(argc, argv, "--dry");
  bool unaVez = hasFlag(argc, argv, "--once");
  /* (2.6.29) commands are English only: what an earlier version wrote with `odysseyvk` or a Spanish command (the user unit,
     the autostart entry, the menu entries, the Steam launch options and the store files) is rewritten once. With Steam
     open its launch options wait for it to close, like any other change of theirs. */
  if (!dry) {
    for (const std::string &line : service::migrateLegacyCommands()) std::printf("[migrate] %s\n", line.c_str());
    if (integ::legacyWrappersLeft()) {
      std::vector<std::string> ids = idsJuegosSteam();
      for (const stores::Game &game : stores::games()) ids.push_back(game.id);
      const integ::Resultado r = integ::aplicar(ids, true);
      std::printf("[migrate] launch options with `odysseyvk juego`: %d rewritten to `spatialhub game`, %d waiting for Steam to close, "
                  "%d store files written, %d waiting%s%s\n", r.escritos, r.steamAbierto ? r.pendientes : 0, r.storesWritten,
                  r.storesPending, r.error.empty() ? "" : " · ", r.error.c_str());
    }
    /* (3.0.4) gamescope's WSI variables only where MAKO or lsfg-vk generates in the game: the lines that still carry one that
       no longer applies are written again, now with Steam closed or when it closes */
    if (const std::vector<std::string> stale = integ::staleWsiLines(); !stale.empty()) {
      const integ::Resultado r = integ::aplicar(stale, true);
      std::printf("[migrate] launch options with gamescope WSI variables that no longer apply: %d rewritten, %d waiting for Steam to close%s%s\n",
                  r.escritos, r.steamAbierto ? r.pendientes : 0, r.error.empty() ? "" : " · ", r.error.c_str());
    }
    /* (3.0.12) every game to Weft, once (weft_migration.h): then their launch lines, which no longer let MAKO in */
    if (weftmigration::due()) {
      const weftmigration::Report m = weftmigration::run();
      std::printf("[migrate] frame generation: %d games moved to Weft (%d of them on at the multiplier MAKO or LSFG had), MAKO's generation "
                  "off in %d profiles%s; backups in %s%s%s\n",
                  m.games, m.kept, m.makoOff, m.videos ? ", the videos' engine to Automatic (Weft)" : "", weftmigration::backupDir().c_str(),
                  m.error.empty() ? "" : " · ", m.error.c_str());
      for (const std::string &exe : m.exes) std::printf("[migrate]   %s → Weft\n", exe.c_str());
      if (m.games > 0 || m.makoOff > 0) {
        std::vector<std::string> ids = idsJuegosSteam();
        for (const stores::Game &game : stores::games()) ids.push_back(game.id);
        const integ::Resultado r = integ::aplicar(ids, true);
        std::printf("[migrate] launch options for Weft: %d rewritten, %d waiting for Steam to close, %d store files written, %d waiting%s%s\n",
                    r.escritos, r.steamAbierto ? r.pendientes : 0, r.storesWritten, r.storesPending, r.error.empty() ? "" : " · ", r.error.c_str());
      }
    }
    std::fflush(stdout);
  }
  if (std::string v = flag(argc, argv, "--wait"); !v.empty()) cfg.esperaSeg = std::max(5, std::atoi(v.c_str()));
  if (std::string v = flag(argc, argv, "--net-gpu"); !v.empty()) cfg.red = strLower(v) == "auto" ? -1 : std::max(0, std::atoi(v.c_str()));
  if (std::string v = flag(argc, argv, "--every"); !v.empty()) cfg.cada = std::max(1, std::atoi(v.c_str()));
  if (std::string v = flag(argc, argv, "--mode"); !v.empty()) cfg.modo = strLower(v);
  const std::string displayOverride = flag(argc, argv, "--output");
  std::string configuredDesktopOutput = cfg.pantalla;
  if (!displayOverride.empty()) cfg.pantalla = displayOverride;
  if (std::string v = flag(argc, argv, "--model"); !v.empty()) cfg.modelo = expansionRuta(v);
  if (std::string v = flag(argc, argv, "--own-model"); !v.empty()) cfg.nuestra = expansionRuta(v);
  if (std::string v = flag(argc, argv, "--ignore"); !v.empty()) splitList(v, cfg.ignore);
  if (cfg.modo == "preguntar") cfg.modo = "ask";

  /* Which lattice numbers the service has read, so as not to have to guess whether serve.conf's last line got in or a range
     cap ate it. -1 in the raw ones means not adjusted. */
  {
    char rx[32], ry[32], pl[32], mu[32];
    if (cfg.rampaX < 900.0) std::snprintf(rx, sizeof rx, "%.6f", cfg.rampaX); else std::snprintf(rx, sizeof rx, "sin ajustar");
    if (cfg.rampaY < 900.0) std::snprintf(ry, sizeof ry, "%.6f", cfg.rampaY); else std::snprintf(ry, sizeof ry, "sin ajustar");
    if (cfg.planos >= 0.0) std::snprintf(pl, sizeof pl, "%.2f", cfg.planos); else std::snprintf(pl, sizeof pl, "apagado");
    if (cfg.muestras >= 0) std::snprintf(mu, sizeof mu, "%d", cfg.muestras); else std::snprintf(mu, sizeof mu, "sin ajustar");
    std::printf("[serve] trama cruda (-1 = sin ajustar): fase %.4f paso %.4f filtro %.4f temblor %.4f"
                " canto %.4f fase_temblor %.4f · rampa_x %s rampa_y %s · dos planos %s muestras %s\n",
                cfg.fase, cfg.paso, cfg.filtro, cfg.temblor, cfg.canto, cfg.faseTemblor, rx, ry, pl, mu);
    std::fflush(stdout);
  }

  ensureWaylandEnv();
  screensavers::keepUpToDate();   /* (2.6.29) the downloaded scenes, brought again after a new version of the program, in the background */
  std::signal(SIGTERM, onServeSignal);
  std::signal(SIGINT, onServeSignal);
  std::signal(SIGPIPE, SIG_IGN);

  WindowMonitor wm;
  std::string err;
  if (!wm.open(&err)) {
    std::fprintf(stderr, "[serve] %s\n", err.c_str());
    /* (v1.18) Rodolfo: «revisa que tan bien corren en linux otros entornos de escritorio como gnome». If there is a
       compositor but it is not KWin, trying again changes nothing: MEASURED inside gamescope, systemd relaunched the
       service every 4 seconds without end. What works here and what does not is said, it is announced once per desktop and
       it leaves with 3, which the unit does not retry (RestartPreventExitStatus). Without a compositor (the session still
       starting) it still leaves with 1 */
    const entorno::Visto visto = entorno::mira();
    if (visto.wayland && !entorno::servicioPuede(visto)) {
      std::fputs(entorno::texto(visto, entorno::evalua(visto)).c_str(), stderr);
      const std::string marcaAviso = rutaEstadoOdyssey("entorno-avisado");
      std::string ya;
      readSmallFile(marcaAviso, ya);
      const std::string este = visto.escritorio.empty() ? "?" : visto.escritorio;
      if (strTrim(ya) != este) {
        avisoEscritorio(idioma::tr("OdysseyVK no puede poner el 3D solo en este escritorio"),
                        idioma::tr("Aquí no hay cómo saber qué ventanas están a pantalla completa: solo está hecho para KDE. El visor se puede lanzar a mano; «spatialhub environment» dice qué funciona."));
        std::ofstream(marcaAviso) << este << "\n";
      }
      return 3;
    }
    return 1;
  }
  /* Starting with the monitor in 3D mode and without any live viewer means that the previous session left abruptly (service
     restart, killed viewer). We give the panel back before starting to look at windows, otherwise the desktop stays in 3D
     with nobody to turn it off. */
  {
    wm.settle(120, 12);
    bool visorVivo = false;
    for (const WindowInfo &w : wm.windows())
      if (w.mapped && hubidentity::isViewerWindow(w.appId, w.title)) visorVivo = true;
    if (!visorVivo) devolverPanelHuerfano("el monitor seguia en modo 3D de una sesion anterior");
  }
  std::vector<pantallas::Pantalla> knownDisplays;
  std::vector<desk3d::Display> compatibleOutputs;
  std::optional<desk3d::Display> full3dDisplay;
  std::string gameOutputPreference;
  std::string resolvedGameConnector, resolvedGameIdentity;
  bool watchLaunchDisplays = false;
  double displayScanAt = -10.0;
  auto refreshDisplayInventory = [&](double now) {
    if (now - displayScanAt < 1.0) return false;
    knownDisplays = pantallas::lista();
    displayScanAt = now;
    return true;
  };
  auto refreshDisplayTargets = [&](double now, bool desktopActive) {
    const bool scan = (cfg.full3d || desktopActive || watchLaunchDisplays || !cfg.gameDisplayIdentity.empty()) &&
                      refreshDisplayInventory(now);
    if (scan || resolvedGameConnector != cfg.hubOutput || resolvedGameIdentity != cfg.gameDisplayIdentity) {
      gameOutputPreference = pantallas::resolveGameDisplay(cfg.hubOutput, cfg.gameDisplayIdentity, knownDisplays);
      resolvedGameConnector = cfg.hubOutput;
      resolvedGameIdentity = cfg.gameDisplayIdentity;
      /* (2.6.12) gamescope opens on the monitor chosen for games (integ::gamescopePlacementRule), also when it is launched
         from Steam's window; ODYSSEYVK_GAMESCOPE_RULE=0 leaves KWin's rules alone */
      static const bool kRule = [] {
        const char *e = std::getenv("ODYSSEYVK_GAMESCOPE_RULE");
        return !(e && e[0] == '0');
      }();
      static std::string ruleFor = "?";
      if (kRule) {
        std::string key;
        int rx = 0, ry = 0;
        if (!gameOutputPreference.empty())
          for (const auto &o : wm.outputs())
            if (o.name == gameOutputPreference) rx = o.x, ry = o.y, key = o.name + "@" + std::to_string(o.x) + "," + std::to_string(o.y);
        if (key != ruleFor && (!key.empty() || ruleFor != "?")) {
          std::string said;
          if (integ::gamescopePlacementRule(key.empty() ? std::string() : gameOutputPreference, rx, ry, &said)) {
            std::printf("[serve] KWin rule for gamescope: %s\n", said.c_str());
            std::fflush(stdout);
          }
          ruleFor = key;
        }
      }
    }
    full3dDisplay.reset();
    const std::string &requested = displayOverride.empty() ? configuredDesktopOutput : displayOverride;
    std::string effective = requested;
    if (cfg.full3d || desktopActive) {
      compatibleOutputs.clear();
      const auto outputs = wm.outputs();
      for (const auto &display : knownDisplays) {
        if (display.clase != pantallas::Con3D) continue;
        const auto output = std::find_if(outputs.begin(), outputs.end(), [&](const WindowMonitor::Salida &entry) {
          return entry.name == display.conector;
        });
        if (output != outputs.end())
          compatibleOutputs.push_back({output->name, true, output->x, output->y, output->w, output->h});
      }
      const int index = desk3d::select3DDisplay(compatibleOutputs, requested, displayOverride.empty());
      if (index >= 0) {
        full3dDisplay = compatibleOutputs[static_cast<size_t>(index)];
        if (!requested.empty()) effective = full3dDisplay->connector;
      }
    }
    if (effective != cfg.pantalla && effective != requested)
      std::printf("[full3d] Saved connector %s is unavailable for 3D. Using %s.\n", requested.c_str(), effective.c_str());
    cfg.pantalla = std::move(effective);
  };
  refreshDisplayTargets(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(), false);
  /* Our own card goes above the full-screen video; KDE's notification portal ends up below, so we only use it as a
     fallback. */
  /* The card lives on its own Wayland connection. If the compositor closes it (there was a bad moment with the canvas's
     size), the card stops coming out for ever: it is opened again by itself so that the full-screen notice is not lost. */
  std::unique_ptr<Overlay> ov;
  auto abrirTarjeta = [&]() {
    std::unique_ptr<Overlay> nueva(new Overlay());
    if (!cfg.pantalla.empty()) nueva->setPantalla(cfg.pantalla);
    std::string e2;
    if (!nueva->open(&e2)) {
      std::fprintf(stderr, "[serve] sin capa superpuesta: %s\n", e2.c_str());
      std::fflush(stderr);
      return false;
    }
    ov = std::move(nueva);
    return true;
  };
  /* (v1.16) the service's cards (the 3D's question, the update, the notices) with the colour of the settings' mode, like
     the pill and the panel (Rodolfo: «recuerda que el layout debe hacer match con el amarillo o azul de las settings»):
     amber with «sin red» (performance mode), blue with the network. It is looked at when putting them up: serve.conf
     changes */
  auto colorDelModo = [&]() {
    if (ov) ov->hud().state().sinRedPanel = cfg.expSinRed == "si" || cfg.expSinRed == "suelo" || cfg.expSinRed == "imagen";
  };
  bool hayTarjeta = abrirTarjeta();
  if (hayTarjeta) {
    std::printf("[serve] tarjeta superpuesta en %s (escala %.2f)\n", ov->outputName().c_str(), ov->scale());
    if (!ov->pantallaReconocida())
      std::printf("[serve] OJO: esa no parece la pantalla del Odyssey. Fija cual es con "
                  "pantalla=DP-4 en ~/.config/spatialhub/serve.conf\n");
  }
  else
    std::fprintf(stderr, "[serve] sin capa superpuesta: %s\n", err.c_str());
  Notifier nt;
  bool hayAvisos = hayTarjeta ? false : nt.open(&err);
  if (!hayTarjeta && !hayAvisos) std::fprintf(stderr, "[serve] sin portal de avisos: %s\n", err.c_str());
  if (cfg.modo == "ask" && !hayAvisos && !hayTarjeta) {
    std::fprintf(stderr, "[serve] asking needs the overlay or the notifications; use --mode sbs|tb|flat\n");
    return 1;
  }

  const std::string exe = selfPath();
  std::map<std::string, std::string> idUuid;   /* notice's id -> window's uuid */
  std::set<std::string> preguntadas;           /* windows we already asked about or acted on */
  std::string avisoId, avisoUuid, accion;      /* pending notice and the user's answer */
  std::string accionApp;                       /* which application the answered card was of */
  bool accionGuardada = false;                 /* and whether «do not ask again» was ticked */
  double avisoT = 0.0;
  std::string tarjetaUuid, tarjetaApp;         /* window we put the card on */
  double tarjetaT = 0.0;
  /* the tray icon (v1.03): click = the settings panel, middle click = its Games tab. (v1.61, Noa3's PR #4) The right click opens a
     menu: the current window's 3D, the videos by themselves, the panel and quitting the service */
  Bandeja bandeja;
  double bandejaIntento = -100.0;
  std::function<void()> lookAtVideosAgain;   /* further down: it needs to know what a game is */
  auto abrirPanel = [&](bool juegos, const char *como, bool fromPad = false, const std::string &output = {},
                        bool effects = false, bool video = false, bool circular = false, bool placement = false,
                        const std::string &guideWindow = {}, bool videoGuide = false) {
    std::string gameProfile;
    WindowInfo game;
    if (fromPad && juegos && wm.find(guideWindow, game)) {
      gameProfile = stores::gameIdOfProcess(game.pid);
      long inner = 0;
      if (gameProfile.empty() && strLower(game.appId) == "gamescope") {
        inner = ajenas::juegoDeLaVentana(game.pid);
        if (inner != game.pid) gameProfile = stores::gameIdOfProcess(inner);
      }
      if (gameProfile.empty()) gameProfile = handover::steamIdOf(game.appId, game.pid, inner);
    }
    const pid_t p = ::fork();
    if (p == 0) {
      ::setsid();
      std::vector<std::string> args;
      if (juegos && !effects) args.push_back("--games");
      /* (3.1.2) the tray menu's «hub» and the shortcut mean «open it»: shown, never toggled hidden (a bare click on the tray icon toggles,
         as the task bar's entry does) */
      if (args.empty() && (std::strcmp(como, "menu") == 0 || std::strcmp(como, "shortcut") == 0)) args.push_back("--show");
      if (fromPad) {
        args.push_back("--pad");
        if (!juegos && !effects) args.insert(args.end(), {"--tab", "0"});
        if (!guideWindow.empty()) {
          args.insert(args.end(), {"--guide-window", guideWindow});
          if (videoGuide) args.push_back("--guide-video");
        }
      }
      if (effects) {
        if (juegos) args.insert(args.end(), {"--game-effects", gameProfile});
        else if (video) args.insert(args.end(), {"--from-pill", "--video-effects"});
        else args.push_back("--desktop-effects");
      } else if (!gameProfile.empty()) args.insert(args.end(), {"--effects-profile", gameProfile});
      if (circular) {
        args.push_back("--pad-wheel");
        if (placement) args.push_back("--circular-window-placement");
        if (video) {
          args.push_back("--circular-multimedia");
          const auto viewer = ajuste::leerEstado();
          if (const auto info = viewer.find("framegen_menu"); info != viewer.end() && info->second == "si")
            args.push_back("--circular-framegen");
          if (const auto info = viewer.find("fps_visible"); info != viewer.end() && info->second == "si")
            args.push_back("--circular-fps-on");
        }
        if (juegos) args.push_back("--circular-game");
      }
      if (!output.empty()) args.insert(args.end(), {"--output", output});
      execPanelDeAjustes(args);
      ::_exit(127);
    }
    if (p > 0) g_panelsOpened.push_back(p);
    std::printf("[%s] %s: the settings panel\n", fromPad ? "mando" : "bandeja", como);
    std::fflush(stdout);
    return p;
  };
  bandeja.alPicar([&](const std::string &como) { abrirPanel(como == "medio", como.c_str()); });
  bandeja.alMenu([&](const std::string &que) {
    if (que == "3d") {
      /* the same as Ctrl+Shift+1 or the pill's switch: the viewer reads it from the settings channel */
      std::string e;
      if (g_sesionSin3D) return;   /* ShaderHub weaves nothing */
      if (!ajuste::escribir({}, std::string(), {{"3d", "alternar"}}, &e))
        std::fprintf(stderr, "[bandeja] 3D: %s\n", e.c_str());
      else
        std::printf("[bandeja] menu: the current window's 3D, the other way round\n");
    } else if (que == "videos") {
      const bool nuevo = !cfg.videosAuto;
      std::string e;
      if (!ajuste::fijarEnServeConf("videos_auto", nuevo ? "si" : "no", &e)) {
        std::fprintf(stderr, "[bandeja] videos_auto: %s\n", e.c_str());
      } else {
        cfg.videosAuto = nuevo;
        if (nuevo && lookAtVideosAgain) lookAtVideosAgain();
        std::printf("[bandeja] menu: videos and YouTube in 3D by themselves, %s\n", nuevo ? "on" : "off");
      }
    } else if (que == "hub") {
      abrirPanel(false, "menu");
    } else if (que == "salir") {
      std::printf("[bandeja] menu: quit\n");
      g_stopServe = 1;
    }
    std::fflush(stdout);
  });
  bandeja.alEstado3D([&]() -> int {
    /* -1 = there is no viewer (or its state is old) or it is ShaderHub's, 0 = the 3D is off, 1 = on */
    if (g_sesionSin3D) return -1;
    std::error_code ec;
    const auto escrito = std::filesystem::last_write_time(ajuste::rutaEstado(), ec);
    if (ec) return -1;
    if (std::filesystem::file_time_type::clock::now() - escrito > std::chrono::seconds(5)) return -1;
    const std::map<std::string, std::string> est = ajuste::leerEstado();
    const auto it = est.find("trama");
    if (it == est.end()) return -1;
    return it->second == "activa" ? 1 : 0;
  });
  bandeja.alEstadoVideos([&] { return cfg.videosAuto; });
  /* la actualizacion (v0.95): se mira la version de GitHub medio minuto despues de arrancar y luego
     cada seis horas; con una mas nueva, la tarjeta de la orilla lo avisa (una vez por version) */
  double proximaComprobacion = 0.0;
  double nextPluginLook = 0.0;   /* (3.0.2) the plugin updates' look, apart */
  bool tarjetaActualizacion = false;
  double tarjetaActT = 0.0;
  std::string versionAvisada;
  readSmallFile(rutaEstadoOdyssey("actualizacion-avisada"), versionAvisada);
  versionAvisada = strTrim(versionAvisada);
  /* the viewer that is reopened after an update: `spatialhub update` leaves here the window and the mode of the session
     it cut on restarting the service; it is valid for three minutes */
  std::string reabrirUuid, reabrirModo;
  /* (v1.61) a full screen video that was left alone is looked at again (the tray's «Vídeos y YouTube en 3D»). Not the games: one whose
     3D was closed by hand would get it again */
  lookAtVideosAgain = [&]() {
    for (const WindowInfo &w : wm.windows())
      if (!isGameApp(w.appId)) preguntadas.erase(w.uuid);
  };
  /* The card's notice (v1.00): a title, lines and «Entendido». The detector of a game's crashes uses it, and so does that
     of the viewer a full-screen game sends behind. */
  bool tarjetaAviso = false;
  double tarjetaAvisoT = 0.0;
  double avisoCuenta = 0.0;     /* (v1.12) > 0: the notice closes by itself after those seconds, with the count on the button */
  std::string hijoApp;          /* the application of the session in progress */
  int visorEscondidas = 0;      /* how many times a game sent the viewer behind in this session; -1: «El juego tapa el 3D» was already told */
  /* v1.07: the notice's text is kept as a recipe (the Spanish texts and their data), not already translated: if the
     language is changed with the card up, it is written again in the new one. Before, «了解» came out on the button and the
     title and the lines stayed in Spanish. */
  std::function<void(std::string &, std::vector<std::string> &)> avisoTexto;
  auto mostrarAviso = [&](std::function<void(std::string &, std::vector<std::string> &)> texto, double ahora,
                          double cuenta = 0.0) {
    if (!hayTarjeta || !ov || ov->askVisible()) return;
    avisoCuenta = cuenta;
    ov->hud().state().askAvisoCuenta = (int)std::ceil(cuenta);
    avisoTexto = std::move(texto);
    std::string titulo;
    std::vector<std::string> lineas;
    avisoTexto(titulo, lineas);
    ov->hud().state().askAviso = titulo;
    ov->hud().state().askAvisoLineas = lineas;
    colorDelModo(), ov->showAsk(std::string(), std::string());
    tarjetaAviso = true;
    tarjetaAvisoT = ahora;
    std::printf("[serve] tarjeta de aviso: %s\n", titulo.c_str());
    std::fflush(stdout);
  };
  /* (v1.55) the notice's card that asks (handover.h): what is done with its answer */
  std::function<void(bool)> noticeAnswer;
  auto clearNotice = [&]() {
    ov->hideAsk();
    ov->hud().state().askAviso.clear();
    ov->hud().state().askAvisoLineas.clear();
    ov->hud().state().askAvisoCuenta = 0;
    ov->hud().state().askAvisoReabrir = ov->hud().state().askAvisoDejar = false;
    ov->hud().state().askAvisoSi.clear(), ov->hud().state().askAvisoNo.clear();
    avisoCuenta = 0.0;
    tarjetaAviso = false;
    if (noticeAnswer) ov->quitarVelo(), ov->setPantalla(cfg.pantalla);   /* it came out where the game is */
    noticeAnswer = nullptr;
  };
  std::map<std::string, double> fullVisto;   /* since when each window has been full screen */
  double videoMinimizadaDesde = 0.0;
  std::string sesionSalida;   /* (v1.18) the screen of ShaderHub's session (empty: the 3D's) */
  {
    std::string txt;
    if (readSmallFile(rutaEstadoOdyssey("reabrir"), txt)) {
      ::unlink(rutaEstadoOdyssey("reabrir").c_str());
      std::vector<std::string> l;
      size_t ini = 0;
      while (ini <= txt.size()) {
        size_t fin = txt.find('\n', ini);
        if (fin == std::string::npos) fin = txt.size();
        l.push_back(strTrim(txt.substr(ini, fin - ini)));
        ini = fin + 1;
      }
      if (l.size() >= 3 && std::time(nullptr) - std::atol(l[2].c_str()) < 180 && !l[0].empty() && l[0] != "-") {
        reabrirUuid = l[0];
        reabrirModo = l[1];
        std::printf("[serve] tras la actualizacion: si %s sigue a pantalla completa se reabre en %s\n", reabrirUuid.c_str(),
                    reabrirModo.c_str());
      }
    }
  }
  pid_t hijo = -1;
  std::string hijoUuid;
  double intentoAparecer = 0.0;   /* when we last tried to bring the minimised window back */
  bool avisoAparecerHecho = false;
  double intentoEncima = 0.0;     /* when we reinforced the viewer's "on top of everything" */
  double tapadoDesde = 0.0;       /* (v1.17) since when the video (active, full screen) covers the viewer */
  double intentoFoco = 0.0;       /* (v1.17) when we last gave the focus back to the viewer */
  bool avisoFocoHecho = false;
  bool avisoEncimaHecho = false;
  double fueraVideoDesde = 0.0;   /* when the video started being out of its place */
  bool cerrandoSesion = false;    /* we already told the viewer to leave; we are waiting for it to die */
  double hijoDesde = 0.0;         /* when the session in progress started */
  int reafirmadas = 0;            /* times we gave the full screen back to the video in this session */
  double reacomodoDesde = 0.0;    /* when the last retry was: do not hammer the compositor */
  bool avisoChicoHecho = false;   /* the "the video does not cover the canvas" notice goes only once */
  bool videoActivaAntes = false;  /* the video had the focus in the previous tick */
  double pilaDesde = 0.0;         /* last moment we asked for the stacking order */
  int apilados = 0;               /* times we put the viewer back above the video */
  bool avisoPilaHecho = false;    /* the "it did not want to put it on top" notice goes only once */
  double debajoDesde = 0.0;       /* last moment we set KeepBelow on the video */
  bool debajoAvisado = false;     /* the "the video goes below" notice goes only once */
  std::string firmaVideo;         /* states and size of the video the last time we looked at it, to account for any change with its clock */
  /* Watch on the browser over MPRIS (see the block that uses it further down). */
  Mpris navegador;               /* MPRIS player of the browser's window, if there is one */
  bool navegadorAbierto = false; /* we already tried to open the bus in this session */
  bool navegadorAvisado = false; /* the "there is no MPRIS player" notice goes only once */
  std::string estadoNavegador;   /* last state the browser told us ("Playing", "Paused"...) */
  double paradoDesde = 0.0;      /* when it started saying "Parado" (0 = it is not saying it) */
  // Keep ownership of stack changes across service restarts until KWin reports that they were restored.
  const std::string loweredPath = rutaEstadoOdyssey("video-windows-below");
  std::map<std::string, bool> loweredWindows;
  if (!dry) {
    std::ifstream savedStack(loweredPath);
    std::string uuid;
    bool wasAbove = false;
    while (savedStack >> uuid >> wasAbove) loweredWindows.emplace(uuid, wasAbove);
  }
  bool restoringStack = !loweredWindows.empty();
  double stackRestoredAt = -1.0;
  double slideBackResumeAt = -1.0;
  double otrosDesde = 0.0;        /* last moment we took care of the other windows */
  bool otrosAvisado = false;      /* the notice of why we lower them goes only once */
  double enfriadoHasta = 0.0;     /* we closed a session a short while ago: until here no other one is offered */
  std::string reofrecerUuid;      /* (v1.18) the session was closed because «Monitor 3D sin soporte» changed: that window is looked at again right away */
  int muertesSeguidas = 0;        /* sessions that died as soon as they started */
  FrenoJuego freno;               /* (v1.18) the game that loses its full screen when the 3D comes in: frenojuego.h */
  /* (v1.18) the game's focus while the viewer starts: see «the viewer is born active» further down */
  double focoJuegoT = 0.0;
  bool focoJuegoDicho = false;
  bool videoFocusDone = false;   /* (v1.67) the keyboard was already handed to this session's video */
  double nextVideoFocusAt = 0.0;
  bool waitingForVideoCover = false, videoFrameSubmitted = false, gameOverlayPlaced = false;
  bool gameHadFocus = false;
  double checkPanelFocusUntil = 0.0;
  /* The video's window of a session that closed BECAUSE THE VIDEO LEFT. There it is fair to take the full screen away from
     the browser (not when one chooses flat 2D, hands the screen over with Tab or removes the viewer with ESC: in those
     cases the video is still playing and the full screen is its own). */
  bool videoSeFue = false;
  /* (v1.12) the session was closed by leaving full screen with the session already settled: the user (or the application)
     removed it, the viewer did not crash; on collecting it, it does not count as a death (see the cooling) */
  bool salioDePantallaCompleta = false;
  int reposoW = 0, reposoH = 0;   /* logical size of the panel WITHOUT a 3D session (to know whether the 3D changes it) */
  bool vueltaPendiente = false;   /* the window was left full screen on closing: take it away when the monitor comes back */
  std::string caidaUuid;          /* browser window KWin took out of full screen when starting */
  double caidaHora = -1e9;        /* and when: if it repeats soon, it is put back as before */
  std::string seFueUuid;          /* the window the state has to be given back to */
  double seFueDesde = 0.0;        /* when the session closed */
  double fullDesde = 0.0;         /* when we last took its full screen away */
  int fullQuitadas = 0;           /* attempts made: do not fight with the browser for ever */
  bool fullAvisado = false;       /* the "the browser puts it back" notice goes only once */

  /* The overlay FORCED on the monitor's desktop. The settings window asks for it (the button writes `overlay = 1` in the
     adjustment file) or `spatialhub ctl desktop on`: the panel goes to 3D and the viewer weaves its lattice pattern,
     without a video behind. It serves to look at and tune the lattice, the bands and the ramps with the desktop in front,
     without having to open any video. It is an ORDER, not the truth: we only do something when the number CHANGES in the
     file and when what it asks for is not already done, so the same button removes it (`overlay = 0`) and one click too
     many does not put it up again. */
  bool forzado = false;             /* the session in progress is the desktop's forced one */
  /* (2.0) Full 3D mode: a permanent one over the desktop of the 3D monitor, that steps aside for a game at full screen there (it goes with its
     own depth, as without this mode) and comes back with it gone. `desk`: the session in progress is that one */
  bool desk = false;
  std::string returningVideo;   /* ignore the outgoing browser briefly while KWin clears its fullscreen state */
  bool panelHeldForFull3D = false;
  double deskAt = 0.0, deskWait = 2.0;   /* not before; and how long after one that did not last */
  std::string deskScreen;                /* where it is */
  bool deskEnding = false;               /* it has been told to leave */
  double deskEndingAt = 0.0;             /* when it was told (or told again) */
  bool deskWaits = false;                /* it has already been said why it does not come out */
  ajuste::Lector lectorOrden;       /* the adjustment file, looked at only when it changes */
  bool primerOrden = true;          /* the first read is not an order: it may be old */
  double hubEstadoDesde = 0.0;      /* how often we tell in the `hub` file which session we have */

  auto outputOf = [&](const WindowInfo &w) {
    const int cx = w.x + (int)w.w / 2, cy = w.y + (int)w.h / 2;
    for (const WindowMonitor::Salida &s : wm.outputs())
      if (cx >= s.x && cx < s.x + s.w && cy >= s.y && cy < s.y + s.h) return s.name;
    return std::string();
  };
  auto finishVideo = [&](bool returningToDesktop) {
    bool tryHandoff = returningToDesktop && cfg.full3d && !g_sesionSin3D && !viewerOverGame && viewerPanelChannel.get() >= 0;
    if (tryHandoff && full3dDisplay) {
      for (const WindowInfo &window : wm.windows()) {
        if (window.pid != static_cast<uint32_t>(hijo) || !window.mapped) continue;
        const std::string output = outputOf(window);
        if (output.empty()) continue;
        tryHandoff = output == full3dDisplay->connector;
        break;
      }
    }
    ::kill(hijo, tryHandoff ? SIGUSR1 : SIGTERM);
  };

  auto saveLoweredWindows = [&] {
    std::error_code error;
    if (loweredWindows.empty()) {
      std::filesystem::remove(loweredPath, error);
      return !error;
    }
    const std::string temp = loweredPath + "." + std::to_string(::getpid());
    std::ofstream out(temp);
    for (const auto &[uuid, wasAbove] : loweredWindows) out << uuid << ' ' << wasAbove << '\n';
    out.close();
    if (out) std::filesystem::rename(temp, loweredPath, error);
    if (out && !error) return true;
    std::filesystem::remove(temp, error);
    return false;
  };
  auto temporarilyLower = [&](const WindowInfo &window, double now, std::string *error) {
    const auto [entry, inserted] = loweredWindows.emplace(window.uuid, (window.states & WindowInfo::KeepAbove) != 0);
    if (inserted && !saveLoweredWindows()) {
      loweredWindows.erase(entry);
      *error = "could not record the previous stacking state";
      return false;
    }
    if (viewerPanelChannel.get() >= 0 && (slideBackResumeAt >= 0.0 || full3dkde::pauseSlideBack()))
      slideBackResumeAt = now + 0.5;
    return wm.setState(window.uuid, WindowInfo::KeepBelow, true, error);
  };
  /* Lowering the other windows while the session lasts. The video goes with KeepBelow so that a click on its time bar does
     not bring the browser above the lattice, but KeepBelow sends it to the bottom of the WHOLE stack: if there is also
     another ordinary window, the click the viewer lets through is kept by THAT window and the video answers nothing
     (measured with `ctl stacking`: the game launcher's maximised window ended up in position 9 of 10, above the already
     lowered video). Lowering the others too, the video ends up at the top of the bottom group —it was the active window,
     that is, the last of its group— and the click still reaches its time bar. At the end everything is given back. */
  auto bajarDemas = [&](double now) -> int {
    WindowInfo source;
    if (!wm.find(hijoUuid, source) || !source.w || !source.h) return 0;
    int hechas = 0;
    for (const WindowInfo &w : wm.windows()) {
      if (!w.mapped || w.minimized() || w.uuid == hijoUuid) continue;
      if (hubidentity::isAppId(w.appId)) continue;              /* not the viewer or the card */
      if (w.states & (WindowInfo::KeepBelow | WindowInfo::KeepAbove)) continue;  /* it already has an order of its own */
      /* (2.7.11) Any window over the video, not only those whose centre is on its output. Rodolfo, 6 Dec, YouTube in 3D:
         «no veo los controles de la esquina derecha para minimizar … esa área se me esconde», «recoinocia el borde de
         neuralforge». Neural Forge straddled DP-4 and the monitor to its right; with its centre on the other output it
         was skipped, stayed above the lowered browser, kept the pointer in that corner (YouTube's controls never woke)
         and made the monitor stream refuse the video as covered. */
      if (!w.overlaps(source)) continue;
      std::string e7;
      if (temporarilyLower(w, now, &e7)) ++hechas;
    }
    return hechas;
  };
  auto restoreVideoStack = [&]() {
    restoringStack = !loweredWindows.empty();
    for (const auto &[uuid, wasAbove] : loweredWindows) {
      // Send the inverse even if KWin has yet to announce the original lowering request.
      wm.setState(uuid, WindowInfo::KeepBelow, false);
      if (wasAbove) wm.setState(uuid, WindowInfo::KeepAbove, true);
    }
  };
  auto verifyVideoStackRestored = [&] {
    for (auto entry = loweredWindows.begin(); entry != loweredWindows.end();) {
      WindowInfo window;
      const bool restored = !wm.find(entry->first, window) ||
          (!(window.states & WindowInfo::KeepBelow) && (!entry->second || (window.states & WindowInfo::KeepAbove)));
      entry = restored ? loweredWindows.erase(entry) : std::next(entry);
    }
    restoringStack = !loweredWindows.empty();
    if (!restoringStack) saveLoweredWindows();
  };
  if (restoringStack) restoreVideoStack();

  /* (v1.55) the open game goes to the monitor clicked in the settings: handover.h */
  handover::Handover gameMove;
  double handNow = 0.0;
  std::function<void(const WindowInfo &)> fitShape;   /* (v1.57) further down */
  std::string shapeName;                              /* (v1.59) the shape it is asked to be opened again in */
  std::set<std::string> shapeLeft;                    /* the game and the output where it was told to leave it */
  std::set<std::string> shapeMoved;                   /* the ones sent there from the settings: there it is closed and opened again by itself */
  std::string launchingWindow, placedLaunchWindow, placedLaunchOutput;
  double launchPriorityUntil = 0.0;
  double launchPlacedAt = 0.0;
  auto fullscreenCandidate = [&](WindowInfo &out, double now) {
    int best = -1;
    for (const WindowInfo &w : wm.windows()) {
      if (!w.usable() || w.uuid == launchingWindow || preguntadas.count(w.uuid) || ignoredApp(w, cfg.ignore)) continue;
      const bool placed = w.uuid == placedLaunchWindow;
      const std::string output = placed || !gameOutputPreference.empty() ? outputOf(w) : std::string();
      const bool selected = !gameOutputPreference.empty() && output == gameOutputPreference && priorityGame(w);
      const bool justPlaced = placed && output == placedLaunchOutput && (w.active() || now < launchPriorityUntil);
      const int preference = justPlaced ? 4 : (selected ? 2 : 0) + (w.active() ? 1 : 0);
      if (preference > best) {
        out = w;
        best = preference;
      }
    }
    return !out.uuid.empty();
  };
  auto gameReadyToStart = [&](const WindowInfo &window, const std::string &output, bool shaderHub, double now) {
    const auto since = fullVisto.find(window.uuid);
    if (since == fullVisto.end()) return false;
    bool fillsOutput = false;
    if (window.active()) {
      for (const auto &o : wm.outputs()) {
        if (o.name != output || o.w <= 0 || o.h <= 0) continue;
        fillsOutput = std::abs(window.x - o.x) <= 1 && std::abs(window.y - o.y) <= 1 &&
                      std::abs((int)window.w - o.w) <= 1 && std::abs((int)window.h - o.h) <= 1;
        break;
      }
    }
    const bool placedByHub = !cfg.full3d && window.uuid == placedLaunchWindow && placedLaunchOutput == output;
    const double readySince = placedByHub && fillsOutput ? std::max(since->second, launchPlacedAt) : since->second;
    return now - readySince >= FrenoJuego::enterWait(fillsOutput, placedByHub, shaderHub);
  };
  /* the game there is: the session's, or the full screen one, or the active one, or the biggest. A game that is not Proton's nor
     gamescope's is known by the environment Steam gave it */
  auto gameWindow = [&](WindowInfo &out, const std::string &onlySteamId = std::string()) {
    double best = 0.0;
    for (const WindowInfo &w : wm.windows()) {
      if (!w.mapped || w.appId.empty()) continue;
      const std::string a = strLower(w.appId);
      if (a == "steam" || hubidentity::isAppId(a)) continue;
      if (!isGameApp(a) && !(w.fullscreen() && handover::isNumber(handover::envOf((long)w.pid, "SteamGameId")))) continue;
      if (!onlySteamId.empty() && handover::steamIdOf(a, (long)w.pid, (long)ajenas::juegoDeLaVentana((pid_t)w.pid)) != onlySteamId) continue;
      const double score = 1.0 + (w.uuid == hijoUuid ? 8.0 : 0.0) + (w.fullscreen() ? 4.0 : 0.0) + (w.active() ? 2.0 : 0.0) -
                           (w.minimized() ? 0.5 : 0.0) + std::min(0.4, (double)w.w * (double)w.h * 1e-8);
      if (score > best) best = score, out = w;
    }
    return best > 0.0;
  };
  auto gameOf = [&](const WindowInfo &w) {
    handover::Game g;
    g.uuid = w.uuid, g.appId = w.appId, g.title = w.title, g.pid = (long)w.pid;
    g.steamId = handover::steamIdOf(w.appId, (long)w.pid, (long)ajenas::juegoDeLaVentana((pid_t)w.pid));
    g.output = outputOf(w);
    return g;
  };
  auto screenLabel = [](const std::string &connector) {
    for (const pantallas::Pantalla &p : pantallas::lista())
      if (p.conector == connector) return p.rotulo();
    return connector;
  };
  const bool handoverTest = std::getenv("ODYSSEYVK_TRASPASO_PRUEBA") != nullptr;   /* with --dry: it moves, it does not open Steam */
  handover::Hands hands;
  hands.find = [&](const std::string &uuid, WindowInfo &out) { return wm.find(uuid, out) && out.mapped; };
  hands.again = [&](const handover::Game &g, handover::Game &out) {
    WindowInfo w{};
    if (g.steamId.empty() || !gameWindow(w, g.steamId)) return false;
    out = gameOf(w);
    return true;
  };
  hands.outputOf = outputOf;
  hands.fills = [&](const WindowInfo &w, const std::string &output) {
    for (const WindowMonitor::Salida &s : wm.outputs())
      if (s.name == output)
        return std::abs(w.x - s.x) <= 3 && std::abs(w.y - s.y) <= 3 && std::abs((int)w.w - s.w) <= 3 && std::abs((int)w.h - s.h) <= 3;
    return false;
  };
  hands.send = [&](const std::string &uuid, const std::string &output) {
    std::string e;
    const bool ok = wm.sendToOutput(uuid, output, &e);
    if (!ok) std::printf("[traspaso] %s\n", e.c_str());
    return ok;
  };
  hands.set = [&](const std::string &uuid, uint32_t state, bool on) {
    std::string e;
    if (!wm.setState(uuid, state, on, &e)) std::printf("[traspaso] %s\n", e.c_str());
  };
  hands.close = [&](const std::string &uuid) {
    std::string e;
    if (!wm.close(uuid, &e)) std::printf("[traspaso] %s\n", e.c_str());
  };
  hands.terminate = [](long pid) {
    if (pid > 1) ::kill((pid_t)pid, SIGTERM);
  };
  hands.sessionOver = [&](const std::string &uuid) { return hijo > 0 && hijoUuid == uuid; };
  hands.endSession = [&]() {
    cerrandoSesion = true;
    std::printf("[traspaso] the session over the game is closed to move it\n");
    std::fflush(stdout);
    if (hijo > 0) ::kill(hijo, SIGTERM);
  };
  hands.running = [](const std::string &steamId) { return handover::steamHasItOpen(steamId); };
  hands.launch = [&](const std::string &steamId, const std::string &output) {
    if (dry) {
      std::printf("[traspaso] (dry) steam://rungameid/%s on %s\n", steamId.c_str(), output.c_str());
      return;
    }
    std::string e;
    if (!prefs::lanzarJuego(steamId, &e, output)) std::fprintf(stderr, "[traspaso] %s\n", e.c_str());
  };
  hands.ask = [&](const handover::Game &g, const std::string &output) {
    const std::string to = screenLabel(output);
    if (!hayTarjeta || !ov) {
      avisoEscritorio(idioma::trf("El juego no se deja pasar a {}", {to}), idioma::tr("Ciérralo y ábrelo desde el panel: se abre en esa pantalla."));
      gameMove.answer(false, handNow, hands);
      return true;
    }
    if (ov->askVisible()) return false;
    /* on the screen the game is on, and over a veil: the game may hold the mouse, and with the veil KWin lets it go without taking
       the focus from the game */
    ov->setPantalla(g.output);
    ov->ponSoloVelo();
    ov->hud().state().askAvisoReabrir = true;
    /* (v1.59) because of the shape: sent there from the settings, the count closes it and opens it again (Rodolfo: «game on crt must
       show the small 16:10 bars, not the big 16:9 black bars», and «que si no se puede advierta lo cierre y lo reabra alla»);
       otherwise, nothing is closed without a click */
    const bool shape = gameMove.why() == handover::Handover::kShape;
    const bool leaves = shape && !shapeMoved.count(g.uuid + " " + output);
    ov->hud().state().askAvisoDejar = leaves;
    const std::string name = shapeName;
    mostrarAviso([to, shape, name](std::string &t, std::vector<std::string> &l) {
      t = shape ? std::string(idioma::tr("El juego no cambia de proporción en marcha")) : idioma::trf("El juego no se deja pasar a {}", {to});
      l = {shape ? idioma::trf("Para verlo en {} hay que cerrarlo y volver a abrirlo.", {name}) : std::string(idioma::tr("Se cierra y se vuelve a abrir en esa pantalla.")),
           idioma::tr("Lo que no tengas guardado en el juego se pierde.")};
    }, handNow, leaves ? 25.0 : 15.0);
    noticeAnswer = [&](bool reopen) {
      std::printf("[traspaso] %s\n", reopen ? "close it and open it again" : "left where it is");
      if (!reopen && gameMove.why() == handover::Handover::kShape) shapeLeft.insert(gameMove.game().uuid + " " + gameMove.target());
      gameMove.answer(reopen, handNow, hands);
    };
    return true;
  };
  hands.tell = [&](const handover::Game &, const std::string &output, int what) {
    const std::string to = screenLabel(output);
    auto text = [to, what](std::string &t, std::vector<std::string> &l) {
      if (what == handover::kStillOpen) {
        t = idioma::tr("El juego no se cierra");
        l = {idioma::trf("Ciérralo tú: en cuanto salga se abre en {}.", {to})};
      } else {
        t = idioma::trf("El juego no se deja pasar a {}", {to});
        l = {idioma::tr("Este no lo abrió Steam: ciérralo y ábrelo tú en esa pantalla.")};
      }
    };
    if (hayTarjeta && ov && !ov->askVisible()) {
      mostrarAviso(text, handNow, 12.0);
    } else {
      std::string t;
      std::vector<std::string> l;
      text(t, l);
      avisoEscritorio(t, l[0]);
    }
  };
  hands.settled = [&](const handover::Game &g, bool moved) {
    /* what opens there is looked at at once: the 3D on the 3D monitor, ShaderHub on the others */
    preguntadas.erase(g.uuid);
    freno.hasta.erase(g.uuid);
    muertesSeguidas = 0;
    enfriadoHasta = handNow;
    std::printf("[traspaso] %s\n", moved ? "done" : "the game stays");
    std::fflush(stdout);
    if (moved && gameMove.why() == handover::Handover::kMove) shapeMoved.insert(g.uuid + " " + gameMove.target());
    if (WindowInfo w{}; moved && wm.find(g.uuid, w)) fitShape(w);   /* its shape there, before the session opens */
  };

  /* (v1.57) the shape of the game inside its gamescope, by the monitor it is on (aspect.h): looked at once per second, done again
     when the monitor or what is kept of the game changes */
  std::string shapeSeen;
  int shapeTries = 0;
  gsmode::Size shapeNow, shapeStarted;
  /* (v1.60) Alt+Enter twice, for the game that only takes the new shape on going back to full screen: 0 = not asked, 1 = to be sent,
     2 = sent once, 3 = sent twice */
  int toggleStep = 0;
  double toggleAt = 0.0;
  std::string toggleDisplay;
  fitShape = [&](const WindowInfo &w) {
    if (dry && !handoverTest) return;
    if (!aspect::enabled() || strLower(w.appId) != "gamescope" || !w.fullscreen()) return;
    WindowMonitor::Salida on;
    for (const WindowMonitor::Salida &s : wm.outputs())
      if (s.name == outputOf(w)) on = s;
    if (on.w <= 0) return;
    struct stat sb{};
    const long long mark = ::stat(aspect::path().c_str(), &sb) == 0 ? (long long)sb.st_mtim.tv_sec * 1000000000LL + sb.st_mtim.tv_nsec : 0;
    const std::string seen = w.uuid + " " + on.name + " " + std::to_string(on.w) + "x" + std::to_string(on.h) + " " + std::to_string(on.pw) + "x" + std::to_string(on.ph) + " " + std::to_string(mark);
    if (seen != shapeSeen) {
      const std::string place = w.uuid + " " + on.name;
      if (shapeSeen.compare(0, place.size(), place) != 0) toggleStep = 0;   /* another monitor: what was sent there is not worth here */
      shapeSeen = seen, shapeTries = 0, shapeNow = shapeStarted = {};
    }
    if (toggleStep == 1 || toggleStep == 2) {
      if (handNow >= toggleAt) {
        const bool sent = gsmode::altEnter(toggleDisplay);
        std::printf("[proporcion] Alt+Enter (%d of 2)%s\n", toggleStep, sent ? "" : ": its gamescope does not take it");
        std::fflush(stdout);
        toggleStep++, toggleAt = handNow + 2.0;
      }
      return;
    }
    if (shapeTries >= 6) return;
    const long game = (long)ajenas::juegoDeLaVentana((pid_t)w.pid);
    const std::string key = game == (long)w.pid ? std::string() : depthmem::keyOf(game);
    if (key.empty()) return;   /* the game has not started in there yet */
    shapeTries++;
    const aspect::Kept k = aspect::of(key);
    const std::string display = gsmode::displayOf((long)w.pid);
    gsmode::Size now;
    /* a line that says no size goes at the monitor's, in its own pixels */
    const bool pixels = on.pw > 0 && on.ph > 0 && gsmode::lineOfPid((long)w.pid).native;
    const int r = display.empty() ? -1 : aspect::fit((long)w.pid, display, pixels ? on.pw : on.w, pixels ? on.ph : on.h, k, &now);
    if (r == 0) {   /* as it should be, or nothing to do with it */
      aspect::Held h = aspect::heldOf((long)w.pid);
      shapeNow = now, shapeTries = 6;
      if (k.rigid == aspect::kTogglesIt && h.valid() && toggleStep >= 3 && !aspect::sameShape(h.started, now)) {
        h.started = now;   /* with Alt+Enter it took it: it is what it draws in from here */
        aspect::hold((long)w.pid, h);
      }
      if (h.valid()) shapeStarted = h.started;
      /* (v1.60) it does not follow: Alt+Enter, if it is known to do it or it has not been tried */
      if ((k.rigid == aspect::kTryToggle || k.rigid == aspect::kTogglesIt) && h.valid() && !aspect::sameShape(h.started, now) && toggleStep == 0) {
        toggleStep = 1, toggleAt = handNow + 1.0, toggleDisplay = display;
        shapeTries = 0;
        return;
      }
      /* (v1.59) a game that keeps the shape it started with: it is asked, once per monitor, whether to open it again */
      if (k.rigid == aspect::kRigidIt && !k.forces && h.valid() && !aspect::sameShape(h.started, now) && !shapeLeft.count(w.uuid + " " + on.name)) {
        const double a = (double)now.w / now.h;
        shapeName = a < 1.5 ? "4:3" : a < 1.7 ? "16:10" : "16:9";
        if (gameMove.reopen(gameOf(w), handNow))
          std::printf("[proporcion] %s started in %dx%d and does not change while it is open: it is asked\n", key.c_str(), h.started.w, h.started.h);
        else
          shapeTries = 5;   /* the card cannot come out yet */
      }
    } else if (r > 0 || shapeTries == 6) {
      std::printf("[proporcion] %s on %s (%dx%d): %s · %s%s\n", key.c_str(), on.name.c_str(), on.w, on.h,
                  r > 0 ? ("gamescope gives it " + std::to_string(now.w) + "x" + std::to_string(now.h)).c_str() : "its gamescope does not answer",
                  aspect::nameOf(k.choice), (std::string(k.fills > 0 ? ", it fills 4:3" : k.fills < 0 ? ", it does not fill 4:3" : "") + (k.rigid == aspect::kRigidIt ? ", it does not change while open" : k.rigid == aspect::kTogglesIt ? ", with Alt+Enter" : k.rigid < 0 ? ", it follows" : "")).c_str());
      std::fflush(stdout);
      if (r > 0) shapeNow = now, toggleStep = 0;
    }
  };

  nt.setOnAction([&](const std::string &id, const std::string &action) {
    auto it = idUuid.find(id);
    if (it == idUuid.end()) return;
    accion = strLower(action);
    avisoUuid = it->second;
    std::printf("[serve] respuesta %s -> %s\n", action.c_str(), it->second.c_str());
    std::fflush(stdout);
  });

  /* The two networks of the viewer's button 1 / 2, each one in its button according to the file's name: 1 = those the
     Samsung program brought (mde_*, Disp_*), 2 = the native one (Depth Anything). If the native one was put in modelo= it
     is recognised and moves by itself to button 2. The choice the user made is kept by the viewer in
     ~/.config/spatialhub/red-elegida and read here to start with that one. */
  auto disponible = [](const std::string &r) { return !r.empty() && fileExists(r); };
  std::string redActiva, redOtra;
  int redElegida = 2;
  /* It is done again when `modelo =` changes in serve.conf (the settings panel changes it, v0.92): it is valid for the next
     viewer. Without `modelo =`, or with the open one in it, it starts with the open one (Depth Anything V2): it is the
     factory one. With Samsung's put there, with that one. */
  auto elegirRedes = [&] {
    /* The two networks, without anyone having to say anything (v0.94): the open one is the usual one (Depth Anything V2)
       and, if the Samsung program's one is in the same folder (`mde_large.onnx`), it is detected by itself and it starts
       with that one (button 1); the open one stays on button 2. `modelo =` is still valid for a path by hand: according to
       the file's name it goes to one button or the other. */
    const std::string carpeta = rutaRedNuestra().substr(0, rutaRedNuestra().rfind('/'));
    std::string rSamsung = carpeta + "/mde_large.onnx";
    std::string rNuestra = cfg.nuestra.empty() ? rutaRedNuestra() : cfg.nuestra;
    if (!cfg.modelo.empty()) (slotRed(cfg.modelo) == 1 ? rSamsung : rNuestra) = cfg.modelo;
    const std::string ruta1 = disponible(rSamsung) ? rSamsung : std::string();
    const std::string ruta2 = disponible(rNuestra) ? rNuestra : std::string();
    redElegida = ruta1.empty() ? 2 : 1;
    /* (v1.16) the one ticked in the panel (it goes to `modelo =`) rules, even if Samsung's is in the folder */
    if (disponible(cfg.modelo)) redElegida = slotRed(cfg.modelo);   /* its button: that is where it was set above */
    redActiva = redElegida == 1 ? ruta1 : ruta2;
    redOtra = redElegida == 1 ? ruta2 : ruta1;
    std::printf("[serve] redes de profundidad: boton 1 = %s · boton 2 = %s\n",
                ruta1.empty() ? "no hay" : ruta1.c_str(), ruta2.empty() ? "no hay" : ruta2.c_str());
    if (redActiva.empty())
      std::printf("[serve]   no depth model selected\n");
    else
      std::printf("[serve]   arrancamos con la %d (%s); en el visor se cambia con las teclas 1 y 2 o con el boton\n",
                  redElegida, redElegida == 1 ? "la de Samsung, encontrada en la carpeta" : "abierta");
  };
  elegirRedes();
  // ShaderHub's image estimator is usable on a fresh install. A later neural 3D session can still offer its download.
  const bool flatImageDepth = cfg.shaderHub && shaderhub::kDepthConverter && shaderhub::rendimiento();
  if (redActiva.empty() && !flatImageDepth) {
    std::printf("[serve] No depth model is installed. %s to download one (`spatialhub ctl net download`)\n",
                dry ? "(dry run) would open Settings" : "Opening Settings");
    std::fflush(stdout);
    if (!dry) {
      const pid_t p = ::fork();
      if (p == 0) {
        execPanelDeAjustes({"--show"});   /* (v1.16) the light one if it is there; (3.1.2) shown, never toggled hidden */
        ::_exit(127);
      }
    }
  }
  {
    std::string aviso;
    if (cfg.rastreo && IrCam::findDevices().empty()) {
      aviso = " · the monitor's camera does not show up (USB " + supported::cameraIds() + ")";
      std::string alterna;
      if (pickCameraDevice(alterna, nullptr) && !alterna.empty())
        aviso += "; " + alterna + " is used instead, measuring the size of the face";
    }
    std::printf("[serve]   rastreo %s%s\n",
                cfg.rastreo ? "activo (la camara IR sigue los ojos)"
                            : "apagado (trama para la posicion de ojo nominal de fabrica)",
                aviso.c_str());
  }
  std::printf("[serve] vigilando ventanas a pantalla completa (%s) · modo=%s · espera=%d s\n",
              dry ? "sin ejecutar, --dry" : "ejecutando", cfg.modo.c_str(), cfg.esperaSeg);
  std::fflush(stdout);

  DesktopBeamLayers desktopBeams;
  DesktopDepthPreview depthPreview;
  /* (2.7.5) the shortcuts the service holds while no viewer of a game or a video has them: the debug view, and on the Full 3D
     desktop the Efectos and neural rendering switches (shortcut_toggles.h) */
  constexpr std::array<const char *, 3> depthActions{"verprof", "efectos", "neural"};
  std::array<AtajosGlobales, depthActions.size()> depthKeys;
  std::array<std::string, depthActions.size()> depthBindings;
  std::array<double, depthActions.size()> depthRetryAt{};
  AtajosGlobales deskKey;   /* (v1.72) the settings' shortcut on the desktop (further down) */
  double deskTried = -100.0;
  PadOutputWatch padOutput;
  PadDesk padDesk;
  PadGameFocus padGameFocus;
  PadWindowOverlay padWindow;
  DeskAccent windowAccent;
  pid_t placementLauncher = -1;
  std::string placementTarget;
  double placementUntil = 0.0;
  bool saverActivityChanged = true;
  wallpaper::Activity gameActivity;
  std::atomic<bool> gameOnScreen{false};   /* (3.0.2) for PluginUpdateRestart, from the backgrounds' look at the windows */
  PluginUpdateRestart pluginRestart;
  std::vector<std::string> pluginIds;   /* (3.0.8) the updates it acts on */
  std::map<std::string, PadGameFocus> wallpaperGameWindows;
  double wallpaperCheckedAt = -2.0;
  if (!dry) wm.setOnChange([&] { saverActivityChanged = true; }, true);
  wm.setOnGeometryChange([&padWindow](const WindowInfo &window) { padWindow.followMotion(window); });
  /* (2.8.0) what serve keeps running besides the viewer (service_children.h). (1.98) the screen savers (saver.h), in a thread of
     their own: built in, with the code it had in the loop */
  svcchildren::Registry children;
  if (!dry)
    children.addBuiltin("backgrounds", [&](double now) {
      static std::mutex ownLock;
      static std::string own;
      static std::set<std::string> busyOutputs;
      static std::string viewerOutput;
      static bool gamePlaying = false;
      static SaverKeeper keeper;
      static int keeping = 0;   /* 0 not yet, 1 yes, -1 it cannot be done here */
      if ((saverActivityChanged && now - wallpaperCheckedAt >= 0.1) || now - wallpaperCheckedAt >= 2.0) {
        // KWin can send the PID, output placement or app identity after the window appears.
        saverActivityChanged = false;
        wallpaperCheckedAt = now;
        std::set<std::string> fullscreenOutputs;
        bool visibleGame = false;
        std::set<std::string> present;
        for (const auto &window : wm.windows()) {
          if (!window.mapped || window.minimized() || window.uuid.empty() || window.w <= 1 || window.h <= 1 ||
              ignoredApp(window, {})) continue;
          present.insert(window.uuid);
          if (wallpaperGameWindows[window.uuid].matches(window)) visibleGame = true;
          if (window.fullscreen()) {
            const auto output = outputOf(window);
            if (!output.empty()) fullscreenOutputs.insert(output);
          }
        }
        for (auto it = wallpaperGameWindows.begin(); it != wallpaperGameWindows.end();) {
          if (!present.count(it->first)) it = wallpaperGameWindows.erase(it);
          else ++it;
        }
        gameActivity.set(visibleGame);
        gameOnScreen = visibleGame;
        std::lock_guard<std::mutex> lock(ownLock);
        busyOutputs.swap(fullscreenOutputs);
        gamePlaying = visibleGame;
      }
      {
        std::lock_guard<std::mutex> g(ownLock);
        own = desk && hijo > 0 ? deskScreen : std::string();
        viewerOutput = hijo > 0 && !desk ? sesionSalida : std::string();
      }
      if (keeping == 0) {
        std::string why;
        keeping = keeper.start(
                      [] {
                        std::vector<SaverKeeper::Screen> out;
                        const auto conf = ajuste::leerServeConf();   /* only with «Fondos y salvapantallas» on */
                        const auto on = conf.find("fondos");   /* (2.2) on unless it was turned off */
                        if (on != conf.end() && on->second == "no") return out;
                        const auto displays = pantallas::lista();
                        std::string activeOutput;
                        {
                          std::lock_guard<std::mutex> g(ownLock);
                          activeOutput = own;
                        }
                        out.reserve(displays.size());
                        for (const auto &display : displays)
                          out.push_back({display.conector, pantallas::keyOf(display.conector, displays), display.conector == activeOutput});
                        return out;
                      },
                      [](const std::string &output) {
                        std::lock_guard<std::mutex> lock(ownLock);
                        return gamePlaying || viewerOutput == output || busyOutputs.count(output) != 0;
                      }, &why)
                      ? 1
                      : -1;
        if (keeping < 0) std::printf("[screensaver] %s\n", why.c_str()), std::fflush(stdout);
      }
        });
  if (!dry) addPluginServices(children, [&] { return hijo > 0; });
  if (!dry) importDlssFromDownloads();   /* (2.8.0) the user's nvngx_dlssnr.dll in Downloads, extracted once (dlss_import.h) */
  while (!g_stopServe) {
    if (hayTarjeta) {
      /* two open Wayland connections: neither can block the other; (v1.75) nor does the shortcut wait for them */
      struct pollfd ojea[] = {{wm.fd(), POLLIN, 0}, {ov->fd(), POLLIN, 0}, {deskKey.fd(), POLLIN, 0},
                             {depthKeys[0].fd(), POLLIN, 0}, {depthKeys[1].fd(), POLLIN, 0}, {depthKeys[2].fd(), POLLIN, 0},
                             {viewerPanelChannel.get(), POLLIN, 0}, {padOutput.fd(), POLLIN, 0}, {padWindow.fd(), POLLIN, 0},
                             {padDesk.inputActivityFd, POLLIN, 0}, {depthPreview.fd(), POLLIN, 0}};
      ::poll(ojea, sizeof(ojea) / sizeof(ojea[0]), padWindow.pollTimeout(200));
      wm.waitAndDispatch(0);
      ov->waitAndDispatch(0);
      /* the compositor sometimes places the layer on another screen: it is checked and redone */
      if (ov->corrigeColocacion() && ov->hayAvisoColocacion()) {
        std::printf("[serve] %s\n", ov->lastError().c_str());
        std::printf("[serve] la tarjeta vuelve a intentarse en %s\n", ov->outputName().c_str());
        std::fflush(stdout);
      }
      if (ov->conexionCaida()) {
        std::printf("[serve] %s\n", ov->lastError().c_str());
        ov.reset();                       /* the dead connection is released */
        if (noticeAnswer) {   /* (v1.55) and the card that asked with it: nothing was said, nothing is closed */
          const auto answered = noticeAnswer;
          noticeAnswer = nullptr, tarjetaAviso = false, avisoCuenta = 0.0;
          answered(false);
        }
        hayTarjeta = abrirTarjeta();
        if (hayTarjeta)
          std::printf("[serve] capa superpuesta reabierta en %s\n", ov->outputName().c_str());
        std::fflush(stdout);
      }
    } else if (viewerPanelChannel.get() >= 0 || padWindow.fd() >= 0 || padDesk.inputActivityFd >= 0 || depthPreview.fd() >= 0) {
      struct pollfd watching[] = {{wm.fd(), POLLIN, 0}, {viewerPanelChannel.get(), POLLIN, 0}, {padWindow.fd(), POLLIN, 0},
                                  {padDesk.inputActivityFd, POLLIN, 0}, {depthPreview.fd(), POLLIN, 0}};
      ::poll(watching, std::size(watching), padWindow.pollTimeout(500));
      wm.waitAndDispatch(0);
    } else {
      wm.waitAndDispatch(500);
    }
    padDesk.drainActivity();
    if (hayAvisos) {
      nt.process();
      nt.flush();
    }
    bandeja.atender();
    double now = 0.0;
    {
      struct timespec ts;
      clock_gettime(CLOCK_MONOTONIC, &ts);
      now = (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
    }
    refreshDisplayTargets(now, desk);
    if (restoringStack && now - stackRestoredAt >= 0.25) {
      stackRestoredAt = now;
      wm.settle(8, 3);
      verifyVideoStackRestored();
      if (restoringStack) restoreVideoStack();
    }
    if (slideBackResumeAt >= 0.0 && now >= slideBackResumeAt)
      slideBackResumeAt = full3dkde::resumeSlideBack() ? -1.0 : now + 1.0;
#ifdef HAVE_WAYLAND_WM
    {   /* (2.2) KDE's screen corners, held by a hub that died without giving them back (kde_corners.h) */
      static double cornersLooked = -100.0;
      if (!dry && now - cornersLooked >= 5.0) cornersLooked = now, kdecorners::releaseIfOrphan();
    }
#endif
    /* (v1.72) the shortcut that takes the mouse to the pill, with no session, brings the settings to the front. Rodolfo: «que el atajo
       definido en este caso ctrl shift expacio, solo en el escritorio traiga al frente las settings». Over something full screen it does
       nothing. While a session is open it is the viewer's: it is let go before the viewer registers it */
    {
      static std::string deskCombo;
      const bool wanted = !dry && (hijo <= 0 || desk) && cfg.atajosGlobales != "no" && cfg.atajosGlobales != "0";
      if (!wanted && deskKey.abierto()) {
        if (cfg.atajosGlobales == "no" || cfg.atajosGlobales == "0") deskKey.cerrar();
        else deskKey.letGo();
        deskTried = -100.0;
      }
      if (wanted && now - deskTried >= 3.0) {
        deskTried = now;
        const auto keys = atajos::combos();
        const std::string combo = keys.count("raton") ? keys.at("raton") : std::string();
        if (deskKey.abierto() && combo != deskCombo) deskKey.cerrar();
        if (!deskKey.abierto()) {
          std::string e;
          deskCombo = combo;
          if (deskKey.abrir(&e, "raton")) std::printf("[desktop] the settings' shortcut: %s\n", deskKey.resumen().c_str()), std::fflush(stdout);
          else deskTried = now + 30.0;
        }
      }
      if (deskKey.abierto())
        for (const std::string &name : deskKey.pulsados()) {
          if (name != "raton") continue;
          /* (2.0) in Full 3D mode the viewer's own window may be at full screen (when the compositor gives it no place over the desktop):
             that one does not cover anything (Rodolfo: «ctrl shift space also shows hub in full 3d mode»); a game at full screen still does */
          bool covered = false;
          for (const WindowInfo &w : wm.windows())
            covered = covered || (w.active() && w.usable() && !(desk && hijo > 0 && (long)w.pid == (long)hijo));
          long open = 0;
          if (FILE *f = std::fopen(ajuste::rutaPanel().c_str(), "re")) {
            if (std::fscanf(f, "%ld", &open) != 1) open = 0;
            std::fclose(f);
          }
          if (open > 1 && hubidentity::ownsProcess(open)) ::kill((pid_t)open, SIGUSR1);
          else if (!covered) abrirPanel(false, "shortcut");
        }
    }
    if (!dry) desktopBeams.step(now, wm, hijo, desk ? deskScreen : sesionSalida);
    {
      const bool desktopPreviewAvailable = !dry && (hijo <= 0 || desk);
      const bool shortcutsEnabled = cfg.atajosGlobales != "no" && cfg.atajosGlobales != "0";
      const bool wanted = desktopPreviewAvailable && shortcutsEnabled;
      if (!wanted) {
        for (auto &key : depthKeys) {
          if (shortcutsEnabled) key.letGo();
          else key.cerrar();
        }
        depthRetryAt.fill(now);
      } else if (std::any_of(depthRetryAt.begin(), depthRetryAt.end(), [&](double retry) { return now >= retry; })) {
        const auto keys = atajos::combos();
        for (size_t i = 0; i < depthKeys.size(); ++i) {
          if (now < depthRetryAt[i]) continue;
          depthRetryAt[i] = now + 3.0;
          auto &key = depthKeys[i];
          const auto &combo = keys.at(depthActions[i]);
          if (key.abierto() && combo != depthBindings[i]) key.cerrar();
          if (!key.abierto()) {
            depthBindings[i] = combo;
            if (!key.abrir(nullptr, depthActions[i])) depthRetryAt[i] = now + 30.0;
          }
        }
      }
      static Notifier shortcutToast;
      static double toastGoneAt = -1.0;
      if (toastGoneAt > 0.0 && now >= toastGoneAt) toastGoneAt = -1.0, shortcutToast.remove("shortcut");
      /* (2.7.7) one screen at a time (neural_viewer_host.h): when the viewers' pass moves from one screen to another (a video or a
         game took it, or gave it back when it ended), said where it is now. Not when it is just switched on or off */
      static double holderAt = -10.0;
      static std::string holderOutput;
      if (!dry && now - holderAt >= 1.0) {
        holderAt = now;
        const std::vector<neuralviewer::Claim> claims = neuralviewer::claimsNow();
        const neuralviewer::Claim *held = neuralviewer::claimOf(claims, neuralviewer::holderOf(claims));
        const std::string output = held ? held->output : std::string();
        if (held && !holderOutput.empty() && output != holderOutput) {
          const std::string where = held->name.empty() ? held->output : held->name;
          std::printf("[neural-viewer] the pass moved from %s to %s (its %s)\n", holderOutput.c_str(), output.c_str(),
                      held->content >= 0 ? neuralviewer::kSections[held->content] : "?");
          std::fflush(stdout);
          if (shortcutToast.available() || shortcutToast.open()) {
            shortcutToast.send("shortcut", "SpatialHub", idioma::trf("Renderizado neuronal: ahora en {}", {where}), {});
            toastGoneAt = now + 3.0;
          }
        }
        holderOutput = output;   /* nobody holding it: the next one to hold it was switched on, not moved */
      }
      for (size_t i = 0; i < depthKeys.size(); ++i) {
        if (depthKeys[i].pulsados().empty()) continue;
        if (std::string_view(depthActions[i]) != "verprof") {
          const bool neural = std::string_view(depthActions[i]) == "neural";
          /* (2.7.7) neural rendering on the screen where the key is pressed: another screen's viewer (a video or a game on the
             CRT) gets its own pass switched; the Full 3D desktop when it is pressed there */
          const neuralviewer::Claim *there = nullptr;
          std::vector<neuralviewer::Claim> claims;
          std::string pressedOn;
          if (neural) {
            claims = neuralviewer::claimsNow();
            pressedOn = wm.outputs().size() > 1 ? padOutput.atKeyPress() : std::string();
            there = shortcuttoggles::neuralTarget(claims, pressedOn, desk && hijo > 0 ? deskScreen : std::string());
          }
          if (!there && !(desk && hijo > 0)) {
            std::printf("[shortcuts] %s: nothing in 3D on the desktop to switch\n", depthActions[i]);
            std::fflush(stdout);
            continue;
          }
          if (neural && !there && !pressedOn.empty() && pressedOn != deskScreen) {
            /* another screen with no viewer on it: nothing there has a pass of its own, and the 3D desktop's is left alone */
            std::printf("[shortcuts] neural pressed on %s: no viewer there, nothing switched\n", pressedOn.c_str());
            std::fflush(stdout);
            if (shortcutToast.available() || shortcutToast.open()) {
              shortcutToast.send("shortcut", "SpatialHub", idioma::trf("Renderizado neuronal: en {} solo actúa sobre vídeos y juegos", {pressedOn}), {});
              toastGoneAt = now + 3.0;
            }
            continue;
          }
          const auto r = !neural ? shortcuttoggles::toggleEffects(shortcuttoggles::Content::Desktop, std::string())
                         : there ? shortcuttoggles::toggleNeuralOf(*there)
                                 : shortcuttoggles::toggleNeural(shortcuttoggles::Content::Desktop, std::string());
          std::printf("[shortcuts] %s on %s: %s\n", depthActions[i], there ? there->output.c_str() : "the Full 3D desktop", r.log.c_str());
          std::fflush(stdout);
          if (shortcutToast.available() || shortcutToast.open()) {
            shortcutToast.send("shortcut", "SpatialHub", r.said, {});
            toastGoneAt = now + 3.0;
          }
          continue;
        }
        const bool comparison = true;
        if (comparison) {
          if (depthPreview.visible()) {
            depthPreview.hide();
            continue;
          }
          const auto outputs = wm.outputs();
          const WindowInfo focused = padActiveWindow(wm);
          const std::string pointed = outputs.size() > 1 ? padOutput.atKeyPress() : std::string{};
          const std::string output = depthPreviewOutput(outputs, pointed, focused.mapped ? outputOf(focused) : "",
                                                       desk ? deskScreen : cfg.pantalla);
          if (output.empty()) continue;
          if (!desk || hijo <= 0 || output != deskScreen) {
            depthPreview.toggle(output);
            continue;
          }
        }
        if (desk && hijo > 0) {
          std::string error;
          const char *order = comparison ? "depth_comparison" : "profundidad_compacta";
          if (!ajuste::escribir({}, {}, {{order, "toggle"}}, &error))
            std::fprintf(stderr, "[depth preview] could not reach the desktop viewer: %s\n", error.c_str());
        } else {
          depthPreview.toggle();
        }
      }
      if (padDesk.closeDepth.exchange(false)) depthPreview.hide();
      const std::string &requested = depthPreview.requestedOutput();
      if (!desktopPreviewAvailable || (hijo > 0 && (requested.empty() || requested == deskScreen))) depthPreview.hide();
      if (depthPreview.visible()) {
        std::string output = requested.empty() ? cfg.pantalla : requested;
        for (const WindowInfo &w : wm.windows()) {
          if (w.active() && w.mapped && !w.minimized()) {
            const std::string screen = outputOf(w);
            if (!requested.empty() && screen != requested) continue;
            if (isGameApp(w.appId) || w.fullscreen()) {
              depthPreview.hide();
              break;
            }
            if (!screen.empty()) output = screen;
            break;
          }
        }
        if (depthPreview.visible()) {
          const auto outputs = wm.outputs();
          const auto found = std::find_if(outputs.begin(), outputs.end(), [&](const auto &screen) {
            return (output.empty() || screen.name == output) && screen.w > 0 && screen.h > 0;
          });
          if (found != outputs.end())
            padDesk.desktopDepthPointer(depthPreview.step(*found, padDesk.desktopDepthControls(&*found)));
          else depthPreview.hide();
        }
      }
      if (!depthPreview.visible()) padDesk.desktopDepthControls(nullptr);
    }
    // The service owns the main hub on the desktop and in managed 2D playback.
    {
      static double looked = -100.0, panelSeen = -100.0;
      static bool wanted = false, mouseWanted = true, steamGuide = false;
      static int keyboardWas = -2;
      static const bool kwinDesktop = [] {   /* the keyboard is KWin's input method: in KDE only */
        const char *d = std::getenv("XDG_CURRENT_DESKTOP");
        return d && std::strstr(d, "KDE") != nullptr;
      }();
      if (now - looked >= 2.0) {
        looked = now;
        const auto conf = ajuste::leerServeConf();
        const auto mo = conf.find("mando"), mr = conf.find("mando_raton"), tm = conf.find("teclado_mando");
        const char *env = std::getenv("ODYSSEYVK_MANDO");
        wanted = !(env && env[0] == '0') && (mo == conf.end() || mo->second != "no");
        mouseWanted = mr == conf.end() || mr->second != "no";
        const auto guide = conf.find("guia_a_steam");
        steamGuide = guide != conf.end() && guide->second == "si";
        /* (2.0) the on-screen keyboard is KWin's input method (teclado.h): by itself if KWin has none (`teclado_mando` missing), replacing
           the one it has if chosen in Ajustes (`si`), out with `no` or without the controller. Looked at when it changes and on starting
           (an update may have moved the binary: its .desktop follows it); in KDE only, and not in a dry run */
        const int keyboard = !wanted ? 0 : tm == conf.end() ? 1 : tm->second == "no" ? 0 : 2;
        if (keyboard != keyboardWas && kwinDesktop && !dry) {
          keyboardWas = keyboard;
          std::thread([keyboard] {
            const std::string said = keyboardRegister(keyboard > 0, keyboard == 2);
            if (!said.empty()) std::printf("[teclado] %s\n", said.c_str()), std::fflush(stdout);
          }).detach();
        }
      }
      // On the desktop or over video, the controller can act as a mouse. Games retain their input.
      const bool listen = wanted && !dry;
      if (const int result = reapPanels(placementLauncher); result >= 0) {
        placementUntil = result == padlauncher::kWindowPlacementExit ? now + 1.5 : 0.0;
        placementLauncher = -1;
      }
      if (placementLauncher < 0 && now >= placementUntil) {
        if (placementUntil > 0.0)
          std::printf("[mando] window placement expired while waiting for the selected window\n");
        placementTarget.clear();
        placementUntil = 0.0;
      }
      long open = 0;
      if (FILE *f = std::fopen(ajuste::rutaPanel().c_str(), "re")) {
        if (std::fscanf(f, "%ld", &open) != 1) open = 0;
        std::fclose(f);
      }
      /* (3.1.2) a hub hidden by its task bar entry is not open: the controller's guide still opens one (which replaces it) */
      const bool panelOpen = open > 1 && hubidentity::ownsProcess(open) && !ajuste::panelHidden(open);
      if (panelOpen) panelSeen = now;
      padDesk.start();
      padDesk.listen = listen;
      const bool managedVideo = hijo > 0 && !desk && !forzado && !viewerOverGame;
      const bool flatPlayback = managedVideo && viewerUsesMainHub;
      const bool mainHubGuide = hijo <= 0 || desk || flatPlayback;
      padDesk.wheelGuide = mainHubGuide && !steamGuide && !panelOpen && now - panelSeen > 1.0;
      const WindowInfo activeWindow = listen && !panelOpen ? padActiveWindow(wm) : WindowInfo{};
      const bool focusedGame = padGameFocus.matches(activeWindow);
      const bool gameInFront = mainHubGuide && focusedGame;
      WindowInfo capturedGame;
      const bool gameSession = hijo > 0 && !desk && viewerOverGame;
      const bool gameViewerFocused = gameSession && activeWindow.pid == (uint32_t)hijo &&
                                     wm.find(hijoUuid, capturedGame) && capturedGame.mapped && !capturedGame.minimized();
      const bool busy = focusedGame || (gameSession && activeWindow.uuid == hijoUuid && !hijoUuid.empty()) ||
                        gameViewerFocused || padBigPicture(activeWindow);
      const std::string activeOutput = !activeWindow.uuid.empty() ? outputOf(activeWindow) : std::string{};
      WindowInfo mediaWindow;
      bool viewerHandlesBack = false;
      if (listen && !busy && !panelOpen && !gameInFront) {
        if (managedVideo && !cerrandoSesion && wm.find(hijoUuid, mediaWindow)) {
          const bool focused = activeWindow.uuid == hijoUuid || activeWindow.pid == (uint32_t)hijo || activeWindow.uuid.empty();
          viewerHandlesBack = focused && mediaWindow.usable();
          if (!focused || !mediaWindow.mapped || mediaWindow.minimized()) mediaWindow = {};
        }
        if (mediaWindow.uuid.empty() && padVideoWindow(activeWindow)) mediaWindow = activeWindow;
      }
      padDesk.video = !mediaWindow.uuid.empty();
      const std::string guideVideoWindow = mediaWindow.uuid;
      const std::string videoOutput = mediaWindow.usable() ? outputOf(mediaWindow) : std::string{};
      const std::string backSource = viewerHandlesBack ? hijoUuid : std::string{};
      if (padDesk.setMediaWindow(std::move(mediaWindow), backSource, hijo)) {
        std::string error;
        if (!ajuste::escribir({}, {}, {{"mando_pastilla", "video-back:" + backSource}}, &error))
          std::fprintf(stderr, "[gamepad] Could not open the video controls: %s\n", error.c_str());
      }
      padDesk.setGameGuideWindow(gameInFront ? activeWindow.uuid : std::string{});
      padDesk.gameInput = gameInFront;
      padDesk.mouse = listen && mouseWanted && !busy && !panelOpen;
      padDesk.depthInputAllowed = listen && !busy && !panelOpen;
      padDesk.applyWindowSize(wm, activeWindow, padDesk.mouse && !managedVideo && !gameInFront);
      const bool guideTapped = padDesk.guide.exchange(0) > 0;
      const bool effectsTapped = padDesk.effects.exchange(0) > 0;
      const bool pointerGuide = !gameSession && !gameInFront && !panelOpen && !viewerHandlesBack && videoOutput.empty();
      const std::string &pointerOutput = padOutput.step(now, listen && pointerGuide &&
          ((padDesk.controlsActive && now - padDesk.lastPad.load() < 45.0) || guideTapped || effectsTapped));
      const auto outputs = wm.outputs();
      const auto pointed = std::find_if(outputs.begin(), outputs.end(), [&](const auto &output) {
        return pointerGuide && !pointerOutput.empty() && output.name == pointerOutput;
      });
      const std::string &deskGuideScreen = pointed != outputs.end() ? pointerOutput : !activeOutput.empty() ? activeOutput : cfg.pantalla;
      const std::string &guideScreen = viewerHandlesBack && !sesionSalida.empty() ? sesionSalida :
                                       !videoOutput.empty() ? videoOutput : deskGuideScreen;
      const std::string &controllerScreen = gameInFront && !activeOutput.empty() ? activeOutput : guideScreen;
      static PadDeskHints padHints;
      static GameGuideOverlay gameGuide;
      const auto gameGuideView = gameInFront ? padDesk.gameGuide.load() : pad::GameGuideView::Hidden;
      const std::string &main3d = deskScreen.empty() ? cfg.pantalla : deskScreen;
      const bool performance = cfg.expSinRed == "si" || cfg.expSinRed == "suelo" || cfg.expSinRed == "imagen";
      padHints.step(padDesk, now, controllerScreen, main3d, hijo, performance,
                    gameGuideView != pad::GameGuideView::Hidden, guideVideoWindow, viewerHandlesBack);
      auto windowOutput = std::find_if(outputs.begin(), outputs.end(), [&](const auto &output) {
        return output.name == activeOutput;
      });
      if (windowOutput == outputs.end() && !activeWindow.uuid.empty()) {
        const padframe::Rect window{activeWindow.x, activeWindow.y, (int)activeWindow.w, (int)activeWindow.h};
        int largest = 0;
        for (auto output = outputs.begin(); output != outputs.end(); ++output) {
          const auto visible = padframe::clipped(window, {output->x, output->y, output->w, output->h});
          if (visible.w * visible.h <= largest) continue;
          largest = visible.w * visible.h;
          windowOutput = output;
        }
      }
      const bool windowSurface = pointerGuide && !managedVideo && !padDesk.kbShown && windowOutput != outputs.end();
      const bool requestPlacement = windowSurface && now < placementUntil && placementTarget == activeWindow.uuid;
      const double lastControllerInput = padDesk.lastPad.load();
      const bool keepPlacement = padDesk.placingWindow && now - lastControllerInput < 45.0 &&
                                 padDesk.otherInputAt < lastControllerInput;
      const bool frameVisible = windowSurface && (padDesk.lead || requestPlacement || keepPlacement);
      const bool typingShade = pointerGuide && padDesk.kbText && !managedVideo && windowOutput != outputs.end();
      const bool placementAllowed = frameVisible && padDesk.mouse && !guideTapped && !effectsTapped;
      const auto &accent = frameVisible && windowOutput->name != padHints.color.output
                              ? windowAccent.step(now, windowOutput->name, main3d, hijo, performance) : padHints.color.tone;
      padWindow.step(wm, padDesk, activeWindow, frameVisible || typingShade ? &*windowOutput : nullptr,
                     windowOutput != outputs.end() && windowOutput->name != main3d,
                     desk && hijo > 0 && windowOutput != outputs.end() && windowOutput->name == deskScreen ? (uint32_t)hijo : 0,
                     typingShade, placementAllowed, requestPlacement, now, accent);
      if (requestPlacement && padDesk.placingWindow) placementUntil = 0.0;
      gameGuide.show(gameGuideView, controllerScreen, padHints.color.tone);
      if ((guideTapped || effectsTapped) && mainHubGuide && !panelOpen && now - panelSeen > 1.0) {
        const bool circular = guideTapped && !effectsTapped;
        const std::string output = gameInFront && !activeOutput.empty() ? activeOutput : guideScreen;
        const bool placement = circular && windowSurface && padDesk.mouse && padCanPlaceWindow(activeWindow);
        padHints.handOffGuide(now);
        const bool videoControls = !gameInFront && (flatPlayback || (effectsTapped && !guideVideoWindow.empty()));
        const pid_t opened = abrirPanel(gameInFront, effectsTapped ? "Effects button" : "central button",
                                        true, output, effectsTapped, videoControls, circular, placement,
                                        gameInFront ? activeWindow.uuid : guideVideoWindow, !gameInFront && !guideVideoWindow.empty());
        if (placement && opened > 0) {
          placementLauncher = opened;
          placementTarget = activeWindow.uuid;
        }
        panelSeen = now;
        padDesk.wheelGuide = false;
      }
    }

    if (hijo > 0) {
      if (!dry && !desk && !forzado && !cerrandoSesion && (!gameOutputPreference.empty() || !placedLaunchWindow.empty())) {
        for (const WindowInfo &w : wm.windows()) {
          if (w.uuid == hijoUuid || !w.active() || !w.usable() || !priorityGame(w)) continue;
          const std::string gameOutput = outputOf(w);
          const bool placed = w.uuid == placedLaunchWindow && gameOutput == placedLaunchOutput;
          if (gameOutput.empty() || (!placed && gameOutput != gameOutputPreference)) continue;
          std::printf("[serve] The selected output %s is in use by a full-screen game\n", gameOutput.c_str());
          salioDePantallaCompleta = cerrandoSesion = true;
          ::kill(hijo, SIGTERM);
          break;
        }
      }
      if (!forzado && !desk) {
        auto control = panelhandoff::takeControl(viewerPanelChannel.get());
        while (control == panelhandoff::Control::WaitForVideoFrame || control == panelhandoff::Control::VideoFrameSubmitted ||
               control == panelhandoff::Control::GameOverlayPlaced) {
          if (control == panelhandoff::Control::GameOverlayPlaced) {
            gameOverlayPlaced = viewerOverGame;
          } else {
            waitingForVideoCover = true;
            videoFrameSubmitted = control == panelhandoff::Control::VideoFrameSubmitted;
          }
          control = panelhandoff::takeControl(viewerPanelChannel.get());
        }
        if (control == panelhandoff::Control::ExitVideo && !cerrandoSesion) {
          salioDePantallaCompleta = true;
          cerrandoSesion = true;
          finishVideo(true);
        } else if (control == panelhandoff::Control::EnterDesktop && cerrandoSesion) {
          if (!cfg.full3d) {
            ::kill(hijo, SIGTERM);
          } else {
            WindowInfo video;
            deskScreen = cfg.pantalla.empty() && wm.find(hijoUuid, video) ? outputOf(video) : cfg.pantalla;
            if (deskScreen.empty()) deskScreen = desk3d::Session::pick({}, false, nullptr);
            returningVideo = hijoUuid;
            if (videoSeFue && !salioDePantallaCompleta && cfg.devolverFull) {
              seFueUuid = hijoUuid;
              seFueDesde = now;
              fullDesde = 0.0;
              fullQuitadas = 0;
              fullAvisado = false;
            }
            restoreVideoStack();
            borrarMarcaVentana();
            desk = forzado = true;
            cerrandoSesion = deskEnding = false;
            hijoUuid.clear();
            hijoApp.clear();
            g_modoVisor.clear();
            videoSeFue = salioDePantallaCompleta = vueltaPendiente = false;
            fueraVideoDesde = paradoDesde = 0.0;
            navegadorAbierto = navegadorAvisado = false;
            estadoNavegador.clear();
            focoJuegoDicho = videoFocusDone = false;
            hijoDesde = now;
            std::printf("[full3d] continuing in the same viewer on %s (PID %ld)\n", deskScreen.c_str(), (long)hijo);
            std::fflush(stdout);
          }
        }
      }
      int st = 0;
      pid_t r = ::waitpid(hijo, &st, WNOHANG);
      if (r == hijo) {
        const bool eraForzada = forzado;   /* the desktop's one was removed on purpose */
        forzado = false;
        if (desk) {
          returningVideo.clear();
          if (!deskScreen.empty()) std::thread([c = deskScreen] { wallpaper::depth(c, false); }).detach();   /* in case it fell: the wallpaper, in 2D again */
          desk = deskEnding = false;
          const bool takeoverFailed = WIFEXITED(st) && WEXITSTATUS(st) == kPanelTakeoverFailed;
          if (!takeoverFailed)
            deskWait = now - hijoDesde >= 20.0 ? 2.0 : std::min(120.0, deskWait * 2.0);
          const bool cleanExit = WIFEXITED(st) && WEXITSTATUS(st) == 0;
          deskAt = now + (cleanExit || takeoverFailed ? 0.5 : deskWait);
        }
        WindowInfo outgoingGame{};
        const bool gameClosed = viewerOverGame && !eraForzada && WIFEXITED(st) && WEXITSTATUS(st) == 0 &&
                                !hijoUuid.empty() && (!wm.find(hijoUuid, outgoingGame) || !outgoingGame.mapped);
        const bool porElUsuario = salioDePantallaCompleta || gameClosed;
        salioDePantallaCompleta = false;
        /* (v1.18) ShaderHub's one that left on its own (the pill's cross, its shortcut, or us when the window left full
           screen): it is not a crash. It counted as one: two crosses in a row and one minute without a pill (Rodolfo's log,
           19:30:50 and 19:31:03: «la sesion se cerro apenas empezo: esperamos un minuto») */
        const bool shaderHubLimpia = g_sesionSin3D && WIFEXITED(st) && WEXITSTATUS(st) == 0;
        focoJuegoDicho = false;
        videoFocusDone = false;
        /* (v1.18) the brake for the game that loses its full screen each time the 3D comes in (frenojuego.h): after two
           short closings in a row it is not launched by itself on that window for a while, and why is said */
        /* (v1.18) this version works: there was a 3D of one minute. install.sh looks at it when storing it
           (tools/versiones.sh) and `spatialhub rollback` only offers without further ado those that have it */
        {
          static bool apuntado = false;
          if (!apuntado && hijoDesde > 0.0 && now - hijoDesde >= 60.0)
            apuntado = true, versiones::apuntarFuncionaba(rutaEstadoOdyssey("funcionaba"));
        }
        if (hijoDesde > 0.0 && !eraForzada) {
          const double espera = freno.cierre(hijoUuid, now - hijoDesde, porElUsuario, isGameApp(hijoApp), now);
          if (espera > 0.0) {
            std::printf("[serve] el juego perdio la pantalla completa al entrar el 3D %d veces seguidas (la ultima"
                        " sesion duro %.1f s): a esa ventana no se le lanza el 3D solo en %.0f s\n",
                        freno.cortasSeguidas, now - hijoDesde, espera);
            std::fflush(stdout);
            mostrarAviso([](std::string &t, std::vector<std::string> &l) {
              t = idioma::tr("El juego sale de pantalla completa");
              l = {idioma::tr("Al entrar el 3D el juego pierde la pantalla completa y el 3D se cierra."),
                   idioma::tr("Ponlo en ventana sin bordes (borderless): así el 3D se queda."),
                   idioma::tr("El 3D no vuelve solo a este juego por un rato.")};
            }, now, 8.0);
          }
        }
        std::printf("[serve] sesion %s terminada (%s)\n", g_sesionSin3D ? "de ShaderHub" : "3D",
                    hijoUuid.empty() ? "el overlay del escritorio" : hijoUuid.c_str());
        g_sesionSin3D = false;
        sesionSalida.clear();
        std::fflush(stdout);
        /* If the session closed because the video left, that window stays noted for a few seconds: it is the one that has
           to be given back to its normal state (why is explained below). Except if it was closed by leaving full screen
           (v1.12): there the full screen was removed by the user, and if they put it back it is to return to the video.
           With the watch armed, whoever left a video, chose another and set it full screen within those 6 s was thrown out
           up to three times («al salir de un video ya no puedo entrar», Rodolfo; their log: «se la quitamos (1/3)»,
           «(2/3)», «(3/3)» at 10:32:03-05). The watch is still there for the video that leaves (the browser says there is
           no video) and for the monitor's change. */
        if (videoSeFue && !hijoUuid.empty() && !porElUsuario) {
          if (seFueUuid != hijoUuid) {   /* if the watch already began when the monitor came back, the count is not restarted */
            seFueUuid = hijoUuid;
            fullDesde = 0.0;
            fullQuitadas = 0;
            fullAvisado = false;
          }
          seFueDesde = now;              /* the 6 s count from when the viewer is gone */
        }
        videoSeFue = false;
        vueltaPendiente = false;
        AtajosGlobales::desactivar();    /* in case the viewer died without releasing the global shortcuts */
        deskKey.letGo();
        deskTried = -100.0;
        for (auto &key : depthKeys) key.letGo();
        depthRetryAt.fill(now);
        /* The video was below everything so that a click did not cover the lattice: when the session ends it goes back to
           its place, otherwise the user is left with the video hidden behind the windows. */
        restoreVideoStack();
        hijo = -1;
        waitingForVideoCover = videoFrameSubmitted = gameOverlayPlaced = false;
        gameHadFocus = false;
        checkPanelFocusUntil = 0.0;
        hijoUuid.clear();
        fueraVideoDesde = 0.0;
        cerrandoSesion = false;
        reafirmadas = 0;          /* the next session starts with its three attempts fresh */
        reacomodoDesde = 0.0;
        avisoChicoHecho = false;
        videoActivaAntes = false;
        pilaDesde = 0.0;
        apilados = 0;
        avisoPilaHecho = false;
        debajoDesde = 0.0;
        debajoAvisado = false;
        otrosDesde = 0.0;
        otrosAvisado = false;
        firmaVideo.clear();
        estadoNavegador.clear();
        paradoDesde = 0.0;
        navegadorAbierto = false;
        navegadorAvisado = false;
        /* Backoff: on changing the panel's mode KWin stirs the video's window and there are moments when it is not listed
           as full screen. If we have just closed a session and launch it again at once, we enter a launch/close loop that
           leaves the monitor flickering. */
        if (eraForzada) {
          /* We removed the desktop's overlay ourselves with the button: it is not an odd death, there is no reason to cool
             anything and the button can put it up again at once. */
          muertesSeguidas = 0;
          enfriadoHasta = now;
        } else if (shaderHubLimpia) {
          /* (v1.18) ShaderHub does not change the monitor: there is no shuffle to wait for. The window stays noted while it
             is still full screen (it is not opened again by itself); on leaving and coming back in, the pill comes out at
             once */
          muertesSeguidas = 0;
          enfriadoHasta = now;
        } else if (gameClosed && cfg.full3d) {
          muertesSeguidas = 0;
          enfriadoHasta = now;
          std::printf("[full3d] game window closed; the desktop can return immediately\n");
        } else if (porElUsuario) {
          /* (v1.12) The video left full screen with the session already settled (outside the panel's mode change): the user
             or the application did it, the viewer did not crash. Before, it counted as a death if the session had lasted
             less than 20 s, and two in a row cost one minute without 3D («ya arranco pero super lento», Rodolfo: two exits
             after 11 and 12 s and the 3D came back after exactly 60 s). Now it does not count as a death. First 1.5 s with
             the full screen watch armed was tried, and it was a loop: the 3D was relaunched right when the watch took the
             browser's full screen away, and the session closed (four turns in their log, 10:18:53-10:19:12). Now after this
             exit the watch is not armed (see above): nothing takes the browser's full screen away, so the loop cannot
             happen, and 3 s are enough. */
          muertesSeguidas = 0;
          enfriadoHasta = now + 3.0;
          /* (v1.18) except with a game that loses it each time the 3D comes in: there it was a loop (the brake, above) */
        } else {
          if (hijoDesde > 0.0 && now - hijoDesde < 20.0) ++muertesSeguidas;
          else muertesSeguidas = 0;
          enfriadoHasta = now + 8.0;
          if (muertesSeguidas >= 2) {
            muertesSeguidas = 0;
            enfriadoHasta = now + 60.0;
            std::printf("[serve] la sesion se cerro apenas empezo: esperamos un minuto antes de volver"
                        " a ofrecer 3D\n");
            std::fflush(stdout);
          }
        }
        hijoDesde = 0.0;
        /* (v1.18) we closed it because «Monitor 3D sin soporte» changed: neither cooling nor counting deaths, and the
           window stops being asked about so that what is below opens for it the session it is now due */
        if (!reofrecerUuid.empty()) {
          preguntadas.erase(reofrecerUuid);
          reofrecerUuid.clear();
          muertesSeguidas = 0;
          enfriadoHasta = now + 1.0;
        }
        // A clean handoff keeps the original snapshot for Full 3D. Otherwise recover any snapshot left behind.
        panelHeldForFull3D = WIFEXITED(st) && WEXITSTATUS(st) == kPanelHeldForFull3D;
        if (!panelHeldForFull3D) {
          viewerPanelChannel.reset();
          devolverPanelHuerfano("la sesion 3D se termino");
        }
        if (gameMove.busy()) muertesSeguidas = 0, enfriadoHasta = now;   /* (v1.55) it closed because the game changes monitor */
      }
    }

    /* The settings window (or `spatialhub ctl desktop on`) can ask for the overlay put up ON THE monitor's DESKTOP,
      without waiting for anyone to go full screen: the panel goes to 3D and the viewer weaves its lattice pattern (the same
      path as `spatialhub test`), so the lattice, the bands and the ramps are seen and tuned with the desktop in front. We do
      NOT capture the monitor's output: our own window would be there and the lattice would weave itself. A second click on
      the button writes `overlay = 0` and removes it; if it is already as asked, we do nothing else. */
    {
      std::map<std::string, double> ordenes;
      std::string modeloCanal;
      std::map<std::string, std::string> palabras;
      if (lectorOrden.cambio(ordenes, modeloCanal, &palabras)) {
        if (palabras.count("atajos")) {
          deskTried = -100.0;
          depthRetryAt.fill(now);
        }
        // The panel and the wheel target the display that owns their surface.
        if (const auto action = palabras.find("depth_comparison"); !primerOrden && !dry && action != palabras.end() &&
            (depthdiag::fromController(action->second) || depthdiag::fromPanel(action->second))) {
          const auto target = depthdiag::requestedOutput(action->second);
          if (hijo <= 0 || (desk && !target.empty() && target != deskScreen)) {
            const auto outputs = wm.outputs();
            const auto focus = padActiveWindow(wm);
            const auto output = depthPreviewOutput(outputs, std::string(target), focus.mapped ? outputOf(focus) : "",
                                                   desk ? deskScreen : cfg.pantalla);
            if (!output.empty() && (hijo <= 0 || output != deskScreen)) {
              if (const auto wanted = depthdiag::requestedState(action->second)) depthPreview.set(output, *wanted);
              else depthPreview.toggle(output);
              hubEstadoDesde = -10.0;   // the settings column reads the new state from the hub file
            }
          }
        }
        // The settings column moves the flat preview's line and its image blend with the viewer's own orders.
        if (const auto blend = palabras.find("depth_blend"); !primerOrden && !dry && blend != palabras.end())
          depthPreview.setImageBlend((float)std::atof(blend->second.c_str()) / 100.0f);
        if (const auto split = palabras.find("ver_mezcla");
            !primerOrden && !dry && split != palabras.end() && depthPreview.visible())
          padDesk.desktopDepthSplit((float)std::atof(split->second.c_str()) / 100.0f);
        if (const auto action = palabras.find("profundidad_compacta");
            !primerOrden && !dry && hijo <= 0 && action != palabras.end()) {
          if (action->second == "ocultar") depthPreview.hide();
          else depthPreview.toggle();
        }
        const auto it = ordenes.find("overlay");
        /* The FIRST time we look at the file when the service starts is not a change: it may bring an old order from when
           the machine was turned off or from a service that is gone. Putting up the desktop's overlay without anyone having
           asked for it in this start would be a surprise (it changes the panel to 3D in the middle of the desk), so the
           first read is let pass. The viewer's numbers are let through: those are applied when the viewer opens, and there
           it does make sense. */
        if (it != ordenes.end() && !primerOrden) {
          const bool quiere = it->second >= 0.5;
          if (quiere && (!forzado || desk)) {
            if (hijo > 0 || panelHeldForFull3D) {
              std::printf("[serve] el overlay del escritorio espera: ya hay una sesion 3D abierta (%s)\n",
                          hijoUuid.empty() ? "sin ventana de video" : hijoUuid.c_str());
              std::fflush(stdout);
            } else if (dry) {
              std::printf("[serve] (dry) habria puesto el overlay del escritorio (patron de trama sin"
                          " video)\n");
              std::fflush(stdout);
            } else {
              /* without a mode and without a uuid: the lattice pattern needs no format and there is no video window to
                 watch; the rest (panel, lens, pill, tracking) is the usual */
              desktopBeams.suspendOutput(cfg.pantalla);
              hijo = spawnViewer(exe, std::string(), std::string(), cfg.red, cfg.cada, redActiva,
                                 cfg.pantalla, redOtra, cfg.rastreo, cfg.suavizado, &cfg, true);
              if (hijo > 0) {
                forzado = true;
                ajuste::registrar("overlay", "0", "1", redActiva, "el boton del overlay (o ctl desktop)");
                hijoDesde = now;
                std::printf("[serve] overlay puesto en el escritorio de %s: patron de trama sin video."
                            " Se quita con el mismo boton, con ESC en la ventana o con `ctl desktop"
                            " quitar`\n", cfg.pantalla.empty() ? "la pantalla del panel" : cfg.pantalla.c_str());
                std::fflush(stdout);
              } else {
                std::fprintf(stderr, "[serve] no se pudo lanzar el overlay del escritorio\n");
                std::fflush(stderr);
              }
            }
          } else if (!quiere && forzado && !desk && hijo > 0) {
            ajuste::registrar("overlay", "1", "0", redActiva, "el boton del overlay (o ctl desktop)");
            std::printf("[serve] quitamos el overlay del escritorio (lo pidio la ventana de ajustes)\n");
            std::fflush(stdout);
            ::kill(hijo, SIGTERM);
          }
        }
        // Remember the preferred path for the next viewer. The current viewer owns its stream.
        const auto ic = palabras.find("camara");
        if (ic != palabras.end() && ic->second != cfg.camara) {
          const std::string previous = cfg.camara;
          cfg.camara = ic->second;
          if (!primerOrden) {
            std::printf("[serve] preferred tracking camera for the next session: %s\n",
                        cfg.camara.empty() ? "automatic" : cfg.camara.c_str());
            std::fflush(stdout);
            ajuste::registrar("camara", previous.empty() ? "-" : previous,
                              cfg.camara.empty() ? "-" : cfg.camara, redActiva, "the settings window");
          }
        }
        primerOrden = false;
      }
    }

    children.tick(now);   /* (2.8.0) the screen savers' keeper and plugins' services (service_children.h) */

    /* (2.0) KDE's side of Full 3D mode (full3d_kde.h): «Slide back» and the animation speed while it is on, given back when it is turned off
       (not when it steps aside for a game) */
    if (!dry) {
      static int kdeSet = -1;
      const bool full3dKde = cfg.full3d && ((desk && hijo > 0) || kdeSet == 1);
      if ((int)full3dKde != kdeSet) {
        kdeSet = full3dKde;
        static bool kdeCan = false, kdeLooked = false;
        if (full3dKde && !kdeLooked) kdeLooked = true, kdeCan = entorno::full3d(entorno::mira());
        if (full3dKde && kdeCan) full3dkde::apply();
        else if (!full3dKde) full3dkde::restore();
      }
    }
    /* (3.0.8) without Full 3D mode: an update nothing holds any more goes in now; one asked for that a 3D session or a game holds
       waits for it to close (PluginUpdateRestart) */
    if (!dry && !(cfg.full3d || desk)) {
      const PluginUpdateRestart::Act act = pluginRestart.due(now, hijo, false, &pluginIds);
      if (act == PluginUpdateRestart::Act::ApplyNow) applyDuePluginUpdates("nothing used it any more");
      else if (act == PluginUpdateRestart::Act::Waits) pluginupdates::markDue(pluginIds, 0, hijo > 0 && pluginupdates::dueOnlyFor((long)hijo) ? "viewer" : "game");
    }
    /* (2.0) Full 3D mode. What it needs of the desktop is looked at once; the monitor and the games, all the time */
    if (!dry && (cfg.full3d || desk)) {
      static const bool possible = entorno::full3d(entorno::mira());
      const desk3d::Display display = full3dDisplay.value_or(desk3d::Display{});
      const std::string &screen = display.connector;
      const int sx = display.x, sy = display.y, sw = display.w, sh = display.h;
      /* at full screen there: the screen is its own. (2.0) Not only a game: «i also pressed fullscreen on a video and it did not detected the
         change to video mode», «I expect the same on that for games on its mode». Any window at full screen on the 3D monitor (not the
         viewer's own, nor an application noted to be ignored) takes Full 3D mode away, and with no session open the usual path takes that
         window: the card or the video's mode, the game's session (a native one too, without steam_app_). When it leaves full screen, Full 3D
         mode comes back */
      WindowInfo takingScreen;
      for (const WindowInfo &w : wm.windows()) {
        if (desk && w.uuid == returningVideo && now - hijoDesde < 1.0) continue;
        const int cx = w.x + (int)w.w / 2, cy = w.y + (int)w.h / 2;
        const bool onDesktop = cx >= sx && cx < sx + sw && cy >= sy && cy < sy + sh;
        bool selectedGame = false;
        if (!onDesktop && w.active() && (w.uuid == placedLaunchWindow || (!gameOutputPreference.empty() && priorityGame(w)))) {
          const std::string output = outputOf(w);
          selectedGame = !output.empty() && (output == gameOutputPreference ||
              (w.uuid == placedLaunchWindow && output == placedLaunchOutput));
        }
        if ((onDesktop || selectedGame) && w.usable() && !(hijo > 0 && (long)w.pid == (long)hijo) &&
            !ignoredApp(w, cfg.ignore) && (takingScreen.uuid.empty() || (w.active() && !takingScreen.active())))
          takingScreen = w;
      }
      const bool ambiguous = !screen.empty() && pantallas::ambiguousLens(screen, knownDisplays);
      const bool desktopAvailable = cfg.full3d && possible && !screen.empty() && !ambiguous;
      const bool wanted = desktopAvailable && takingScreen.uuid.empty();
      const bool desktopMoved = desk && desktopAvailable && screen != deskScreen;
      // Gamescope can replace its startup surface with the game's window. Keep Full 3D through that gap.
      const bool waitingForGame = desktopAvailable && !takingScreen.uuid.empty() && priorityGame(takingScreen) &&
                                  !gameReadyToStart(takingScreen, outputOf(takingScreen), false, now);
      /* the head setting changed while Full 3D mode was on: its viewer opened the camera (or not) when it started, so
         it is relaunched with the new setting. Without this the hub's head controls (recentring, the covers following
         the face) did nothing until the next game or video: measured 6 Dec, 2.6.32. */
      const bool trackingChanged = desk && hijo > 0 && !deskEnding && wanted && !desktopMoved &&
                                   g_viewerTracks != (cfg.rastreo && !g_sesionSin3D);
      if (trackingChanged) {
        deskEnding = true, deskEndingAt = now;
        std::printf("[full3d] head tracking turned %s: relaunching the viewer\n", cfg.rastreo ? "on" : "off");
        std::fflush(stdout);
        ::kill(hijo, SIGTERM);
        hijoDesde = now - 60.0;   /* it is not one that fell */
      } else if (const PluginUpdateRestart::Act act = pluginRestart.due(now, hijo, desk && hijo > 0 && !deskEnding && wanted && !desktopMoved && !gameOnScreen, &pluginIds);
                 act == PluginUpdateRestart::Act::Relaunch) {
        deskEnding = true, deskEndingAt = now;
        std::string names;
        for (const std::string &id : pluginIds) names += (names.empty() ? "" : ", ") + id;
        std::printf("[full3d] the update of %s waits only for the viewer: relaunching the viewer to install it\n", names.c_str());
        std::fflush(stdout);
        pluginupdates::markDue(pluginIds, (long)::time(nullptr), std::string());
        mostrarAviso([names](std::string &t, std::vector<std::string> &l) {
          t = idioma::trf("Actualizando {}…", {names});
          l = {idioma::tr("El visor 3D se cierra y vuelve en un momento.")};
        }, now, 4.0);
        ::kill(hijo, SIGTERM);
        hijoDesde = now - 60.0;   /* it is not one that fell */
      } else if (act == PluginUpdateRestart::Act::ApplyNow) {
        applyDuePluginUpdates("nothing used it any more");
      } else if (act == PluginUpdateRestart::Act::Waits) {
        pluginupdates::markDue(pluginIds, 0, !gameOnScreen && hijo > 0 && pluginupdates::dueOnlyFor((long)hijo) ? "viewer" : "game");
        std::printf("[plugins] an update was asked for but waits: %s\n", gameOnScreen ? "a game is on screen" : !desk ? "a 3D session (not Full 3D) holds it" : "a game holds it");
        std::fflush(stdout);
      } else if (desk && hijo > 0 && deskEnding && now - deskEndingAt > 5.0) {
        /* told to leave and still there: the viewer closes in about a second, so the order was lost. Without asking again,
           Full 3D mode stayed on for ever and no full screen window could take the monitor */
        deskEndingAt = now;
        std::printf("[full3d] the viewer (PID %ld) has not left after 5 s: asking it again\n", (long)hijo);
        std::fflush(stdout);
        ::kill(hijo, SIGTERM);
      } else if (desk && hijo > 0 && (!wanted || desktopMoved) && !deskEnding && (!waitingForGame || desktopMoved)) {
        deskEnding = true, deskEndingAt = now;
        std::printf("[full3d] %s\n", !cfg.full3d ? "turned off" : screen.empty() ? "waiting for a 3D monitor" :
                    ambiguous ? "the 3D monitors cannot be matched to their lenses" : desktopMoved ?
                    ("moving the desktop to " + screen).c_str() : ("the screen is for " + takingScreen.appId).c_str());
        std::fflush(stdout);
        ::kill(hijo, SIGTERM);
        hijoDesde = now - 60.0;   /* it is not one that fell */
      } else if (!desk && wanted && hijo <= 0 && (panelHeldForFull3D || (now >= deskAt && now >= enfriadoHasta)) &&
                 avisoId.empty() && !gameMove.busy()) {
        g_full3d = true;
        desktopBeams.suspendOutput(screen);
        hijo = spawnViewer(exe, std::string(), std::string(), cfg.red, cfg.cada, redActiva, screen, redOtra, cfg.rastreo, cfg.suavizado,
                           &cfg, true, {}, false, false, true, panelHeldForFull3D);
        if (hijo > 0) panelHeldForFull3D = false;
        g_full3d = false;
        if (hijo > 0) {
          forzado = desk = true;
          deskScreen = screen;
          hijoUuid.clear(), hijoApp.clear();
          hijoDesde = now;
          std::printf("[full3d] on, over the desktop of %s\n", screen.c_str());
          std::fflush(stdout);
        }
        deskWaits = false;
      } else if (cfg.full3d && !desk && !deskWaits && (!possible || screen.empty() || ambiguous)) {
        deskWaits = true;
        std::printf("[full3d] %s\n", !possible ? "this desktop cannot do it (see spatialhub environment)" : "there is no 3D monitor: it waits");
        std::fflush(stdout);
      }
    }

    if (panelHeldForFull3D) {
      viewerPanelChannel.reset();
      devolverPanelHuerfano("Full 3D could not take over the display");
      panelHeldForFull3D = false;
    }

    /* No browser stays full screen without a video. Measured on 24/11 at 20:53: the session closed because the video's
       window left full screen and ONE second later Firefox put it back by itself, so the desktop was taken by a full-screen
       page with nothing to watch. We only do it with the window of a session that closed BECAUSE THE VIDEO LEFT: when one
       chooses flat 2D, hands the screen over with Tab or removes the viewer with ESC, the video is still playing and the
       full screen is its own, it is not touched there. Nor do we fight with the browser: three attempts 1.2 s apart within
       the following 6 seconds; if it puts it back after that, it is announced only once and left to it. It is turned off
       with `devolver_fullscreen = no` in serve.conf. */
    if (hijo <= 0) {
      const std::string nombrePanel =
          !cfg.pantalla.empty() ? cfg.pantalla : (hayTarjeta && ov ? ov->outputName() : std::string());
      for (const WindowMonitor::Salida &sal : wm.outputs())
        if (sal.name == nombrePanel && sal.w > 0 && sal.h > 0) { reposoW = sal.w; reposoH = sal.h; }
    }
    if (cfg.devolverFull && !seFueUuid.empty()) {
      WindowInfo v{};
      const bool viva = wm.find(seFueUuid, v) && v.mapped;
      /* Careful: when the session closes the window is ALREADY at its normal size (that is why we closed it), and one
         second LATER the page puts it back. Measured on 24/11 at 20:53 with Firefox and measured again at 22:04 with mpv:
         if one gives up at the first glance because "it is already normal", one never gets to see the page putting it back.
         While the watch lasts we do NOT leave because it is normal: we wait to see whether it is put back. */
      /* v0.73: the watch lasts 6 s and expires even if the window is normal. Before, it only expired on seeing it full
         screen, that is, it stayed armed for ever: measured on 25 Nov, it fired six times minutes later ("sigue a pantalla
         completa despues de 0 intento(s)") when Rodolfo put the video back, and with less than 20 s it would have taken
         away the full screen they had just asked for. Firefox putting it back, which is what this watches, comes one second
         after the closing. */
      const bool yaFuera = now - seFueDesde > 6.0 || fullQuitadas >= 3;
      if (!viva) {
        seFueUuid.clear();     /* the window closed: there is nothing left to give back */
      } else if (!v.fullscreen()) {
        if (yaFuera) seFueUuid.clear();   /* it stayed normal: end of the watch */
      } else if (yaFuera && fullQuitadas == 0) {
        seFueUuid.clear();     /* the user put it after the watch: it is theirs, without a notice */
      } else if (yaFuera) {
        if (!fullAvisado) {
          fullAvisado = true;
          std::printf("[ventana] %s sigue a pantalla completa despues de %d intento(s) y no insistimos"
                      " mas: la pagina se la sigue poniendo ella. En serve.conf puede apagarse con"
                      " devolver_fullscreen = no.\n", seFueUuid.c_str(), fullQuitadas);
          std::fflush(stdout);
        }
        seFueUuid.clear();
      } else if (WindowInfo vj{}; wm.find(seFueUuid, vj) && isGameApp(vj.appId)) {
        std::printf("[ventana] %s es un juego: no se le toca la pantalla completa\n", vj.appId.c_str());
        std::fflush(stdout);
        seFueUuid.clear();
      } else if (now - fullDesde >= 1.2) {
        fullDesde = now;
        ++fullQuitadas;
        std::string e9;
        const bool pudo = wm.setState(seFueUuid, WindowInfo::Fullscreen, false, &e9);
        std::printf("[ventana] el video se fue y la ventana del navegador sigue a pantalla completa:"
                    " se la quitamos (%d/3)%s\n", fullQuitadas,
                    pudo ? "" : ("  El compositor dijo: " + e9).c_str());
        std::fflush(stdout);
      }
    }

    /* If the window manager minimises the viewer's window (Meta+F9, a click in the task bar, a touchpad gesture) the
       lattice disappears, but the monitor stays in 3D mode and nobody can command the pill any more: we bring it back. On
       bringing it back KWin does not activate it (it stays BEHIND the video) and places it on whichever output it pleases:
       that is why we also ask for "on top of everything", full screen and the panel's output. The only minimisation we
       leave alone is ours, Tab's, which the viewer announces by writing ~/.local/state/odysseyvk/entregada with its process
       number. */
    if (hijo > 0) {
      const std::string panelSalida = !sesionSalida.empty() ? sesionSalida :   /* (v1.18) that of ShaderHub's session */
          !cfg.pantalla.empty() ? cfg.pantalla : (hayTarjeta && ov ? ov->outputName() : std::string());
      WindowInfo visor{};
      bool hayVisor = false;
      for (const WindowInfo &w : wm.windows()) {
        if (!hubidentity::isViewerWindow(w.appId, w.title)) continue;   /* the viewer, not the card */
        visor = w;
        /* the task bar and Alt+Tab (v1.02): it is set each time it does not match serve.conf, so a change in the panel is
           valid at once, in the session in progress too */
        {
          std::string e8;
          const bool fueraBarra = (w.states & WindowInfo::SkipTaskbar) != 0;
          if (!desk && !gameOverlayPlaced && fueraBarra == cfg.barraTareas)
            wm.setState(w.uuid, WindowInfo::SkipTaskbar, !cfg.barraTareas, &e8);
        }
        hayVisor = true;
      }
      /* (v1.18) The viewer is born active: when it puts its first frame KWin gives it the focus, and the game, full screen
         and below, is left without it. The viewer gives it back, but it looks every so often from its loop, and Cyberpunk
         was minimised in that gap (MEASURED on 27 Nov: it loses «active» at 18:26:54.65, the viewer gives it back at 55.15
         and it was already minimised). The service wakes up with each window change, so in the session's first seconds it
         is the one that gives it back, as soon as it sees the viewer active. Only when starting: afterwards the pill may
         take the cursor away from the game on purpose (the viewer activates itself) and the service does not know about
         that */
      if (hayVisor && viewerOverGame && hijoDesde > 0.0 && now - hijoDesde < 4.0 && visor.active() && now - focoJuegoT >= 0.1 &&
          !visorTieneElCursor()) {
        WindowInfo jg{};
        if (wm.find(hijoUuid, jg) && jg.mapped && !jg.active()) {
          focoJuegoT = now;
          std::string e9;
          if (jg.minimized()) wm.setState(hijoUuid, WindowInfo::Minimized, false, &e9);
          const bool pudo = wm.setState(hijoUuid, WindowInfo::Active, true, &e9);
          wm.flush();
          if (!focoJuegoDicho) {
            focoJuegoDicho = true;
            std::printf("[ventana] el visor nacio activo: el foco vuelve al juego a los %.2f s de la sesion%s%s%s\n", now - hijoDesde,
                        jg.minimized() ? " (y se le saca de minimizado)" : "", pudo ? "" : ": no se pudo, ", pudo ? "" : e9.c_str());
            std::fflush(stdout);
          }
        }
      }
      // Keep the keyboard with the source after the cover is in place. YouTube can also recover it
      // after the viewer receives a click. A different active window may be a deliberate focus change.
      const bool keepVideoFocus = cfg.videoFocus && cfg.atajosGlobales != "no" && cfg.atajosGlobales != "0";
      if (hayVisor && keepVideoFocus && !desk && !viewerOverGame && !g_sesionSin3D && !cerrandoSesion &&
          !waitingForVideoCover && visor.active() && now >= nextVideoFocusAt) {
        WindowInfo vd{};
        const bool initialFocus = !videoFocusDone && hijoDesde > 0.0 && now - hijoDesde < 8.0;
        if (wm.find(hijoUuid, vd) && vd.mapped && !vd.active() && !vd.minimized() && (vd.states & WindowInfo::KeepBelow) &&
            (initialFocus || (vd.fullscreen() && videoprofile::youtubeTitle(vd.title))) && !visorTieneElCursor()) {
          nextVideoFocusAt = now + 0.5;
          std::string e9;
          const bool restored = wm.setState(hijoUuid, WindowInfo::Active, true, &e9);
          videoFocusDone = true;
          std::printf("[ventana] %s at %.2f s of the session%s%s\n",
                      initialFocus ? "the keyboard goes to the video" : "returning video focus from the viewer",
                      now - hijoDesde, restored ? "" : ": could not, ", restored ? "" : e9.c_str());
          std::fflush(stdout);
        }
      }
      if (hayVisor) {
        std::string marca;
        bool nuestra = readSmallFile(rutaEstadoOdyssey("entregada"), marca);
        if (nuestra) {
          /* the notice is only valid while the process that wrote it is still alive: a slammed door halfway cannot leave
             the hub with the window hidden for ever */
          const long pid = std::atol(marca.c_str());
          nuestra = hubidentity::ownsProcess(pid);
        }
        if (visor.minimized() && !nuestra) {
          escribirMarcaVentana("oculta", now);   /* the viewer stops drawing while it is hidden */
          if (now - intentoAparecer >= 2.0) {
            intentoAparecer = now;
            std::string e3;
            const bool pudo = wm.setState(visor.uuid, WindowInfo::Minimized, false, &e3);
            /* without activating it (it is not in this protocol) KWin places it behind the video: fixed on top */
            if (!gameOverlayPlaced) wm.setState(visor.uuid, WindowInfo::KeepAbove, true, &e3);
            /* and back to ITS output, full screen: if it is left on the other monitor the lattice does not match pixel by
               pixel and the panel comes out with broken graphics. (2.4.1) Not Full 3D mode's, which places itself (see below) */
            if (!desk && !gameOverlayPlaced && !visor.fullscreen()) wm.setState(visor.uuid, WindowInfo::Fullscreen, true, &e3);
            if (!gameOverlayPlaced && !panelSalida.empty() && !wm.sendToOutput(visor.uuid, panelSalida, &e3) && !avisoEncimaHecho) {
              avisoEncimaHecho = true;
              std::printf("[ventana] %s\n", e3.c_str());
            }
            /* With a game in EXCLUSIVE full screen this happens over and over: KWin puts the active full-screen window in
               its top layer, above even those with «fixed on top», and the viewer cannot be activated (it would take the
               keyboard and the mouse away from the game). MEASURED with Cyberpunk and with gamescope (26 Nov 00:22): the
               viewer brought back twice per session and the game always in front. The way out is for the game to go
               borderless: the card says so. (1.98) Not from here any more: the viewer can be sent behind for other reasons
               with a borderless game, and the card came out over a 3D that was seen (Rodolfo: «si el juego no tapa el 3d no
               muestres el de tapa el 3d»). Once it is back, the stacking order says whether the game is really above it */
            if (viewerOverGame && visorEscondidas >= 0) ++visorEscondidas;
            if (!avisoAparecerHecho) {
              avisoAparecerHecho = true;
              std::printf("[ventana] %s\n", pudo
                  ? "el gestor de ventanas minimizo el visor: la devolvemos por encima del video y en la"
                    " salida del panel. Para estar aparte usa Tab (y ESC para salir del todo)"
                  : ("el visor esta minimizado y el compositor no lo devolvio: " + e3).c_str());
              std::fflush(stdout);
            }
          }
        } else {
          /* And the other way round: if the video is no longer where it should be, the lattice stops making sense on top of
             whatever is seen now. The hub takes some 2.5 s to decide the closing (so as not to close over a blink), and in
             that gap bands were seen over the desktop: with the hidden mark the viewer stops weaving at once and, if the
             video comes back, we put "visible" again and it goes on as if nothing had happened. */
          escribirMarcaVentana(fueraVideoDesde > 0.0 ? "oculta" : "visible", now);
          avisoAparecerHecho = false;
          /* (v1.17) The active full-screen video goes up to KWin's layer of the active ones, above the viewer's «fixed on
             top» (a click on the browser, as the mouse goes through the viewer outside the pill). Until 1.17 the viewer
             minimised itself on losing the focus (GLFW's auto-iconify) and it was given back above: its swapchain and its
             capture were redone (the image «se recargaba») and Firefox paused the video, and it also happened on opening or
             closing the panel. MEASURED in a separate KWin with a GLFW window like the viewer's: with auto-iconify, opening
             the panel minimises it and on closing it the focus goes to the video, which ends up on top; without it, the
             viewer is not minimised and the focus comes back to it. This case remains: with a video the focus is given back
             to the viewer; with a game it is not (it would take the keyboard and the mouse away from it), and if it covers
             it for 2 s it is announced as before */
          if (!nuestra && !waitingForVideoCover) {
            WindowInfo vid;
            bool tapado = false, seen = false;   /* `seen`: the stacking order came and has both windows */
            if (wm.find(hijoUuid, vid) && vid.active() && vid.fullscreen() && !vid.minimized()) {
              std::vector<std::string> orden;
              tapado = true;
              if (wm.stackingOrder(&orden, nullptr)) {
                const auto pv = std::find(orden.begin(), orden.end(), visor.uuid), pj = std::find(orden.begin(), orden.end(), vid.uuid);
                if (pv != orden.end() && pj != orden.end()) tapado = pj > pv, seen = true;
              }
            }
            /* (1.98) a game: only when it is SEEN above the viewer for 2 s in a row. Before, without the stacking order (the compositor
               does not always finish sending it) it was taken as covering, and the card came out over a 3D that was seen */
            if (!tapado || (viewerOverGame && !seen)) {
              tapadoDesde = 0.0;
            } else {
              if (tapadoDesde <= 0.0) tapadoDesde = now;
              if (viewerOverGame) {
                if (now - tapadoDesde >= 2.0 && visorEscondidas >= 0) {
                  std::printf("[ventana] the game has been above the viewer for %.1f s (sent behind %d time(s)): «El juego tapa el 3D»\n",
                              now - tapadoDesde, visorEscondidas);
                  std::fflush(stdout);
                  visorEscondidas = -1;
                  /* (v1.12) it closes by itself after 4 s, with the count on the button (Rodolfo: «autoclose this game covers the
                     3d warning, 4 second countdown») */
                  mostrarAviso([](std::string &t, std::vector<std::string> &l) {
                    t = idioma::tr("El juego tapa el 3D");
                    l = {idioma::tr("A pantalla completa exclusiva el escritorio pone al juego sobre el visor."),
                         idioma::tr("Ponlo en ventana sin bordes (borderless): así el 3D se ve encima."),
                         idioma::tr("Con gamescope igual: también tiene que ir sin bordes.")};
                  }, now, 4.0);
                }
              } else if (now - intentoFoco >= 0.5 && (!keepVideoFocus || !videoprofile::youtubeTitle(vid.title))) {
                // The stacking repair below keeps YouTube visible while the browser has the keyboard.
                intentoFoco = now;
                std::string e4;
                const bool pudo = wm.setState(visor.uuid, WindowInfo::Active, true, &e4);
                wm.flush();
                if (!avisoFocoHecho) {
                  avisoFocoHecho = true;
                  std::printf("[ventana] el video quedo activo encima del visor: %s\n",
                              pudo ? "se le devuelve el foco al visor (sin minimizarlo)" : ("no se pudo: " + e4).c_str());
                  std::fflush(stdout);
                }
              }
            }
          }
          /* in case the compositor lost the "on top" or the "full screen" when repositioning the window. (2.4.1) Full 3D mode's is never at
             full screen: it goes over the desktop as an on screen display, where Plasma puts it (vkview.cpp, placeOverDesktop), and this
             asked for it every 5 s. MEASURED on 2 Dec with the session started from the CRT: KWin made it full screen while it still had it
             there, 1920x1440, and Plasma's place took it over DP-4 with that size: the whole desktop squeezed into three quarters of the
             width (Rodolfo: «se abrió así») */
          if (!gameOverlayPlaced && !visor.minimized() && now - intentoEncima >= 5.0 &&
              (!(visor.states & WindowInfo::KeepAbove) || (!desk && !visor.fullscreen()))) {
            intentoEncima = now;
            std::string e3;
            if (!desk && !visor.fullscreen()) wm.setState(visor.uuid, WindowInfo::Fullscreen, true, &e3);
            if (!wm.setState(visor.uuid, WindowInfo::KeepAbove, true, &e3) && !avisoEncimaHecho) {
              avisoEncimaHecho = true;
              std::printf("[ventana] el compositor no quiso poner el visor por encima: %s\n", e3.c_str());
              std::fflush(stdout);
            }
          }
        }
      }
      if (gameOverlayPlaced && hayVisor && !waitingForVideoCover && !cerrandoSesion) {
        WindowInfo game;
        if (wm.find(hijoUuid, game) && game.usable()) {
          if (gameHadFocus && !game.active()) checkPanelFocusUntil = now + 0.3;
          gameHadFocus = game.active();
          if (!gameHadFocus && now < checkPanelFocusUntil && !visorTieneElCursor()) {
            for (const auto &window : wm.windows()) {
              if (!window.active()) continue;
              checkPanelFocusUntil = 0.0;
              if (panelSalida.empty() || window.appId != "org.kde.plasmashell" || outputOf(window) != panelSalida) break;
              constexpr int dockType = 2;   // KWin's NETWM Dock type. A launcher or an applet can take focus normally.
              const int type = wm.windowType(window.uuid);
              std::printf("[focus] Plasma took focus from the game on %s (window type %d)\n", panelSalida.c_str(), type);
              if (type != dockType) break;
              wm.waitAndDispatch(0);
              WindowInfo dock;
              if (wm.find(window.uuid, dock) && dock.active() && wm.find(hijoUuid, game) && game.usable() && !game.active() &&
                  wm.setState(hijoUuid, WindowInfo::Active, true)) {
                std::printf("[focus] Returning focus from the Plasma dock to the fullscreen game\n");
                std::fflush(stdout);
              }
              break;
            }
          }
        } else {
          gameHadFocus = false;
          checkPanelFocusUntil = 0.0;
        }
      }
      if (gameOverlayPlaced && hayVisor && waitingForVideoCover && videoFrameSubmitted && !cerrandoSesion &&
          !visor.minimized() && now - pilaDesde >= 0.05) {
        pilaDesde = now;
        WindowInfo game;
        std::vector<std::string> order;
        if (wm.find(hijoUuid, game) && game.usable() &&
            visor.x == game.x && visor.y == game.y && visor.w == game.w && visor.h == game.h &&
            wm.stackingOrder(&order)) {
          const auto gameAt = std::find(order.begin(), order.end(), game.uuid);
          const auto overlayAt = std::find(order.begin(), order.end(), visor.uuid);
          if (gameAt < overlayAt && overlayAt != order.end() &&
              panelhandoff::notify(viewerPanelChannel.get(), panelhandoff::Control::VideoCoverReady)) {
            waitingForVideoCover = videoFrameSubmitted = false;
            std::printf("[transition] Game overlay covers the source without lowering the fullscreen game\n");
            std::fflush(stdout);
          }
        }
      }
      /* Stacking is the other half of "on top", and it was the one that broke with a click: KWin brings to the front the
         full-screen window that gets the focus. If the user touches the video (YouTube's time bar) the browser recovers the
         focus and covers the lattice, the screen is seen in 2D again and "it starts looking bad". Measured with `ctl
         apilamiento` (from bottom to top): with the video active the viewer goes down from 11 to 10 keeping its KeepAbove,
         and no combination of the viewer's KeepAbove / full screen brings it back up; this protocol
         (plasma-window-management, rev 21) has no "raise" or "activate" request, so there is no way to bring the viewer to
         the front. What does work, measured: putting the VIDEO with KeepBelow. There the video ends up in position 1 of the
         stack, the viewer in 11, and activating the video again no longer brings it above the viewer. When the session ends
         we take it off. */
      if (!gameOverlayPlaced && hayVisor && !cerrandoSesion && !restoringStack && (!waitingForVideoCover || videoFrameSubmitted)) {
        WindowInfo foco{};
        const bool videoVivo = wm.find(hijoUuid, foco) && foco.mapped;
        if (videoVivo && !(foco.states & WindowInfo::KeepBelow) && now - debajoDesde >= 1.0) {
          debajoDesde = now;
          std::string e5;
          if (!temporarilyLower(foco, now, &e5) && !avisoPilaHecho) {
            avisoPilaHecho = true;
            std::printf("[ventana] el compositor no quiso dejar el video por debajo del visor: %s\n",
                        e5.c_str());
            std::fflush(stdout);
          } else if (!debajoAvisado) {
            debajoAvisado = true;
            std::printf("[ventana] el video pasa por debajo del visor: un click en el video (la barra de"
                        " tiempos) ya no tapa la trama\n");
            std::fflush(stdout);
          }
        }
        // Lower other windows so clicks through the viewer reach the video. Check again for newly opened windows.
        if (videoVivo && (foco.states & WindowInfo::KeepBelow) && now - otrosDesde >= 5.0) {
          otrosDesde = now;
          const int hechas = bajarDemas(now);
          if (hechas > 0 && !otrosAvisado) {
            otrosAvisado = true;
            std::printf("[ventana] %d ventana(s) mas pasaron por debajo del visor: asi el click que el"
                        " visor deja pasar llega al video y no a otra ventana. Las devolvemos al"
                        " terminar la sesion.\n", hechas);
            std::fflush(stdout);
          }
        }
        if (waitingForVideoCover && videoVivo && (foco.states & WindowInfo::KeepBelow) &&
            panelhandoff::notify(viewerPanelChannel.get(), panelhandoff::Control::VideoCoverReady)) {
          waitingForVideoCover = videoFrameSubmitted = false;
          std::printf("[transition] Video window covered before enabling 3D\n");
          std::fflush(stdout);
        }
        /* The net: if in spite of that the compositor put the video above the viewer, we put it below again (removing and
           setting it: resending the same state does nothing) and check. */
        const bool focoMovido = videoVivo && foco.active() && !videoActivaAntes;
        videoActivaAntes = videoVivo && foco.active();
        if ((focoMovido || now - pilaDesde >= 5.0) && now - pilaDesde >= 0.5) {
          pilaDesde = now;
          std::vector<std::string> pila;
          std::string e5;
          if (wm.stackingOrder(&pila, &e5)) {
            int lugarVisor = -1, lugarVideo = -1;
            for (size_t i = 0; i < pila.size(); ++i) {
              if (pila[i] == visor.uuid) lugarVisor = (int)i + 1;
              else if (pila[i] == hijoUuid) lugarVideo = (int)i + 1;
            }
            if (lugarVisor > 0 && lugarVideo > 0 && lugarVisor < lugarVideo && loweredWindows.count(hijoUuid)) {
              wm.setState(hijoUuid, WindowInfo::KeepBelow, false, &e5);
              ++apilados;
              if (!wm.setState(hijoUuid, WindowInfo::KeepBelow, true, &e5)) {
                if (!avisoPilaHecho) {
                  avisoPilaHecho = true;
                  std::printf("[ventana] el video tapa la trama y el compositor no quiso meterlo debajo:"
                              " %s\n", e5.c_str());
                  std::fflush(stdout);
                }
              } else if (apilados <= 3 || apilados % 20 == 0) {
                std::printf("[ventana] el video se habia puesto encima del visor (visor en %d de %zu,"
                            " video en %d): lo volvemos a meter debajo\n", lugarVisor, pila.size(),
                            lugarVideo);
                std::fflush(stdout);
              }
            }
          } else if (!avisoPilaHecho) {
            avisoPilaHecho = true;
            std::printf("[ventana] %s\n", e5.c_str());
            std::fflush(stdout);
          }
        }
      }
      /* The other side of the lattice is the video, and the video's full screen is lost for two reasons that have to be
         treated differently:
         - The panel's mode change. KWin drops the video window's full screen and leaves it shrunk and shifted. Measured
           window by second with `ctl windows`: in 2D it is at 0,0 2560x1440, and when the session starts it goes to 640,360
           without the state. In the real session the flow kept arriving at 2560x1440 while the panel was at 3840x2160, that
           is, the video did not cover the canvas and the lattice looked bad. Our own mode change causes that, so we give it
           back to the video.
         - The user, who leaves the video (ESC, changing tabs, minimising, closing the window). There the window ends up
           without full screen and does not come back: leaving the video is the off button, and we send SIGTERM to the
           viewer so that it leaves through the front door (it gives the panel back to 2D, turns the lens and the scaler
           off). Before, we fought with this and the session did not close.
         What tells them apart is the clock: while the session is young (the seconds of the mode change's shuffle) we insist
         on full screen; with the session settled, if the video lacks the state or does not cover the panel's output, we
         close the session. */
      if (!hijoUuid.empty()) {
        WindowInfo video{};
        const char *motivo = nullptr;
        double paciencia = 1.5;   /* how long the sign has to last before closing */
        const bool asentada = hijoDesde > 0.0 && now - hijoDesde >= 12.0;
        /* Full screen is only put back while our mode change lasts. v0.73, measured on 25 Nov in 20 sessions: what the mode
           change does to the video's window ends 2 s after launching the session, and not once did it take the state away.
           The day's only putting back (09:04:19, an 11 s session) was Rodolfo leaving the video: we put it back and the
           browser ended up full screen without a video, with the lattice on top for another 7 s. After 5 s, losing the
           state is leaving the video and closes the session. */
        const bool enCambioDeModo = hijoDesde > 0.0 && now - hijoDesde < 5.0;
        int sx = 0, sy = 0, sw = 0, sh = 0;
        bool salidaVista = false;
        for (const WindowMonitor::Salida &s : wm.outputs()) {
          if (s.name != panelSalida || s.w <= 0 || s.h <= 0) continue;
          sx = s.x; sy = s.y; sw = s.w; sh = s.h; salidaVista = true;
          break;
        }
        if (vueltaPendiente && cerrandoSesion && salidaVista && sw == reposoW && sh == reposoH) {
          /* the monitor is already as always: the full screen we left set on closing is unneeded. It does not wait for the
             viewer to finish dying (half a second more of a full-screen window in sight). */
          vueltaPendiente = false;
          seFueUuid = hijoUuid;
          seFueDesde = now;
          fullDesde = 0.0;
          fullQuitadas = 0;
          fullAvisado = false;
        }
        if (!wm.find(hijoUuid, video) || !video.mapped) {
          motivo = "la ventana del video ya no esta";
          paciencia = FrenoJuego::missingWindowWait(g_sesionSin3D, !cfg.full3d || viewerOverGame, !enCambioDeModo);
        }
        else if (video.minimized()) {
          if (videoMinimizadaDesde == 0.0) videoMinimizadaDesde = now;
          /* (v1.18) The game that is minimised because the pill took its cursor away (the viewer becomes the active window
             and one in exclusive full screen is minimised on losing the focus) has not left: the count does not run while
             the viewer has the cursor. MEASURED on 28 Nov with Cyberpunk: shortcut at 09:11:15.68, settings panel open at
             18.45 and the 3D closed because of this at 23.38, with the panel in use; and again at 09:11:44. On giving the
             cursor back the viewer unminimises it; if it stays like that, the 6 s count from then on */
          if (isGameApp(video.appId) && visorTieneElCursor()) {
            videoMinimizadaDesde = now;
            static std::set<std::string> avisados;
            if (avisados.insert(video.appId).second) {
              std::printf("[ventana] %s se minimizo al quitarle el cursor la pastilla: el 3D sigue con el ultimo cuadro hasta que"
                          " vuelva (en ventana sin bordes no se minimiza)\n", video.appId.c_str());
              std::fflush(stdout);
              if (hayTarjeta && ov)
                mostrarAviso([](std::string &t, std::vector<std::string> &l) {
                  t = idioma::tr("El juego se minimiza al perder el foco");
                  l = {idioma::tr("Mientras usas la pastilla o el panel se queda la última imagen; al volver, sigue."),
                       idioma::tr("En ventana sin bordes (borderless) no se minimiza.")};
                }, now, 4.0);
            }
          }
          if (!isGameApp(video.appId) || now - videoMinimizadaDesde >= 6.0) motivo = "la ventana del video esta minimizada";
        } else {
          videoMinimizadaDesde = 0.0;
          const std::string firma = WindowInfo::stateList(video.states) + " " +
                                    std::to_string((int)video.x) + "," + std::to_string((int)video.y) +
                                    " " + std::to_string((int)video.w) + "x" + std::to_string((int)video.h);
          if (!firmaVideo.empty() && firma != firmaVideo) {
            /* each change of the video's window is noted with its clock: that way it is seen who caused it (our mode
               change, the compositor, or the player itself) */
            std::printf("[ventana] video: %s -> %s  (sesion de %.0f s)%s\n", firmaVideo.c_str(),
                        firma.c_str(), hijoDesde > 0.0 ? now - hijoDesde : 0.0,
                        asentada ? "" : ", sesion joven");
            std::fflush(stdout);
          }
          firmaVideo = firma;
          const bool sinEstado = !video.fullscreen();
          /* the 3D changed the panel's logical size: only then can KWin have moved the window. Without that change (v0.76),
             losing full screen is always the user leaving. (v1.18) Nor in a ShaderHub session: it does not touch the
             monitor, and besides the arithmetic always came out as yes on the second monitor (its size was compared with
             the 3D monitor's resting one). Rodolfo: «shaderhub da problemas entrando y saliendo de su modo en el segundo
             monitor»; their log of 29 Nov at 19:30:40: they leave the video, «queda a pantalla completa un instante», the
             window stays full screen and the pill comes back after 3 s */
          const bool cambioPanel = !g_sesionSin3D && reposoW > 0 && salidaVista && (sw != reposoW || sh != reposoH);
          /* "chica" = the window keeps the size the output had in 2D. It is the case most often seen after our mode change:
             the flow arrived at 2560x1440 with the panel at 3840x2160. */
          const bool chica = salidaVista && ((int)video.w < sw || (int)video.h < sh);
          /* We do NOT take the video's full screen away to enlarge it. Before, if the video had the state set but still
             measured what the output measured in 2D, we took it away and put it back so that KWin stretched it again.
             Measured at 03:38 with the browser: that coming and going makes the browser LEAVE the full-screen video, that
             is, the page goes back to the small player inside the tab and the lattice is seen over the whole page. The old
             notice confirms it: "(2560x1440 en una salida de 3840x2160, pantalla completa si): lo reacomodamos (1/8)" right
             before it looked like that. With the state set nothing has to be touched: KWin already has it full screen and,
             after our mode change, the new size arrives by itself (measured: the browser's flow went from 2560x1440 to
             3840x2160 seven seconds into the session). Meanwhile the lattice is stretched: it looks somewhat less sharp,
             but not broken and it does not break the video. */
          /* With a BROWSER its full screen is not put back (v0.75). When KWin takes it away on changing the monitor, the
             browser already let go of the video (it went back to its slot in the page), and if we put it ourselves it ends
             up in ITS OWN full screen, F11's: the lattice is woven over the page, the video's button has to be pressed
             again and then ESC no longer gets out of there (what Rodolfo told on 25 Nov: «al salir del video se quedaba la
             ventana en el modo 3D»). The session is closed cleanly, it is announced and on putting the video full screen
             again it starts well, because on closing we leave the window as KWin has to remember it (see below). If within
             three minutes it happens again with the same window, that was not enough: there it is put back, as before, so
             as not to leave the user without 3D. */
          static const char *kNavegadores[] = {"firefox", "zen", "chrom", "brave", "epiphany", "midori",
                                               "edge", "vivaldi", "opera", "librewolf", "floorp"};
          bool esNavegadorVideo = false;
          for (const char *nav : kNavegadores)
            if (strLower(video.appId).find(nav) != std::string::npos) esNavegadorVideo = true;
          const bool yaPaso = caidaUuid == hijoUuid && now - caidaHora < 180.0;
          if (enCambioDeModo && cambioPanel && !cerrandoSesion && sinEstado && esNavegadorVideo && !yaPaso && reafirmadas == 0) {
            caidaUuid = hijoUuid;
            caidaHora = now;
            motivo = "el escritorio saco al video de pantalla completa al cambiar el monitor";
            videoSeFue = true;
            paciencia = 0.0;
            std::printf("[ventana] %s: con un navegador no se la reponemos (quedaria en la pantalla completa"
                        " de F11, con la trama sobre la pagina). Cerramos y avisamos: al volver a poner el"
                        " video a pantalla completa arranca bien\n", motivo);
            std::fflush(stdout);
            /* (v1.18) with OdysseyVK's card (and translated); without a layer or with another card, the earlier
               notification */
            auto texto = [](std::string &t, std::vector<std::string> &l) {
              t = idioma::tr("El 3D no llegó a empezar");
              l = {idioma::tr("Al cambiar el monitor, el escritorio sacó el vídeo de pantalla completa."),
                   idioma::tr("Vuelve a ponerlo a pantalla completa y ya entra.")};
            };
            if (hayTarjeta && ov && !ov->askVisible()) {
              mostrarAviso(texto, now, 10.0);
            } else {
              static Notifier avisoCaida;
              static bool avisoCaidaAbierto = false;
              if (!avisoCaidaAbierto) avisoCaidaAbierto = avisoCaida.open(nullptr);
              std::string t;
              std::vector<std::string> l;
              texto(t, l);
              if (avisoCaidaAbierto) avisoCaida.send("odysseyvk-caida", t, l[0] + " " + l[1], {}, nullptr);
            }
          } else if (enCambioDeModo && cambioPanel && !cerrandoSesion && sinEstado && reafirmadas < 3 && now - reacomodoDesde >= 0.6) {
            reacomodoDesde = now;
            ++reafirmadas;
            std::string e4;
            const bool pudo = wm.setState(hijoUuid, WindowInfo::Fullscreen, true, &e4);
            if (reafirmadas == 1 || reafirmadas == 3 || !pudo)
              std::printf("[ventana] el cambio de modo dejo al video sin pantalla completa (%ux%u en una"
                          " salida de %dx%d): se la devolvemos (%d/3)%s. Si el video volvio a su"
                          " reproductor dentro de la pagina, volvé a ponerlo a pantalla completa.\n",
                          (unsigned)video.w, (unsigned)video.h, sw, sh, reafirmadas,
                          pudo ? "" : ("  El compositor dijo: " + e4).c_str());
            std::fflush(stdout);
            fueraVideoDesde = 0.0;   /* we cause this ourselves, it is not leaving the video */
          } else if (!asentada && chica && now - hijoDesde >= 2.5 && !avisoChicoHecho) {
            avisoChicoHecho = true;  /* announce it once: the window is not touched */
            std::printf("[ventana] el video todavia esta a %ux%u en una salida de %dx%d despues del cambio"
                        " de modo: la trama se estira un poco mientras la ventana vuelve a llenar la"
                        " salida. No le tocamos la pantalla completa, porque eso saca al video de su"
                        " propio modo a pantalla completa.%s\n",
                        (unsigned)video.w, (unsigned)video.h, sw, sh,
                        " Ctrl+Shift+1 sale del 3D si lo queres ver.");
            std::fflush(stdout);
          } else if ((!enCambioDeModo || !cambioPanel) && sinEstado) {
            motivo = "la ventana del video salio de pantalla completa";
            /* the video left by itself: the window need not stay full screen. (v1.18) With a game it is noted on closing
               (below): if within its margin it goes back to full screen, it did not leave */
            if (!isGameApp(hijoApp)) videoSeFue = true;
            /* A shorter wait than before: the lattice is already removed at once with the hidden mark, and while the
               session is still open the panel is in 3D mode over a 2D desktop. v0.63: 1.2 -> 0.4 s. Measured on 25 Nov
               07:24: Firefox left full screen at 07.09 and the panel did not go back to 2D until 08.77, and 1.2 s of that
               was this wait. The false exits that called for it are those of the start (our mode change), and this branch
               only runs with the session already settled; 0.4 s are two turns of the loop (200 ms).
               (v1.18) With a game, 3 s: a Wine one that comes back from being minimised goes through a window before
               recovering full screen. MEASURED on 27 Nov with Cyberpunk: 2554x1408 from 18:26:55.71 to 56.80 and from
               18:27:03.21 to 04.31 (1.1 s both times), and after 0.4 s the 3D was already closed. Meanwhile the viewer does
               not weave (the hidden mark) and, if it comes back, it goes on */
            const bool stableDesktop = g_sesionSin3D || (!cfg.full3d && !enCambioDeModo);
            paciencia = isGameApp(hijoApp) ? 3.0 : stableDesktop ? 0.2 : 0.4;
          } else if (asentada && chica && !avisoChicoHecho) {
            avisoChicoHecho = true;   /* we no longer insist: we announce it once and let it be watched */
            std::printf("[ventana] el video sigue a %ux%u en una salida de %dx%d: la trama no va a ser"
                        " pixel a pixel. Volvé a poner pantalla completa en la aplicación.\n",
                        (unsigned)video.w, (unsigned)video.h, sw, sh);
            std::fflush(stdout);
          } else if (asentada && salidaVista) {
            const int cx = video.x + (int)video.w / 2, cy = video.y + (int)video.h / 2;
            if (cx < sx || cx >= sx + sw || cy < sy || cy >= sy + sh)
              motivo = "la ventana del video se fue de la salida del panel";
            paciencia = 1.2;
          }
        }
        if (motivo) {
          if (fueraVideoDesde <= 0.0) fueraVideoDesde = now;
          if (!cerrandoSesion && now - fueraVideoDesde >= paciencia && hijo > 0) {
            cerrandoSesion = true;
            /* (v1.12) if leaving full screen closes it, there is no wait on collecting it */
            salioDePantallaCompleta = std::strcmp(motivo, "la ventana del video salio de pantalla completa") == 0;
            if (salioDePantallaCompleta) videoSeFue = true;
            if (g_sesionSin3D)
              std::printf("[ventana] %s (%s): cerramos la sesion de ShaderHub (la ventana se queda como esta)\n", motivo, hijoUuid.c_str());
            else
              std::printf("[ventana] %s (%s): closing the 3D video session\n",
                          motivo, hijoUuid.c_str());
            std::fflush(stdout);
            /* a game whose window disappears a few seconds after going into 3D: most likely it crashed (v1.00). It is
               announced with what usually fixes it. (v1.17) Before, it was valid up to 5 minutes and it also came out on
               closing the game by hand (Rodolfo, with the «se cerró a los 112 s» card: «que esto solo se abra a los pocos
               segundos, como para crashes»); the crash it announces, that of exclusive full screen on changing mode, is at
               the beginning: 20 s */
            constexpr double kCaidaHasta = 20.0;
            if (isGameApp(hijoApp) && std::string(motivo) == "la ventana del video ya no esta" && hijoDesde > 0.0 && now - hijoDesde < kCaidaHasta) {
              const std::string segundos = std::to_string((long)std::lround(now - hijoDesde));
              mostrarAviso([segundos](std::string &t, std::vector<std::string> &l) {
                t = idioma::trf("El juego se cerró a los {} s de entrar en 3D", {segundos});
                l = {idioma::tr("Si se cayó, ábrelo en ventana sin bordes (borderless) y vuelve a probar."),
                     idioma::tr("A pantalla completa exclusiva choca con el visor al cambiar de modo."),
                     idioma::tr("Para dejarlo en 2D, cambia su interruptor en la pestaña Juegos.")};
              }, now);
            }
            /* KWin keeps, for each configuration of screens, how each window was, and on going back to that configuration
               it puts it back (v0.75). Measured on 25 Nov: at 11:25:32, in the same second the viewer gave the monitor back
               its scale, the video's window went by itself from «maximised» to «full screen» (what it had when the session
               started); and the next three sessions STARTED with the video taken out of full screen (11:14:49, 11:17:28,
               11:29:32), because the last time the monitor was in the 3D configuration the window no longer was: the user
               had just left. With the browser that is serious: on having its full screen taken away it lets go of the
               video, and if we put it back ourselves it ends up in ITS OWN full screen (F11's), which ESC no longer leaves,
               with the lattice on top.
               That is why, before giving the monitor back, the window is left full screen again for an instant: that is how
               KWin remembers it for the 3D configuration and the next session does not start by taking the video out. On
               reaching the usual configuration it is taken away (the watch below). Only if the 3D really changed the
               panel's logical size: with the desktop already at scale 1 there is no configuration change nor anything to
               remember. */
            if (videoSeFue && !g_sesionSin3D && cfg.devolverFull && reposoW > 0 && salidaVista && (sw != reposoW || sh != reposoH)) {
              std::string e7;
              if (wm.setState(hijoUuid, WindowInfo::Fullscreen, true, &e7)) {
                wm.flush();
                wm.waitAndDispatch(80);
                vueltaPendiente = true;
                std::printf("[ventana] antes de devolver el monitor la ventana del video queda a pantalla"
                            " completa un instante (asi la recuerda el escritorio para la proxima sesion);"
                            " se le quita al volver\n");
              } else {
                std::printf("[ventana] no se pudo dejar la ventana a pantalla completa antes de devolver el"
                            " monitor: %s\n", e7.c_str());
              }
              std::fflush(stdout);
            }
            const bool windowClosed = !video.mapped || video.uuid.empty();
            finishVideo((salioDePantallaCompleta || windowClosed) && !vueltaPendiente);
          }
        } else {
          fueraVideoDesde = 0.0;
        }
      }
    } else {
      borrarMarcaVentana();
    }

    /* The browser says over MPRIS whether the page's video is Playing, Paused or Stopped, and that is the only sign missing
       to remove the lattice on leaving the video. It is needed because on YouTube the page holds the full screen (the video
       is an element of the page), so that on leaving the video the browser's window is still full screen and there is no
       way to notice through the window: measured in the real session, the lattice stayed woven over the browser until the
       page left full screen. Rules: only with browser windows and with the browser's own MPRIS player (so the "Stopped" of
       an open music player does not close the session). "Paused" closes nothing, because a pause is a pause and the lattice
       stays there being watched. "Stopped" for video_parado seconds, or the player disappearing from the bus (the page was
       left without a video), closes the session through the front door so it can restore or hand off the monitor. */
    if (hijo > 0 && !cerrandoSesion && cfg.paradoSeg > 0 && hijoDesde > 0.0 && now - hijoDesde >= 3.0) {
      static const char *navegadores[] = {"firefox", "zen", "chrom", "brave", "epiphany", "midori",
                                          "edge", "vivaldi", "opera"};
      auto esNavegador = [](const char *s) {
        if (!s || !*s) return false;
        for (const char *p : navegadores)
          if (std::strstr(s, p)) return true;
        return false;
      };
      WindowInfo ventanaVideo{};
      if (wm.find(hijoUuid, ventanaVideo) && esNavegador(ventanaVideo.appId.c_str())) {
        std::string errM, estado;
        if (!navegadorAbierto) {
          navegador.pista(ventanaVideo.appId);   /* let the player of THAT window win (v0.60) */
          navegadorAbierto = navegador.open(&errM) && esNavegador(navegador.playerName().c_str());
          if (!navegadorAbierto && !navegadorAvisado) {
            navegadorAvisado = true;
            std::printf("[video] %s: no vemos el estado del video por MPRIS (%s), asi que la trama se quita"
                        " solo cuando la pagina salga de pantalla completa\n",
                        ventanaVideo.appId.c_str(), errM.empty() ? "el reproductor que aparece no es del navegador"
                                                                : errM.c_str());
            std::fflush(stdout);
          }
        }
        if (navegadorAbierto) {
          bool parado = false;
          const bool leido = navegador.status(&estado, &errM);
          if (leido && !estado.empty()) {
            parado = (estado == "Stopped");
            if (estado != estadoNavegador) {
              std::printf("[video] %s dice %s (sesion de %.0f s)\n", navegador.playerName().c_str(),
                          estado.c_str(), now - hijoDesde);
              std::fflush(stdout);
              estadoNavegador = estado;
            }
          } else if (!estadoNavegador.empty()) {
            parado = true;   /* the player disappeared from the bus: the page was left without a video */
            estado = "sin reproductor";
          }
          if (parado) {
            if (paradoDesde <= 0.0) {
              paradoDesde = now;
              std::printf("[video] %s: puede ser un cambio de pestana; si dura %d s quitamos la trama\n",
                          estado.c_str(), cfg.paradoSeg);
              std::fflush(stdout);
            }
            if (now - paradoDesde >= (double)cfg.paradoSeg) {
              cerrandoSesion = true;
              videoSeFue = true;   /* the browser says there is no video: the full screen is unneeded */
              if (cfg.full3d && cfg.devolverFull && !g_sesionSin3D && !viewerOverGame && ventanaVideo.fullscreen()) {
                wm.setState(ventanaVideo.uuid, WindowInfo::Fullscreen, false, nullptr);
                wm.flush();
                wm.waitAndDispatch(80);
              }
              std::printf("[ventana] playback ended (%s), closing the video session (%s)\n", estado.c_str(), hijoUuid.c_str());
              std::fflush(stdout);
              finishVideo(cfg.devolverFull || !ventanaVideo.fullscreen());
            }
          } else {
            paradoDesde = 0.0;
          }
        }
      }
    }

    /* the tray icon: put up or removed according to serve.conf; if the tray does not accept it (KDE's panel has not started
       yet), it is retried every half minute */
    if ((!dry || handoverTest) && cfg.bandeja && !bandeja.puesta() && now - bandejaIntento >= 30.0) {
      bandejaIntento = now;
      std::string eb;
      if (bandeja.poner(&eb)) std::printf("[bandeja] icono puesto en la bandeja del sistema\n");
      else std::printf("[bandeja] %s (se reintenta)\n", eb.c_str());
      std::fflush(stdout);
    } else if (!cfg.bandeja && bandeja.puesta()) {
      bandeja.quitar();
      std::printf("[bandeja] icono quitado\n");
      std::fflush(stdout);
    }

    /* (3.0.2) plugin updates (plugin_updates.h): a look in a process apart every quarter of an hour, the first a minute after
       starting. It asks GitHub at most once a day; in between it only installs what «Aplicar solas» left waiting because a game
       or the viewer was using the plugin. Nothing of it runs in this loop */
    if (nextPluginLook == 0.0) nextPluginLook = now + 60.0;
    if (!dry && now >= nextPluginLook) {
      nextPluginLook = now + 900.0;
      if (!pluginupdates::startLook(selfPath(), 86400)) std::printf("[plugins] could not start the look for plugin updates\n");
    }
    /* The update (v0.95): looking at GitHub from time to time and, with a new version, the card */
    if (proximaComprobacion == 0.0) proximaComprobacion = now + 30.0;
    if (cfg.actualizaciones != "no" && now >= proximaComprobacion && !prefs::comprobacionEnMarcha()) {
      proximaComprobacion = now + cfg.actualizacionesCada * 3600.0;
      /* with GitHub's version equal to the installed one, the next look sooner (one hour at most): that way a just uploaded
         version does not wait six hours to be seen (v1.01) */
      if (prefs::estadoActualizacion().alDia) proximaComprobacion = now + std::min(cfg.actualizacionesCada, 1.0) * 3600.0;
      prefs::comprobarActualizacion(nullptr);
    }
    if (prefs::comprobacionEnMarcha() && prefs::vigilarComprobacion()) {
      const prefs::Actualizacion a = prefs::estadoActualizacion();
      std::printf("[serve] version en GitHub: %s (instalada %s)%s\n", a.remota.empty() ? "no se pudo mirar" : a.remota.c_str(),
                  ODYSSEYVK_VERSION, a.pendiente ? " · hay una actualizacion" : "");
      std::fflush(stdout);
      const bool sola = a.pendiente && !dry && (cfg.actualizarAuto == "si" || cfg.actualizarAuto == "1") && versionAvisada != a.remota;
      if (sola) {
        /* actualizar_auto: without a card, it is installed right away (pkexec asks for the password in a window) */
        versionAvisada = a.remota;
        if (FILE *f = std::fopen(rutaEstadoOdyssey("actualizacion-avisada").c_str(), "we")) {
          std::fprintf(f, "%s\n", a.remota.c_str());
          std::fclose(f);
        }
        std::string e;
        std::printf("[serve] actualizacion automatica a %s: %s\n", a.remota.c_str(),
                    prefs::lanzarActualizacion(&e) ? "arrancada aparte" : e.c_str());
        std::fflush(stdout);
      } else if (a.pendiente && !dry && cfg.actualizaciones != "no" && hayTarjeta && !ov->askVisible() && versionAvisada != a.remota) {
        versionAvisada = a.remota;
        if (FILE *f = std::fopen(rutaEstadoOdyssey("actualizacion-avisada").c_str(), "we")) {
          std::fprintf(f, "%s\n", a.remota.c_str());
          std::fclose(f);
        }
        ov->hud().state().askActualizacion = a.remota;
        ov->hud().state().version = std::string(hubidentity::kProductName) + " " + ODYSSEYVK_VERSION;
        colorDelModo(), ov->showAsk(std::string(), std::string());
        tarjetaActualizacion = true;
        tarjetaActT = now;
        std::printf("[serve] tarjeta de actualizacion puesta (%s)\n", a.remota.c_str());
        std::fflush(stdout);
      }
    }
    if (tarjetaAviso) {
      std::string acto = ov->takeAction();
      if (acto.empty() && now - tarjetaAvisoT > 60.0) acto = "luego";
      /* the countdown (v1.12): the button's number goes down each second and at zero it closes */
      if (acto.empty() && avisoCuenta > 0.0) {
        const int quedan = (int)std::ceil(avisoCuenta - (now - tarjetaAvisoT));
        if (quedan <= 0) {
          acto = "cuenta";
        } else if (quedan != ov->hud().state().askAvisoCuenta) {
          ov->hud().state().askAvisoCuenta = quedan;
          ov->repaint();
        }
      }
      if (!acto.empty()) {
        if (acto == "cuenta") std::printf("[serve] la tarjeta de aviso se cierra sola (%.0f s)\n", avisoCuenta);
        const auto answered = noticeAnswer;
        const bool leaves = ov->hud().state().askAvisoDejar;
        clearNotice();
        if (answered) answered(acto == "actualizar" || (acto == "cuenta" && !leaves));
      }
    }
    if (tarjetaActualizacion) {
      std::string acto = ov->takeAction();
      if (acto.empty() && now - tarjetaActT > 180.0) acto = "luego";
      if (!acto.empty()) {
        ov->hideAsk();
        ov->hud().state().askActualizacion.clear();
        tarjetaActualizacion = false;
        std::string e;
        if (acto == "actualizar") {
          std::printf("[serve] tarjeta -> actualizar: %s\n", prefs::lanzarActualizacion(&e) ? "arrancada aparte" : e.c_str());
        } else if (acto == "noavisar") {
          cfg.actualizaciones = "no";
          if (!ajuste::fijarEnServeConf("actualizaciones", "no", &e)) std::fprintf(stderr, "[serve] %s\n", e.c_str());
          std::printf("[serve] tarjeta -> no avisar mas de actualizaciones (el boton junto al aspa las sigue marcando)\n");
        } else {
          std::printf("[serve] tarjeta de actualizacion cerrada (%s)\n", acto.c_str());
        }
        std::fflush(stdout);
      }
    }

    /* (v1.15) the pending Integraciones: what was changed with Steam open is written in its localconfig.vdf as soon as
       Steam closes (see integ::vigilar) */
    {
      static double miradaInteg = 0.0;
      static integ::Vigia vigia;
      /* (v1.18) a notice left by another process (the updater) is shown with the card, as soon as there is no other one */
      if (hayTarjeta && ov && !ov->askVisible()) {
        std::string t;
        std::vector<std::string> l;
        int cuenta = 0;
        if (ajuste::tomarAviso(t, l, cuenta))
          mostrarAviso([t, l](std::string &tt, std::vector<std::string> &ll) { tt = t, ll = l; }, now, (double)cuenta);
      }
      /* (3.0.56) a game Smoke saw die (crash_report.h, written by `spatialhub game`): ask ONCE, first. Rodolfo: «sólo que primero
         pregunta, y ya luego abres el navegador». «Sí» opens the report's page with the report prepared, «Ver detalles» the page with
         the cause and the question, «No» is remembered for that crash. Nothing else is opened or written here */
      {
        static Notifier crashAsk;
        static bool crashAskTried = false, crashAskOpen = false;
        static std::string crashAnswerId, crashAnswer;
        static double crashLook = 0.0;
        if (crashAskOpen) crashAsk.process();
        if (!crashAnswer.empty()) {
          const std::string id = crashAnswerId, answer = crashAnswer;
          crashAnswer.clear();
          std::printf("[smoke] the user answered %s about the crash %s\n", answer.c_str(), id.c_str());
          std::fflush(stdout);
          if (answer == "no") crashreport::setState(id, "dismissed");
          else if (answer == "yes" || answer == "details") {
            if (answer == "yes") crashreport::setState(id, "accepted");
            const pid_t p = ::fork();
            if (p == 0) {
              ::setsid();
              std::vector<std::string> args = {"--crash", id};
              if (answer == "yes") args.push_back("--crash-yes");
              execPanelDeAjustes(args);
              ::_exit(127);
            }
            if (p > 0) g_panelsOpened.push_back(p);
          }
        }
        if (now - crashLook >= 3.0) {
          crashLook = now;
          const long wall = (long)::time(nullptr);
          for (const crashreport::Record &r : crashreport::records()) {
            if (r.state != "new" || wall - r.when > 3600) continue;
            if (!crashAskTried) {
              crashAskTried = true;
              crashAskOpen = crashAsk.open(nullptr);
              crashAsk.setOnAction([](const std::string &nid, const std::string &action) {
                static const std::string kPre = "spatialhub-crash-";
                if (nid.rfind(kPre, 0) != 0 || (action != "yes" && action != "details" && action != "no")) return;
                crashAnswerId = nid.substr(kPre.size()), crashAnswer = action;
              });
            }
            const std::string game = r.game.empty() ? r.appid : r.game;
            const std::string title = idioma::trf("{} se cerró por un fallo", {game});
            const std::string body = r.suspect.empty() ? idioma::tr("Smoke (monitor anticrasheo) guardó qué pasó. ¿Preparar un reporte para GitHub?")
                                                       : idioma::tr("Smoke (monitor anticrasheo) cree saber qué fue. ¿Preparar un reporte para GitHub?");
            bool asked = crashAskOpen && crashAsk.send("spatialhub-crash-" + r.id, title, body,
                                                       {{"yes", idioma::tr("Sí")}, {"details", idioma::tr("Ver detalles")}, {"no", idioma::tr("No")}}, nullptr);
            if (!asked && hayTarjeta && ov && !ov->askVisible()) {   /* without the portal: the card, which says where to answer */
              mostrarAviso([title](std::string &tt, std::vector<std::string> &ll) {
                tt = title, ll = {idioma::tr("Smoke (monitor anticrasheo) guardó qué pasó. Míralo en Ajustes › Informar de un error: ahí puedes preparar un reporte para GitHub.")};
              }, now, 12.0);
              asked = true;
            }
            if (asked) {
              crashreport::setState(r.id, "asked");
              std::printf("[smoke] asked about the crash %s (%s)\n", r.id.c_str(), r.kind.c_str());
              std::fflush(stdout);
            }
            break;
          }
        }
      }
      /* (v1.16) the service no longer writes the lines on its own (Rodolfo: «stop putting the odyssey parameter by
         yourself»): only what was left pending from a change made with Steam open, when it closes (below) */
      if (now - miradaInteg >= 2.0) {
        miradaInteg = now;
        /* (v1.34) when Steam closes (or if it was already closed on starting), once: the overlay of the games with
           gamescope */
        {
          static int sinSteam = 0;
          if (integ::steamAbierto()) sinSteam = 0;
          else if (sinSteam < 100 && ++sinSteam == 3) {
            std::string resp, errS;
            const std::vector<std::string> cuales = integ::encenderSuperposicion(idsJuegosSteam(), &resp, &errS);
            for (const std::string &id : cuales)
              std::printf("[serve] integraciones: superposicion de Steam encendida en %s (va con gamescope y sin ella Steam no le activa el mando)\n",
                          id.c_str());
            if (!errS.empty()) std::printf("[serve] integraciones: no se pudo encender la superposicion: %s\n", errS.c_str());
            std::fflush(stdout);
          }
        }
        // Steam rewrites its settings on exit. Apply Guide ownership independently of controller mode.
        if (!integ::steamAbierto()) {
          const auto conf = ajuste::leerServeConf();
          const auto guide = conf.find("guia_a_steam");
          std::string backup, error;
          if (!integ::syncSteamGuide(guide == conf.end() ? "" : guide->second, &backup, &error))
            std::fprintf(stderr, "[serve] controller: could not sync Steam Guide settings: %s\n", error.c_str());
          else if (!backup.empty())
            std::printf("[serve] controller: updated Steam Guide settings (backup: %s)\n", backup.c_str());
        }
        /* (3.0.4) Rodolfo: «siempre que haya parámetros pendientes ofrece cerrar y aplicar los nuevos». Lines waiting for Steam
           to close (the mark): the card offers to close it now (close_and_apply.h), once per mark, unless the hub is open (it
           has its own button) or another card is up. With a game running, the card says it closes too: the click is the yes */
        {
          static long offered = 0;
          struct stat ms {};
          if (integ::hayMarca() && ::stat(rutaEstadoOdyssey("integraciones-pendiente").c_str(), &ms) == 0 && (long)ms.st_mtime != offered &&
              hayTarjeta && ov && !ov->askVisible() && integ::steamAbierto() && !hubPanelOpen()) {
            offered = (long)ms.st_mtime;
            integ::Estado est = integ::cargar();
            std::map<std::string, std::string> steam;
            size_t pending = 0;
            if (integ::leerSteam(steam, nullptr)) {
              integ::sincronizar(est, idsJuegosSteam(), steam);
              pending = integ::porEscribir(est, idsJuegosSteam(), steam).size();
            }
            if (pending > 0) {
              const std::vector<closeapply::RunningGame> running = closeapply::runningSteamGames();
              const bool withGame = !running.empty();
              ov->hud().state().askAvisoReabrir = true;
              ov->hud().state().askAvisoSi = idioma::tr("Cerrar y aplicar");
              ov->hud().state().askAvisoNo = idioma::tr("Luego");
              mostrarAviso([pending, withGame](std::string &t, std::vector<std::string> &l) {
                t = idioma::tr("Hay opciones de lanzamiento por aplicar");
                l = {pending == 1 ? std::string(idioma::tr("Un juego de Steam espera a que Steam se cierre."))
                                  : idioma::trf("{} juegos de Steam esperan a que Steam se cierre.", {std::to_string(pending)}),
                     withGame ? std::string(idioma::tr("Se cierran Steam y el juego abierto, y se vuelven a abrir."))
                              : std::string(idioma::tr("Se cierra Steam, se escriben y se vuelve a abrir."))};
              }, now);
              noticeAnswer = [withGame](bool yes) {
                std::printf("[serve] integraciones: %s\n", yes ? (closeapply::spawnApply(withGame) ? "cerrar y aplicar, arrancado aparte" : "cerrar y aplicar: no se pudo arrancar")
                                                                : "cerrar y aplicar: luego");
                std::fflush(stdout);
              };
            }
          }
        }
        integ::Resultado r;
        if (integ::vigilar(vigia, idsJuegosSteam, r)) {
          if (!r.ok) {
            std::printf("[serve] integraciones: no se pudo escribir en Steam: %s\n", r.error.c_str());
          } else if (r.escritos > 0) {
            std::printf("[serve] integraciones: Steam se cerro y se escribieron las opciones de lanzamiento de %d juegos "
                        "(copia de antes: %s)\n", r.escritos, r.respaldo.c_str());
            /* (v1.18) with our own card, not with the desktop's notification (Rodolfo: «que la notificacion ... tambien
               tenga el estilo propio», «la de los parametros de steam»); it closes by itself after 8 s. If there is already
               another card in sight (or there is no layer), the desktop's as before, so as not to lose it */
            const int n = r.escritos;
            auto texto = [n](std::string &t, std::vector<std::string> &l) {
              t = idioma::tr("Opciones de lanzamiento escritas en Steam");
              l = {n == 1 ? std::string(idioma::tr("Un juego de Steam lleva ya lo de Integraciones."))
                          : idioma::trf("{} juegos de Steam llevan ya lo de Integraciones.", {std::to_string(n)}),
                   idioma::tr("Se escribieron al cerrarse Steam; queda una copia de lo de antes.")};
            };
            if (hayTarjeta && ov && !ov->askVisible()) {
              mostrarAviso(texto, now, 8.0);
            } else {
              std::string t;
              std::vector<std::string> l;
              texto(t, l);
              avisoEscritorio(t, l[0]);
            }
          }
          std::fflush(stdout);
        }
      }
    }

    /* (v1.65) EdgeSync: at the start and on leaving the 3D (the viewer changes the monitor's mode) */
    if (!dry) {
      g_luces.vuelta(now, cfg.edgeSync, hijo);
      if (g_luces.fallo.exchange(false))
        avisoEscritorio(idioma::tr("EdgeSync no se pudo cambiar"),
                        idioma::tr("El monitor no contestó por DDC/CI. `spatialhub ctl edgesync status` dice por qué."));
    }

    /* The panel's settings (`spatialhub settings`) are written in serve.conf. Before, the service had to be restarted for
       them to be valid; now, when the file changes, those the panel touches are read again. The others (camera, screen, the
       lattice's numbers) are still starting ones. */
    {
      static long long marcaConf = -2;
      static double ultimaMirada = 0.0;
      if (now - ultimaMirada >= 1.0) {
        ultimaMirada = now;
        struct stat sb {};
        const long long marca = ::stat(ajuste::rutaServeConf().c_str(), &sb) == 0
                                    ? (long long)sb.st_mtim.tv_sec * 1000000000LL + (long long)sb.st_mtim.tv_nsec + (long long)sb.st_size
                                    : -1;
        if (marcaConf == -2) marcaConf = marca;   /* the first time it is only noted */
        /* (v1.18) «Monitor 3D sin soporte» changed with an open session. Rodolfo, who clicked it from the pill's panel with
           a video in 3D: «it took me to the regular 3d pill when clicking x the first time»: the 3D session went on as it
           was until it left full screen. Now it is closed and that window is looked at again: it is ShaderHub's turn (or,
           the other way round, the 3D's) */
        {
          static int sin3dAntes = -1;   /* and the same with «Probar el 3D» (`probar_3d`), the other switch on which displays do 3D */
          const int sin3dAhora = (pantallas::forzado2D() ? 1 : 0) + (supported::askedToTry() ? 2 : 0);
          if (sin3dAntes >= 0 && sin3dAhora != sin3dAntes && hijo > 0 && !hijoUuid.empty()) {
            std::printf("[serve] «Monitor 3D sin soporte» %s, «Probar el 3D» %s, with a %s session open: it is closed and the one "
                        "due now is opened\n",
                        sin3dAhora & 1 ? "on" : "off", sin3dAhora & 2 ? "on" : "off", g_sesionSin3D ? "ShaderHub" : "3D");
            std::fflush(stdout);
            reofrecerUuid = hijoUuid;
            ::kill(hijo, SIGTERM);
          }
          sin3dAntes = sin3dAhora;
        }
        /* without any network on starting: as soon as the open one appears in its folder (the panel's download button), it
           is taken for the next viewer (v0.94) */
        if (redActiva.empty() && fileExists(rutaRedNuestra())) elegirRedes();
        /* and with the usual one set, as soon as the light one (fp16) is downloaded it changes to it (experimental
           branch) */
        if (!redActiva.empty() && cfg.nuestra.empty() && (cfg.modelo.empty() || slotRed(cfg.modelo) == 1) &&
            redActiva != rutaRedNuestra() && redOtra != rutaRedNuestra() && fileExists(rutaRedNuestra())) {
          std::printf("[serve] la red recomendada ya esta en su carpeta (%s): el siguiente visor la usa\n", rutaRedNuestra().c_str());
          elegirRedes();
        }
        if (marca != marcaConf) {
          marcaConf = marca;
          ServeCfg nuevo;
          loadServeCfg(nuevo);
          const bool cambio = nuevo.modo != cfg.modo || nuevo.videosAuto != cfg.videosAuto ||
                              nuevo.rastreo != cfg.rastreo ||
                              nuevo.atajosGlobales != cfg.atajosGlobales || nuevo.crosstalkBase != cfg.crosstalkBase ||
                              nuevo.relieve != cfg.relieve || nuevo.divididoSuave != cfg.divididoSuave ||
                              nuevo.divididoAuto != cfg.divididoAuto ||
                              nuevo.porApp != cfg.porApp || nuevo.modelo != cfg.modelo ||
                              nuevo.actualizaciones != cfg.actualizaciones || nuevo.actualizarAuto != cfg.actualizarAuto;
          /* the language (v1.07): the card at the edge and the tray icon go to the new one right away; the layer's letters
             atlas is redone with the language's (the Chinese and Japanese ones apart) */
          if (const int l = idioma::leerDeConfig(); !std::getenv("ODYSSEYVK_IDIOMA") && (l < 0 ? idioma::EN : l) != idioma::actual()) {
            idioma::poner(l < 0 ? idioma::EN : l);
            if (ov) {
              std::string e2;
              if (!ov->hud().buildAtlas(&e2)) std::fprintf(stderr, "[serve] atlas: %s\n", e2.c_str());
              if (tarjetaAviso && avisoTexto) avisoTexto(ov->hud().state().askAviso, ov->hud().state().askAvisoLineas);
              if (ov->askVisible()) ov->repaint();
            }
            std::printf("[serve] idioma: %s\n", idioma::codigo(idioma::actual()));
            std::fflush(stdout);
          }
          cfg.actualizaciones = nuevo.actualizaciones;
          cfg.barraTareas = nuevo.barraTareas;
          cfg.videoFocus = nuevo.videoFocus;
          if (nuevo.bandeja && !cfg.bandeja) bandejaIntento = -100.0;   /* turned on in the panel: put it up right away, without waiting for the retry */
          cfg.bandeja = nuevo.bandeja;
          /* (v1.65) EdgeSync: the settings' switch is valid at once */
          if (nuevo.edgeSync != cfg.edgeSync) {
            cfg.edgeSync = nuevo.edgeSync;
            if (!dry) g_luces.cambio(now, cfg.edgeSync);
          }
          cfg.actualizarAuto = nuevo.actualizarAuto;
          if (nuevo.actualizacionesCada != cfg.actualizacionesCada) {
            cfg.actualizacionesCada = nuevo.actualizacionesCada;
            proximaComprobacion = now + 5.0;   /* with the new interval, a look right away */
          }
          if (nuevo.modelo != cfg.modelo) {
            cfg.modelo = nuevo.modelo;
            elegirRedes();
          }
          if (nuevo.modeloVideo != cfg.modeloVideo) {   /* (v1.16) valid from the next video */
            std::printf("[serve] red para videos: %s\n", nuevo.modeloVideo.empty() ? "la de siempre" : nuevo.modeloVideo.c_str());
            cfg.modeloVideo = nuevo.modeloVideo;
          }
          cfg.modo = nuevo.modo;
          if (nuevo.videosAuto != cfg.videosAuto) {
            cfg.videosAuto = nuevo.videosAuto;
            if (cfg.videosAuto && lookAtVideosAgain) lookAtVideosAgain();
            std::printf("[serve] videos_auto: %s\n", cfg.videosAuto ? "on (the full screen videos are looked at again)" : "off");
            std::fflush(stdout);
          }
          cfg.rastreo = nuevo.rastreo;
          cfg.hubOutput = nuevo.hubOutput;
          cfg.gameDisplayIdentity = nuevo.gameDisplayIdentity;
          configuredDesktopOutput = nuevo.pantalla;
          cfg.atajosGlobales = nuevo.atajosGlobales;
          /* the network's card (`red = 1`): valid from the next viewer, without restarting the service */
          if (nuevo.red != cfg.red) {
            if (nuevo.red < 0)
              std::printf("[serve] la tarjeta de la red de profundidad, sola (red = auto) desde el siguiente video\n");
            else
              std::printf("[serve] la red de profundidad pasa a la tarjeta %d desde el siguiente video\n", nuevo.red);
            cfg.red = nuevo.red;
          }
          cfg.expRed = nuevo.expRed, cfg.expMapa = nuevo.expMapa, cfg.expTope = nuevo.expTope;
          cfg.profDlss = nuevo.profDlss, cfg.depthSource = nuevo.depthSource, cfg.hudPlano = nuevo.hudPlano, cfg.fpsJuego = nuevo.fpsJuego;
          cfg.oemPill = nuevo.oemPill;
          cfg.full3d = nuevo.full3d;
          cfg.capaTope = nuevo.capaTope;
          cfg.expAnticipacion = nuevo.expAnticipacion;
          cfg.priorityVideo = nuevo.priorityVideo, cfg.priorityGame = nuevo.priorityGame, cfg.oldPriority = nuevo.oldPriority;
          cfg.hdrNoMix = nuevo.hdrNoMix;
          cfg.expSinRed = nuevo.expSinRed;
          cfg.expSinRedRelieve = nuevo.expSinRedRelieve, cfg.expSinRedParalaje = nuevo.expSinRedParalaje;
          cfg.expSinRedTopes = nuevo.expSinRedTopes;
          cfg.expTopesRed = nuevo.expTopesRed;
          cfg.expSinRedMezcla = nuevo.expSinRedMezcla;
          cfg.vrrEn3d = nuevo.vrrEn3d;   /* the performance mode's VRR is valid from the next video */
          cfg.crosstalkBase = nuevo.crosstalkBase;
          cfg.relieve = nuevo.relieve;
          cfg.divididoSuave = nuevo.divididoSuave;
          cfg.divididoAuto = nuevo.divididoAuto;
          if (nuevo.porApp != cfg.porApp) {
            for (const WindowInfo &w : wm.windows()) {
              const std::string app = strLower(w.appId);
              if (appStaysIn2D(cfg, app) && !appStaysIn2D(nuevo, app)) preguntadas.erase(w.uuid);
            }
            if (!dry && hijo > 0 && !desk && !g_sesionSin3D &&
                !appStaysIn2D(cfg, hijoApp) && appStaysIn2D(nuevo, hijoApp))
              accion = "flat";
          }
          cfg.porApp = nuevo.porApp;
          if (cambio) {
            std::printf("[serve] serve.conf cambio: modo=%s · rastreo %s · dividido %s · %d aplicacion(es) sin preguntar\n",
                        cfg.modo.c_str(), cfg.rastreo ? "si" : "no", cfg.divididoAuto ? "suavizado si hace falta" : (cfg.divididoSuave ? "suavizado" : "tal cual"),
                        (int)cfg.porApp.size());
            std::fflush(stdout);
          }
        }
      }
    }

    /* The «do not ask again» checkbox of the viewer's pill leaves its message here: it is applied to the service's memory
       and to serve.conf. Unticked, the application goes through the card again the next time it goes full screen. */
    {
      std::string rApp, rModo;
      if (ajuste::tomarRecordar(rApp, rModo)) {
        if (rModo.empty()) cfg.porApp.erase(rApp);
        else cfg.porApp[rApp] = rModo;
        std::string e;
        if (!ajuste::fijarAutoEnServeConf(rApp, rModo, &e))
          std::fprintf(stderr, "[serve] no se pudo cambiar serve.conf: %s\n", e.c_str());
        if (rModo.empty())
          std::printf("[serve] desde la pastilla: se vuelve a preguntar por %s\n", rApp.c_str());
        else
          std::printf("[serve] desde la pastilla: %s pasa directo a %s sin preguntar\n", rApp.c_str(), rModo.c_str());
        std::fflush(stdout);
      }
    }

    /* the notice expires: if nobody clicks, it is removed and that window is not asked about again */
    /* the same with the card: if nobody clicks, it withdraws */
    if (!tarjetaUuid.empty()) {
      /* The card only withdraws if THAT window in particular stopped being full screen. Before, "the best candidate" was
         asked about again: as soon as the card appeared the browser stopped being the active window for an instant, the
         candidacy changed windows, the card withdrew by itself after a few seconds and came out again (an oscillation that
         left no time to click). */
      WindowInfo actual{};
      const bool excluded = appStaysIn2D(cfg, tarjetaApp);
      const bool sigue = wm.find(tarjetaUuid, actual) && actual.usable();
      if (!sigue || excluded) {
        if (excluded) std::printf("[serve] removed the 3D prompt for %s: application stays in 2D\n", tarjetaApp.c_str());
        else std::printf("[serve] %s left full screen (%s), removing its prompt\n", tarjetaUuid.c_str(),
                         actual.uuid.empty() ? "closed" : WindowInfo::stateList(actual.states).c_str());
        std::fflush(stdout);
        ov->hideAsk();
        if (excluded) ov->takeAction();
        preguntadas.erase(tarjetaUuid);   /* if it goes back to full screen, it is offered again */
        tarjetaUuid.clear();
        tarjetaApp.clear();
      }
    }

    if (!tarjetaUuid.empty() && now - tarjetaT > (double)cfg.esperaSeg) {
      std::printf("[serve] tarjeta sin respuesta, se retira (%s)\n", tarjetaUuid.c_str());
      std::fflush(stdout);
      ov->hideAsk();
      tarjetaUuid.clear();
    }

    if (hayTarjeta && !tarjetaActualizacion && !tarjetaAviso) {
      /* (v1.16) ODYSSEYVK_TARJETA_PRUEBA=3d|2d|close: the card is answered by itself after one second (tests with --dry) */
      if (static const char *pr = entornoOdyssey("ODYSSEYVK_TARJETA_PRUEBA"); pr && !tarjetaUuid.empty() && now - tarjetaT > 1.0)
        ov->contestaPrueba(pr);
      if (std::string acto = ov->takeAction(); !acto.empty()) {
        ov->hideAsk();
        if (acto == "close") {
          std::printf("[serve] tarjeta cerrada sin elegir (%s)\n", tarjetaUuid.c_str());
        } else {
          accion = acto;
          avisoUuid = tarjetaUuid;
          accionApp = tarjetaApp;
          accionGuardada = ov->remember() && !tarjetaApp.empty() && acto != "flat";
          std::printf("[serve] tarjeta -> %s (%s)\n", acto.c_str(), avisoUuid.c_str());
          /* (v1.16) the 2D too: the application is left alone the next times (it is removed in the 3D tab, in Aplicaciones
             que no preguntan) */
          if (ov->remember() && !tarjetaApp.empty()) {
            cfg.porApp[tarjetaApp] = acto;
            if (std::string e; !ajuste::fijarAutoEnServeConf(tarjetaApp, acto, &e))
              std::fprintf(stderr, "[serve] no se pudo apuntar en serve.conf: %s\n", e.c_str());
            std::printf("[serve] apuntado: %s %s sin preguntar\n", tarjetaApp.c_str(),
                        acto == "flat" ? "se queda en 2D" : ("pasa a " + acto).c_str());
          }
        }
        tarjetaApp.clear();
        ov->setRemember(false);
        tarjetaUuid.clear();
        std::fflush(stdout);
      }
    }

    WindowInfo notified;
    const bool noticeExcluded = !avisoId.empty() && wm.find(avisoUuid, notified) && appStaysIn2D(cfg, strLower(notified.appId));
    if (!avisoId.empty() && (noticeExcluded || now - avisoT > (double)cfg.esperaSeg)) {
      std::printf("[serve] removing the 3D notification for %s (%s)\n", avisoUuid.c_str(), noticeExcluded ? "application stays in 2D" : "timed out");
      if (noticeExcluded && accion != "flat") accion.clear();
      std::fflush(stdout);
      nt.remove(avisoId);
      idUuid.erase(avisoId);
      avisoId.clear();
      avisoUuid.clear();
    }

    if (!accion.empty()) {
      std::string act = accion;
      accion.clear();
      WindowInfo actionWindow;
      if (act != "flat" && wm.find(avisoUuid, actionWindow) && appStaysIn2D(cfg, strLower(actionWindow.appId))) act = "no";
      if (!avisoId.empty()) {
        nt.remove(avisoId);
        idUuid.erase(avisoId);
        avisoId.clear();
      }
      if (act == "flat") {
        /* flat 2D does NOT touch the panel, the lens or the scaler: if there was an open 3D session, it is closed to give
           the monitor back to 2D; if not, nothing is done. */
        if (hijo > 0) {
          std::printf("[serve] 2D plano: cerrando la sesion 3D en curso (%s)\n", hijoUuid.c_str());
          ::kill(hijo, SIGTERM);
        } else {
          std::printf("[serve] 2D plano: se deja el video normal, sin lente ni scaler ni cambio de modo\n");
        }
        std::fflush(stdout);
      } else if (act != "no" && act != "cancel" && act != "close" && hijo < 0) {
        if (dry) {
          std::printf("[serve] (dry) habria lanzado capture3d --uuid %s modo=%s\n", avisoUuid.c_str(), act.c_str());
          std::fflush(stdout);
          if (unaVez) break;
        } else {
          /* (v1.16) the card's 3D, with a video: the viewer looks by itself at whether it is normal or split, as without a
             card */
          WindowInfo below;
          const bool overGame = wm.find(avisoUuid, below) ? priorityGame(below) : accionApp.empty() || isGameApp(accionApp);
          const std::string actualOutput = overGame ? outputOf(below) : std::string();
          const std::string viewerOutput = actualOutput.empty() ? cfg.pantalla : actualOutput;
          const std::string modoVisor = act == "conv" && !accionApp.empty() && !overGame ? std::string("detectar") : act;
          desktopBeams.suspendOutput(viewerOutput);
          hijo = spawnViewer(exe, avisoUuid, modoVisor, cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo, cfg.suavizado, &cfg,
                             false, accionApp.empty() || modoVisor == "detectar" ? std::string() : accionApp + ":" + act,
                             accionGuardada,   /* with a video the card already remembered it: without the checkbox in the pill */
                             !accionApp.empty() && !overGame, overGame);
          if (hijo > 0) sesionSalida = viewerOutput;
          hijoDesde = now;
          hijoUuid = avisoUuid;
          hijoApp = accionApp;   /* (v1.16) before, it was emptied first and was always empty */
          accionApp.clear();
          accionGuardada = false;
          visorEscondidas = 0;
          std::printf("[serve] lanzando 3D (%s) para %s\n", act.c_str(), hijoUuid.c_str());
          std::fflush(stdout);
          if (hijo > 0 && unaVez) break;
        }
      }
      avisoUuid.clear();
    }

    /* (v1.18) the brake of a window that no longer exists is forgotten (the one that only left full screen keeps it) */
    if (!freno.hasta.empty() || !freno.cortasUuid.empty()) {
      std::set<std::string> estan;
      for (const WindowInfo &w : wm.windows()) estan.insert(w.uuid);
      freno.podar(estan);
    }
    // Match the actual game before moving it. KWin's output request is asynchronous.
    if (const auto target = handover::launchTarget(); (!dry || handoverTest) && target) {
      static long long request = 0;
      static double firstSeen = -1.0, nextMove = 0.0;
      static bool finished = false;
      static std::string previousOutput;
      static std::string targetOutput;
      static double launchResolvedAt = -1.0;
      if (!watchLaunchDisplays && !target.outputIdentity.empty()) {
        watchLaunchDisplays = true;
        refreshDisplayTargets(now, desk);
      }
      if (target.outputIdentity.empty()) {
        targetOutput = target.output;
      } else if (request != target.request || launchResolvedAt != displayScanAt) {
        targetOutput = pantallas::resolveGameDisplay(target.output, target.outputIdentity, knownDisplays);
        launchResolvedAt = displayScanAt;
      }
      if (request != target.request || previousOutput != targetOutput) {
        request = target.request;
        previousOutput = targetOutput;
        placedLaunchWindow.clear();
        placedLaunchOutput.clear();
        firstSeen = -1.0;
        nextMove = 0.0;
        finished = false;
      }
      launchingWindow.clear();
      if (!finished && !targetOutput.empty()) {
        WindowInfo game;
        for (const WindowInfo &w : wm.windows()) {
          if (!w.mapped || w.minimized() || w.appId.empty() || !w.w || !w.h) continue;
          const auto app = strLower(w.appId);
          if (app == "steam" || hubidentity::isAppId(app)) continue;
          const long inner = app == "gamescope" ? (long)ajenas::juegoDeLaVentana((pid_t)w.pid) : 0;
          const bool matches = stores::isOther(target.game) ?
              stores::gameIdOfProcess(w.pid) == target.game ||
                  (inner > 0 && inner != w.pid && stores::gameIdOfProcess(inner) == target.game)
              : handover::steamIdOf(app, (long)w.pid, inner) == target.game;
          if (!matches) continue;
          if (game.uuid.empty() || (w.fullscreen() && !game.fullscreen()) ||
              (w.fullscreen() == game.fullscreen() && w.active() && !game.active())) game = w;
        }
        if (!game.uuid.empty()) {
          if (firstSeen < 0.0) firstSeen = now;
          if (outputOf(game) == targetOutput) {
            if (game.usable() && !game.active() && now - firstSeen < 5.0)
              wm.setState(game.uuid, WindowInfo::Active, true, nullptr);
            finished = game.usable();
            if (finished) {
              placedLaunchWindow = game.uuid;
              placedLaunchOutput = targetOutput;
              launchPlacedAt = now;
              launchPriorityUntil = now + 1.0;
            }
          } else if (now - firstSeen < 8.0) {
            launchingWindow = game.uuid;
            if (now >= nextMove) {
              const auto outputs = wm.outputNames();
              if (std::find(outputs.begin(), outputs.end(), targetOutput) != outputs.end()) {
                std::string err;
                if (!wm.sendToOutput(game.uuid, targetOutput, &err))
                  std::fprintf(stderr, "[launch] Could not send the game to %s: %s\n", targetOutput.c_str(), err.c_str());
              }
              nextMove = now + 1.0;
            }
          } else {
            finished = true;
            std::fprintf(stderr, "[launch] The game did not settle on %s\n", targetOutput.c_str());
          }
        }
      }
    } else {
      watchLaunchDisplays = false;
      launchingWindow.clear();
      placedLaunchWindow.clear();
      placedLaunchOutput.clear();
    }
    /* (v1.55) and the game that is open goes to the monitor clicked in the settings (handover.h) */
    handNow = now;
    if (const std::string to = handover::takeOrder(); !to.empty() && (!dry || handoverTest)) {
      WindowInfo w{};
      const bool there = gameMove.busy() ? hands.find(gameMove.game().uuid, w) : gameWindow(w);
      if (!there && gameMove.step() != handover::Handover::Closing) {
        std::printf("[traspaso] order to %s: there is no game open\n", to.c_str());
      } else {
        if (noticeAnswer) clearNotice();
        const handover::Game g = there ? gameOf(w) : gameMove.game();
        const bool any = gameMove.start(g, to, w.fullscreen(), now, hands);
        std::printf("[traspaso] order: %s (Steam %s) from %s to %s%s\n", g.appId.c_str(), g.steamId.empty() ? "-" : g.steamId.c_str(),
                    g.output.c_str(), to.c_str(), any ? "" : ": it is already there");
      }
      std::fflush(stdout);
    }
    gameMove.tick(now, hands);
    if (gameMove.busy()) preguntadas.insert(gameMove.game().uuid);
    /* since when each window has been full screen (so as not to launch the 3D on a game that is still opening) */
    {
      std::set<std::string> aun;
      for (const WindowInfo &w : wm.windows())
        if (w.usable()) {
          aun.insert(w.uuid);
          if (!fullVisto.count(w.uuid)) fullVisto[w.uuid] = now;
        }
      for (auto it = fullVisto.begin(); it != fullVisto.end();)
        it = aun.count(it->first) ? std::next(it) : fullVisto.erase(it);
    }
    /* prune: if the window stopped being full screen or was closed, it is forgotten */
    if (!preguntadas.empty()) {
      std::set<std::string> vivas;
      for (const WindowInfo &w : wm.windows())
        if (w.usable()) vivas.insert(w.uuid);
      for (auto it = preguntadas.begin(); it != preguntadas.end();) {
        if (vivas.count(*it) == 0) it = preguntadas.erase(it);
        else ++it;
      }
    }

    if (hijo < 0 && avisoId.empty() && (!gameMove.busy() || gameMove.step() == handover::Handover::Closing)) {
      WindowInfo w{};
      /* (v1.18) First of all, which screen the candidate is on. On one without 3D (or without any 3D monitor connected) the
         3D is not offered: a game gets ShaderHub's session (the viewer without a lattice with its pill: effects and frame
         generation) and the rest is left as it is. If nothing is known about any screen (the kernel could not be read),
         everything goes on as always. `shaderhub = no` in serve.conf removes it */
      std::string salidaSin3D;
      bool sin3D = false;
      const bool hasCandidate = fullscreenCandidate(w, now);
      const bool overGame = hasCandidate && priorityGame(w);
      const std::string candidateOutput = hasCandidate ? outputOf(w) : std::string();
      /* (3.2.7) The session goes on the window's own output, never on the configured 3D monitor just because it is there.
         A game launched to a chosen output may still be without its connector for a frame or two: use the chosen one then. */
      const std::string viewerOutput = !candidateOutput.empty()
                                           ? candidateOutput
                                           : (overGame && !gameOutputPreference.empty() ? gameOutputPreference : cfg.pantalla);
      /* (3.2.7) No output yet and no chosen one for this game: KWin has not said where the window is. Guessing
         cfg.pantalla here put a second 3D session on the Samsung, or a 3D one on a 2D monitor; wait for the next look. */
      const bool waitingForOutput = hasCandidate && candidateOutput.empty() && !(overGame && !gameOutputPreference.empty());
      if (hasCandidate && !waitingForOutput && !preguntadas.count(w.uuid)) {
        refreshDisplayInventory(now);
        const auto &pv = knownDisplays;
        if (pv.empty()) {
          /* (3.2.7) Without an inventory, only the configured 3D output may get 3D; any other output is treated as 2D,
             like one the kernel listed as non-3D. It keeps the session on its own connector: without `salidaSin3D` the
             window was marked as asked and neither the 3D viewer nor ShaderHub started. */
          sin3D = !viewerOutput.empty() && viewerOutput != cfg.pantalla;
        } else {
          /* (3.2.7) An output that is not confirmed 3D is left out, even when it is not in the kernel's list: before,
             an unknown output was assumed to be the 3D one, which started 3D on a 2D monitor or twice on the Samsung. */
          sin3D = !pantallas::is3D(viewerOutput, pv);
        }
        if (sin3D) salidaSin3D = !candidateOutput.empty() ? candidateOutput : viewerOutput;
      }
      const bool gameReady = !overGame || gameReadyToStart(w, candidateOutput, sin3D, now);
      if (waitingForOutput) {
        /* (3.2.7) KWin has not said which output the window is on: look again next time, do not guess the 3D monitor */
      } else if (sin3D && !ignoredApp(w, cfg.ignore) && now >= enfriadoHasta && gameReady && !freno.frenada(w.uuid, now)) {
        preguntadas.insert(w.uuid);
        /* (v1.18) and videos too, on any screen without 3D: the effects and the frame generation are valid for them. First
           it was only on the 3D monitor marked «sin soporte» (Rodolfo: «pressing monitor without 3d support spatialhub
           makes the pill not show anymore»; their log: «zen esta a pantalla completa en DP-4, que no tiene 3D: no se ofrece
           el 3D») and then on all of them: «poner un video a pantalla completa en el segundo monitor no muestra su pill».
           What is noted as flat 2D (`flat`) for that application is left alone */
        const auto fijaSin3D = cfg.porApp.find(strLower(w.appId));
        const bool planoSin3D = fijaSin3D != cfg.porApp.end() && fijaSin3D->second == "flat";
        /* (3.2.7) ShaderHub is a 2D viewer for screens without 3D, never 3D. It is only automatic when asked for
           (`shaderhub_auto = si`), or for an application with an explicit `auto = app:<mode>`; otherwise the window is
           left in 2D. Before, every full-screen app on a 2D screen got it. */
        const bool explicitApp = fijaSin3D != cfg.porApp.end() && fijaSin3D->second != "flat";
        const bool wantShaderHub = !planoSin3D && cfg.shaderHub && (cfg.shaderHubAuto || explicitApp);
        if (wantShaderHub && !dry && !salidaSin3D.empty()) {
          g_sesionSin3D = true;
          sesionSalida = salidaSin3D;
          desktopBeams.suspendOutput(salidaSin3D);
          hijo = spawnViewer(exe, w.uuid, "conv", cfg.red, cfg.cada, redActiva, salidaSin3D, redOtra, false, cfg.suavizado, &cfg, false,
                             std::string(), false, !overGame, overGame);
          hijoDesde = now;
          hijoUuid = w.uuid;
          hijoApp = strLower(w.appId);
          visorEscondidas = 0;
          std::printf("[serve] ShaderHub: la pastilla sin 3D para %s en %s (una pantalla sin 3D)\n", w.appId.c_str(), salidaSin3D.c_str());
        } else {
          std::printf("[serve] %s esta a pantalla completa en %s, que no tiene 3D: no se ofrece el 3D%s\n", w.appId.c_str(),
                      salidaSin3D.empty() ? "una pantalla" : salidaSin3D.c_str(),
                      planoSin3D ? " (y esa aplicacion esta apuntada como 2D plano: tampoco la pastilla de ShaderHub)"
                                 : !cfg.shaderHub ? " (y la pastilla de ShaderHub esta apagada: shaderhub = no)"
                                 : dry ? " (dry)" : !wantShaderHub ? " (y ShaderHub automatico esta apagado: shaderhub_auto = no)" : "");
        }
        std::fflush(stdout);
        if (hijo > 0 && unaVez) break;
      } else if (sin3D) {
        /* not yet (the game just put full screen, the cooling): it is looked at again */
      } else
      if (hasCandidate && !ignoredApp(w, cfg.ignore) && !preguntadas.count(w.uuid) &&
          now >= enfriadoHasta && gameReady &&
          !freno.frenada(w.uuid, now)) {   /* (v1.18) the brake of the game that loses full screen */
        preguntadas.insert(w.uuid);
        const std::string app = strLower(w.appId);
        if (tarjetaActualizacion || tarjetaAviso) {   /* the video's question rules over the notices */
          clearNotice();
          ov->hud().state().askActualizacion.clear();
          tarjetaActualizacion = false;
        }
        auto fija = cfg.porApp.find(app);
        if (!reabrirUuid.empty() && w.uuid == reabrirUuid && !dry) {
          /* the session the update cut: it is reopened exactly as it was, without asking */
          desktopBeams.suspendOutput(viewerOutput);
          hijo = spawnViewer(exe, w.uuid, reabrirModo, cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo, cfg.suavizado, &cfg,
                             false, std::string(), false, !overGame, overGame);
          hijoDesde = now;
          hijoUuid = w.uuid;
          hijoApp = strLower(w.appId);
          visorEscondidas = 0;
          std::printf("[serve] reabierto en %s tras la actualizacion (%s)\n", reabrirModo.c_str(), app.c_str());
          std::fflush(stdout);
          reabrirUuid.clear();
        } else if (const playclaim::Claim claim = overGame || dry ? playclaim::Claim{} : playclaim::read(rutaEstadoOdyssey("play-claim"));
                   claim && claim.pid == (long)w.pid) {
          /* (2.8.5) the mpv that `spatialhub play` opened: it asked for 3D, so no card and no 2D note, and the usual video
             settings */
          const std::string mode = playclaim::viewerMode(claim, fija == cfg.porApp.end() ? std::string() : fija->second);
          desktopBeams.suspendOutput(viewerOutput);
          hijo = spawnViewer(exe, w.uuid, mode, cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo, cfg.suavizado, &cfg,
                             false, std::string(), false, true, false);
          hijoDesde = now;
          hijoUuid = w.uuid;
          hijoApp = app;
          visorEscondidas = 0;
          std::printf("[serve] play: 3D (%s) for mpv PID %ld | %s\n", mode.c_str(), claim.pid, w.title.c_str());
          std::fflush(stdout);
          if (hijo > 0 && unaVez) break;
        } else if (fija != cfg.porApp.end() && fija->second == "flat") {
          std::printf("[serve] %s esta marcada como 2D plano: no se hace nada\n", app.c_str());
          std::fflush(stdout);
        } else if (!overGame &&
                   ((cfg.videosAuto && fija == cfg.porApp.end()) ||
                    (cfg.modo != "flat" && !(fija == cfg.porApp.end() && cfg.modo == "ask" && hayTarjeta))) &&
                   !dry) {
          /* experimental branch: always automatic (Rodolfo: «it should override, will always be auto now»), except with `modo = flat`
             set by hand (v1.16, PR #2): then what is not noted stays in 2D. (v1.61, Noa3's PR #4) With `videos_auto = si` (the switch of
             the tray's menu) videos and YouTube go by themselves even with `modo = flat`; what that application has noted by hand
             rules. (v1.16) And the first time of a video application (with nothing noted), before it the card at the top right: 3D or
             2D, and whether it is remembered (Rodolfo, about Noa3's PR #2: «he is right, it must be a popup first so that the overlay
             appears only after selecting ... and remembering, please make a consistent option to the pill»). Until it is chosen
             nothing is touched: neither viewer, nor lens, nor scaler, nor the panel's mode.
             Neither a card nor the mode kept for the application: the viewer starts as normal video, looks at the first seconds
             and, if it is a split video, changes by itself. Games go on their own way. */
          desktopBeams.suspendOutput(viewerOutput);
          hijo = spawnViewer(exe, w.uuid, "detectar", cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo,
                             cfg.suavizado, &cfg, false, std::string(), false, true, priorityGame(w));   /* (v1.16) a video, always */
          hijoDesde = now;
          hijoUuid = w.uuid;
          hijoApp = strLower(w.appId);
          visorEscondidas = 0;
          std::printf("[serve] lanzando 3D por %s | %s: el tipo de video lo decide el visor en los primeros segundos\n",
                      w.appId.c_str(), w.title.c_str());
          std::fflush(stdout);
          if (hijo > 0 && unaVez) break;
        } else if (fija != cfg.porApp.end()) {
          if (dry) {
            std::printf("[serve] (dry) %s ya está ajustada a %s, no se pregunta\n", app.c_str(), fija->second.c_str());
            std::fflush(stdout);
            if (unaVez) break;
          } else {
            desktopBeams.suspendOutput(viewerOutput);
            hijo = spawnViewer(exe, w.uuid, fija->second, cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo, cfg.suavizado, &cfg,
                               false, app + ":" + fija->second, true, !overGame, overGame);
            hijoDesde = now;
            hijoUuid = w.uuid;
            hijoApp = strLower(w.appId);
            visorEscondidas = 0;
          hijoApp = strLower(w.appId);
          visorEscondidas = 0;
            std::printf("[serve] lanzando 3D (%s) sin preguntar por %s\n", fija->second.c_str(), app.c_str());
            std::fflush(stdout);
            if (hijo > 0 && unaVez) break;
          }
        } else if (cfg.modo == "ask" && hayTarjeta) {
          /* the title is the card's factory one («¿Qué tipo de vídeo estás viendo?»); below, in small letters, the window
             being asked about */
          std::string titulo;
          std::string cuerpo = w.title.empty() ? w.appId : w.title;
          ov->setRemember(true);   /* (v1.16) «Recordar» comes set: what is chosen is valid for the next times */
          colorDelModo(), ov->showAsk(titulo, cuerpo);
          tarjetaUuid = w.uuid;
          tarjetaApp = app;
          tarjetaT = now;
          std::printf("[serve] tarjeta puesta por %s | %s (%s) · pantalla %s\n", w.appId.c_str(),
                      w.title.c_str(), w.uuid.c_str(), ov->outputName().c_str());
          if (!ov->askVisible())
            std::printf("[serve] el compositor no llego a poner la tarjeta: %s\n", ov->lastError().c_str());
          std::fflush(stdout);
        } else if (cfg.modo == "ask") {
          std::string id = "odysseyvk-" + w.uuid.substr(0, 8);
          std::vector<std::pair<std::string, std::string>> botones = {
              {"sbs", "3D lado a lado"}, {"tb", "3D arriba y abajo"}, {"conv", "Vídeo normal a 3D"},
              {"flat", "2D plano"}};
          std::string titulo = "¿Poner en 3D?";
          std::string cuerpo = w.title.empty() ? w.appId : w.title;
          cuerpo += "  ·  " + std::to_string(w.w) + "x" + std::to_string(w.h);
          if (nt.send(id, titulo, cuerpo, botones, &err)) {
            idUuid[id] = w.uuid;
            avisoId = id;
            avisoUuid = w.uuid;
            avisoT = now;
            std::printf("[serve] avisando por %s | %s (%s)\n", w.appId.c_str(), w.title.c_str(), w.uuid.c_str());
            std::fflush(stdout);
          } else {
            std::fprintf(stderr, "[serve] aviso rechazado: %s\n", err.c_str());
            std::fflush(stderr);
          }
        } else if (cfg.modo == "flat") {
          std::printf("[serve] 2D plano: sin lente, scaler ni cambio de modo (%s)\n", w.appId.c_str());
          std::fflush(stdout);
          if (unaVez) break;
        } else if (dry) {
          std::printf("[serve] (dry) habria lanzado modo %s por %s | %s\n", cfg.modo.c_str(), w.appId.c_str(),
                      w.title.c_str());
          std::fflush(stdout);
          if (unaVez) break;
        } else {
          desktopBeams.suspendOutput(viewerOutput);
          hijo = spawnViewer(exe, w.uuid, cfg.modo, cfg.red, cfg.cada, redActiva, viewerOutput, redOtra, cfg.rastreo, cfg.suavizado, &cfg,
                             false, std::string(), false, !overGame, overGame);
          hijoDesde = now;
          hijoUuid = w.uuid;
          hijoApp = strLower(w.appId);
          visorEscondidas = 0;
          std::printf("[serve] lanzando 3D (%s) por %s | %s\n", cfg.modo.c_str(), w.appId.c_str(), w.title.c_str());
          std::fflush(stdout);
          if (hijo > 0 && unaVez) break;
        }
        if (hijo > 0) sesionSalida = viewerOutput;
      }
    }

    /* The watcher tells its own things —which session it has open, on which screen and with which network— in its own file,
       so that the settings window knows whether its overlay button is set or removed. The viewer tells its own in `estado`;
       here goes what only the hub knows. */
    if (now - hubEstadoDesde >= 1.0) {
      hubEstadoDesde = now;
      char hora[32] = {0};
      const std::time_t t = std::time(nullptr);
      std::tm tmLocal{};
      localtime_r(&t, &tmLocal);
      std::strftime(hora, sizeof hora, "%Y-%m-%d %H:%M:%S", &tmLocal);
      std::string txt = "# Lo que esta haciendo el vigilante (lo escribe el hub, no el visor).\n";
      txt += std::string("hora = ") + hora + "\n";
      txt += "servicio = corriendo\n";
      txt += std::string("sesion = ") + (hijo > 0 ? (desk ? "full3d" : forzado ? "escritorio" : "video") : "ninguna") + "\n";
      txt += std::string("desktop_depth_view = ") + (depthPreview.visible() ? "si" : "no") + "\n";
      if (depthPreview.visible()) {
        // A requested display is published at once: its layer opens on the next turn of this loop.
        const std::string &requested = depthPreview.requestedOutput();
        txt += "desktop_depth_output = " + (requested.empty() ? depthPreview.displayedOutput() : requested) + "\n";
        txt += "desktop_depth_divider = " + std::to_string((int)std::lround(padDesk.desktopDepthSplit() * 100.0f)) + "\n";
      }
      txt += "desktop_depth_blend = " + std::to_string((int)std::lround(depthPreview.imageBlend() * 100.0f)) + "\n";
      const char *activity = "idle";
      if (hijo > 0) {
        if (desk) activity = "full3d";
        else if (forzado) activity = "desktop";
        else activity = viewerOverGame ? "game" : "video";
        for (const WindowInfo &window : wm.windows()) {
          if (window.pid != static_cast<uint32_t>(hijo) || !window.mapped || window.minimized() || window.w <= 1 || window.h <= 1) continue;
          const std::string output = outputOf(window);
          if (output.empty()) continue;
          txt += "runtime_output = " + output + "\n";
          break;
        }
      }
      txt += std::string("runtime_activity = ") + activity + "\n";
      if (hijo > 0) txt += "runtime_viewer_pid = " + std::to_string(hijo) + "\n";
      txt += "ventana = " + (hijoUuid.empty() ? std::string("-") : hijoUuid) + "\n";
      txt += "sesion_modo = " + (hijo > 0 && !g_modoVisor.empty() ? g_modoVisor : std::string("-")) + "\n";
      txt += "pantalla = " + (cfg.pantalla.empty() ? std::string("(la del panel)") : cfg.pantalla) + "\n";
      txt += "modo = " + cfg.modo + "\n";
      if (WindowInfo w{}; gameWindow(w)) {   /* (v1.55) the panel says that the game moves with the monitor */
        txt += "juego = " + w.appId + "\n";
        txt += "juego_en = " + outputOf(w) + "\n";
        if (!gameMove.busy()) fitShape(w);
        if (shapeNow.valid() && shapeStarted.valid() && strLower(w.appId) == "gamescope")
          txt += "interior = " + std::to_string(shapeNow.w) + "x" + std::to_string(shapeNow.h) + "\narranco = " + std::to_string(shapeStarted.w) + "x" +
                 std::to_string(shapeStarted.h) + "\nalterno = " + (toggleStep >= 3 ? "si" : "no") + "\n";
      }
      txt += "red = " + std::to_string(redElegida) + "\n";   /* 1 or 2, the same words as the pill and the viewer */
      txt += "modelo = " + (redActiva.empty() ? std::string("(la de la pastilla)") : redActiva) + "\n";
      ajuste::escribirEstadoHub(txt);
    }
  }

  wm.setOnChange({});
  wm.setOnGeometryChange({});
  if (!avisoId.empty()) nt.remove(avisoId);
  if (hayTarjeta) ov->hideAsk();
  children.stopAll();   /* (2.8.0) plugins' services */
  if (hijo > 0) {
    ::kill(hijo, SIGTERM);
    int st = 0;
    ::waitpid(hijo, &st, 0);
  }
  restoreVideoStack();
  if (restoringStack) {
    wm.settle(15, 8);
    verifyVideoStackRestored();
  }
  /* When the service stops the viewer goes with us and restores the panel by itself; if it did not get to do it (systemd
     killed it, or it crashed before), the monitor stayed in 3D mode until the restart. */
  /* And we remove our informer from the disk: while the service lives we write in `hub` once per second, and if the file
     stayed after stopping, the settings window would believe there is still a watcher with some open session. */
  {
    std::error_code ec;
    std::filesystem::remove(ajuste::rutaHub(), ec);
  }
  devolverPanelHuerfano("el servicio se detuvo");
  if (!dry) full3dkde::restore();
  std::printf("[serve] detenido\n");
  std::fflush(stdout);
  return 0;
#endif
}

/* (v1.63) the screen tests of the lens. Rodolfo: «guarda estas pruebas para tenerlas siempre». The script is installed with their
   pictures next to it (share/odysseyvk/screentest); from the build, the repository's */
static int cmdScreenTest(int argc, char **argv) {
#ifdef _WIN32
  (void)argc; (void)argv;
  std::fprintf(stderr, "the screen tests are not on Windows yet\n");
  return 1;
#else
  char buf[4096];
  const ssize_t n = ::readlink("/proc/self/exe", buf, sizeof buf - 1);
  if (n <= 0) return 1;
  const std::string exe(buf, (size_t)n), folder = exe.substr(0, exe.rfind('/'));
  for (const char *d : {"/../share/odysseyvk/screentest/screentest.sh", "/../tools/screentest.sh", "/../arbol/tools/screentest.sh"}) {
    const std::string script = folder + d;
    if (::access(script.c_str(), R_OK) != 0) continue;
    ::setenv("ODYSSEYVK_BIN", exe.c_str(), 1);
    std::vector<char *> args = {const_cast<char *>("bash"), const_cast<char *>(script.c_str())};
    for (int i = 0; i < argc; i++) args.push_back(argv[i]);
    args.push_back(nullptr);
    ::execvp("bash", args.data());
    break;
  }
  std::fprintf(stderr, "screentest.sh is not installed: run install.sh again\n");
  return 1;
#endif
}

int main(int argc, char **argv) {
#ifdef __linux__
  /* (v1.64) the permission that odysseyvk-priority passes on is this process's, until it has its queue: not that of what it starts */
  prctl(PR_CAP_AMBIENT, PR_CAP_AMBIENT_CLEAR_ALL, 0, 0, 0);
#endif
  if (argc < 2) {
    std::fputs(kUsage, stdout);
    return 2;
  }
  std::string cmd = argv[1];
  if (cmd == "-h" || cmd == "--help" || cmd == "help") {
    std::fputs(kUsage, stdout);
    return 0;
  }
  if (cmd == "--version" || cmd == "-v" || cmd == "version") {
    std::printf("%s %s\n", hubidentity::kAppId, ODYSSEYVK_VERSION);
    return 0;
  }
  /* Launchers written before the commands were English-only call `odysseyvk juego`. This hidden path keeps those games
     starting until their launch options are rewritten; it is not in the help, the docs or anything generated. */
  const bool legacyName = hubidentity::basename(argv[0]) == hubidentity::kLegacyAppId;
  if (cmd == "juego" || legacyName) {
    std::fprintf(stderr, "[compat] `%s %s` is deprecated: running `spatialhub %s`. Launch options are rewritten to the new command%s\n",
                 hubidentity::kLegacyAppId, cmd.c_str(), cmd == "juego" ? "game" : cmd.c_str(),
                 cmd == "juego" ? " when Steam closes" : "");
    if (cmd == "juego" || cmd == "game") integ::ponerMarca();   // the service rewrites the Steam launch options when Steam closes
    if (cmd == "juego") cmd = "game";
  }
  // The game wrapper must inherit its launcher's environment, before any Wayland setup.
  if (cmd == "game") return cmdJuego(argc - 2, argv + 2);
  ::setenv("GLFW_APPLICATION_ID", hubidentity::kAppId, 1);
  migrarDatosDeViejoNombre();
  /* the interface's language (v1.07): `idioma =` of serve.conf, English if it is not there */
  idioma::cargar();
  /* The panel's orders talk to KWin over Wayland: we make sure of the socket in the environment. */
  const std::string waylandSocket = ensureWaylandEnv();

  /* Commands and options are English only (2.6.29, Rodolfo: «cosas como `odysseyvk juego` no deberían existir puesto que todo
     se migró a inglés»): the Spanish aliases are gone. */
  if (cmd == "screentest") return cmdScreenTest(argc - 2, argv + 2);
#ifdef HAVE_OPENCV
  if (cmd == "headrecord") return cmdHeadRecord(argc - 2, argv + 2);   /* (3.1.2) the tracker is OpenCV's: without it there is nothing to record */
  if (cmd == "headstream") return cmdHeadStream(argc - 2, argv + 2);
  if (cmd == "keyboard") return cmdTeclado(argc - 2, argv + 2);   /* (2.0) KWin starts it: the controller's keyboard */
#endif
  if (cmd == "ctl") {
    if (argc < 3) {
      std::fputs(kUsage, stdout);
      return 2;
    }
    std::string sub = argv[2];
    if (sub == "lens") return cmdLens(argc - 3, argv + 3);
    if (sub == "scaler") return cmdScaler(argc - 3, argv + 3);
    if (sub == "edgesync") return cmdEdgeSync(argc - 3, argv + 3);
    if (sub == "ir") return cmdIr(argc - 3, argv + 3);
    if (sub == "calib") return cmdCalib(argc - 3, argv + 3);
    if (sub == "camera") return cmdCamera(argc - 3, argv + 3);
    if (sub == "camera-preview") return cmdVistaCamara(argc - 3, argv + 3);
#ifdef HAVE_OPENCV
    if (sub == "track") return cmdTrack(argc - 3, argv + 3);
#endif
    if (sub == "panel") return cmdPanel(argc - 3, argv + 3);
    if (sub == "windows") return cmdWindows(argc - 3, argv + 3);
    if (sub == "notify") return cmdNotify(argc - 3, argv + 3);
#ifdef HAVE_WAYLAND_WM
    if (sub == "video") return cmdVideo(argc - 3, argv + 3);
    if (sub == "capture-rate") return cmdFlujo(argc - 3, argv + 3);
    if (sub == "window") return cmdVentana(argc - 3, argv + 3);
    if (sub == "show-viewer") return cmdAparece(argc - 3, argv + 3);
    if (sub == "stacking") return cmdApilamiento(argc - 3, argv + 3);
    if (sub == "outputs") return cmdSalidas(argc - 3, argv + 3);
    if (sub == "moveto") return cmdMoveTo(argc - 3, argv + 3);
    if (sub == "raise-window") return cmdRaiseWindow(argc - 3, argv + 3);   /* (3.0.34) */
    if (sub == "gamescope") return cmdGamescope(argc - 3, argv + 3);
    if (sub == "overlay") return cmdOverlay(argc - 3, argv + 3);
    if (sub == "veil-test") return cmdVeloPrueba(argc - 3, argv + 3);
#endif
    if (sub == "capture") return cmdCapture(argc - 3, argv + 3);
    if (sub == "capture-gl") return cmdCaptureGl(argc - 3, argv + 3);
    if (sub == "vkprobe") return cmdVkProbe(argc - 3, argv + 3);
    if (sub == "hud") return cmdHudSelfTest(argc - 3, argv + 3);
    /* (2.0) `ctl pad-mouse [SECONDS]`: the controller as the desktop's mouse alone, without the service (to try it before installing): the
       same thread, its line of buttons and the on-screen keyboard's link, for that long (30 s); with a game in front it rests, as in the
       service (and ⊙ + Y takes the controller from the game for the keyboard) */
    if (sub == "pad-mouse") {
      const double secs = argc > 3 ? std::max(1.0, std::atof(argv[3])) : 30.0;
      {
        PadDesk desk;
        PadGameFocus gameFocus;
        desk.start();
        desk.listen = true, desk.mouse = true;
        std::printf("[mando] desktop controls for %.0f s: left stick for the pointer, right stick for scrolling, View for the guide\n", secs);
        std::fflush(stdout);
        PadDeskHints hints;   /* and the line of its buttons, as in the service */
        PadOutputWatch output;
        const auto hub = ajuste::leerEstadoHub();
        const auto target = hub.find("pantalla"), pid = hub.find("runtime_viewer_pid");
        const std::string main3d = target == hub.end() ? "" : target->second;
        const pid_t viewer = pid == hub.end() ? -1 : (pid_t)std::strtol(pid->second.c_str(), nullptr, 10);
        const auto settings = ajuste::leerServeConf();
        const auto fast = settings.find("exp_sin_red");
        const bool performance = fast != settings.end() && (fast->second == "si" || fast->second == "suelo" || fast->second == "imagen");
        WindowMonitor wm;
        std::string err;
        const bool watching = wm.open(&err);
        if (!watching) std::printf("[mando] no look at the windows (%s): the desktop is always the mouse's\n", err.c_str());
        auto mono = [] {
          struct timespec ts {};
          clock_gettime(CLOCK_MONOTONIC, &ts);
          return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
        };
        /* ended with a signal too it goes out the long way: the desktop's cursor, if it put ours, goes back (DeskCursor) */
        static std::atomic<bool> quit{false};
        std::signal(SIGTERM, [](int) { quit = true; });
        std::signal(SIGINT, [](int) { quit = true; });
        for (const double end = mono() + secs; mono() < end && !quit;) {
          std::string guideVideoWindow;
          if (watching) {
            wm.waitAndDispatch(0);
            WindowInfo active = padActiveWindow(wm);
            desk.mouse = !gameFocus.matches(active) && !padBigPicture(active);
            desk.video = desk.mouse && padVideoWindow(active);
            if (desk.video) guideVideoWindow = active.uuid;
            desk.setMediaWindow(desk.video ? active : WindowInfo{});
            desk.applyWindowSize(wm, active, desk.mouse && !desk.video);
          }
          const double now = mono();
          hints.step(desk, now, output.step(now, desk.controlsActive), main3d, viewer, performance, false, guideVideoWindow);
          std::this_thread::sleep_for(std::chrono::milliseconds(80));
        }
      }
      std::printf("[mando] done\n");
      return 0;
    }
    if (sub == "desk") return cmdDeskCapture(argc - 3, argv + 3);
    if (sub == "effects") return cmdPruebaEfectos(argc - 3, argv + 3);
    if (sub == "keyboard") return Overlay::pruebaTeclado(argc > 3 ? argv[3] : "es");
    if (sub == "depth-planes") return cmdPlanos(argc - 3, argv + 3);
    if (sub == "tuning") return cmdAjuste(argc - 3, argv + 3);
    if (sub == "shortcuts") return cmdAtajos(argc - 3, argv + 3);
    if (sub == "status") return cmdEstado();
    if (sub == "models") return cmdModelos();
    if (sub == "preferences") return cmdPreferencias(argc - 3, argv + 3);
    if (sub == "desktop") return cmdEscritorio(argc - 3, argv + 3);
    if (sub == "pill") return cmdCapa(argc - 3, argv + 3);
    if (sub == "player-bar") {
      /* `ctl player-bar save [N]`: asks the open viewer to leave N small copies of the frame (16 if not said) to tune the
         player's bar detector; `ctl player-bar` says where. */
      const std::string que = argc > 3 ? strLower(argv[3]) : std::string();
      if (que != "save") {
        std::printf("usage: spatialhub ctl player-bar save [N]   (writes captures to %s)\n", ajuste::rutaBarra().c_str());
        return que.empty() ? 0 : 2;
      }
      const int cuantas = argc > 4 ? std::max(1, std::min(60, std::atoi(argv[4]))) : 16;
      /* with its time: the viewer only attends to the order if it is less than five minutes old */
      const std::string n = std::to_string(cuantas) + "@" + std::to_string((long long)std::time(nullptr));
      std::string err;
      if (!ajuste::escribir(std::map<std::string, double>(), std::string(), {{"barra", n}}, &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
      }
      std::printf("pedido: el visor guardara copias chicas del cuadro en %s mientras este en video dividido\n",
                  ajuste::rutaBarra().c_str());
      return 0;
    }
    if (sub == "net" || sub == "network") {
      /* `ctl net`: which depth network there is; `ctl net download`: downloads the open one to its folder, through the
         same path as the settings panel's button (v0.92), and waits for it to end. (v1.16) In English, `ctl net download
         [fp16|fp32]` (Rodolfo: «change to english in this command»); the usual one is still valid */
      const std::string que = argc > 3 ? strLower(argv[3]) : std::string();
      const bool hay = prefs::redAbiertaPresente();
      if (que != "download") {
        /* (v1.18) the one used by default is FP32 if it is there; if not, FP16 */
        std::printf("red abierta (Depth Anything V2 pequena%s): %s\n  %s\n", prefs::redFp32Presente() ? ", fp32" : (prefs::redLigeraPresente() ? ", fp16" : ""),
                    hay ? "en su sitio" : "FALTA", rutaRedNuestra().c_str());
        std::printf("se baja de %s\n", prefs::kUrlRedFp32);
        if (!prefs::redFp32Presente())
          std::printf("  spatialhub ctl net download   Recommended model (FP32, 99 MB)\n");
        if (!prefs::redLigeraPresente())
          std::printf("  spatialhub ctl net download fp16   Lightweight model (50 MB)\n");
        /* (v1.16) the video one */
        const prefs::Valores vv = prefs::leer();
        std::printf("red para videos: %s\n", vv.modeloVideo.empty() ? (prefs::redVideoPresente() ? "bajada, sin poner" : "ninguna")
                                                                  : vv.modeloVideo.c_str());
        if (!prefs::redVideoPresente())
          std::printf("  spatialhub ctl net download video   Video Depth Anything Small (117 MB, experimental, video only)\n");
        return hay ? 0 : 1;
      }
      /* (v1.16) `ctl net download fp32`: the full precision one (99 MB); anything else, the usage (from Noa3's PR #2) */
      const std::string precision = argc > 4 ? strLower(argv[4]) : std::string("fp32");   /* (v1.18) the default one, FP32 */
      if (argc > 5 || (precision != "fp16" && precision != "fp32" && precision != "video")) {
        std::fprintf(stderr, "usage: spatialhub ctl net download [fp16|fp32|video]\n");
        return 2;
      }
      /* (v1.16) `video`: the videos-only network (small Video Depth Anything, 117 MB); it stays set for videos */
      const int cual = precision == "video" ? 2 : (precision == "fp32" ? 1 : 0);
      auto presente = [cual] { return cual == 2 ? prefs::redVideoPresente() : (cual == 1 ? prefs::redFp32Presente() : prefs::redLigeraPresente()); };
      const std::string destino = cual == 2 ? rutaRedVideo() : (cual == 1 ? rutaRedVieja() : rutaRedLigera());
      const bool fp32 = cual == 1;
      if (presente()) {
        std::printf("ya esta: %s\n", destino.c_str());
        return 0;
      }
      std::string err;
      if (!prefs::descargar(cual, &err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 1;
      }
      std::printf("descargando %s\n", cual == 2 ? prefs::kUrlRedVideo : (fp32 ? prefs::kUrlRedFp32 : prefs::kUrlRedAbierta));
      while (prefs::descargaEnMarcha()) {
        if (prefs::vigilarDescarga()) {
          std::printf("  %s\n", prefs::textoDescarga().c_str());
          std::fflush(stdout);
        }
        ::usleep(500000);
      }
      if (cual == 2 && presente()) {   /* downloaded: it stays set for videos, as from the panel */
        std::string aviso;
        prefs::ponerRedVideo(destino, &aviso);
        std::printf("%s\n", aviso.c_str());
      }
      return presente() ? 0 : 1;
    }
    if (sub == "3d") return cmd3D(argc - 3, argv + 3);
    if (sub == "legacy") return cmdLegado(argc - 3, argv + 3);
    if (sub == "depthmap") return cmdMapa(argc - 3, argv + 3);
    std::fprintf(stderr, "unknown ctl command: %s\n", sub.c_str());
    return 2;
  }
  if (cmd == "text-detect")
    return cmdTexto(argc - 2, argv + 2);
  if (cmd == "player-bar-detect")
    return cmdBarra(argc - 2, argv + 2);
  if (cmd == "settings")
    return cmdAjustes(argc - 2, argv + 2);
  if (cmd == "stores") return cmdStores(argc - 2, argv + 2);   /* (1.98) */
  if (cmd == "--stores-refresh") return accounts::refreshMain(argc >= 3 ? argv[2] : "");   /* (1.98) what the panel starts */
  if ((cmd == "--stores-install" || cmd == "--stores-uninstall") && argc >= 4)
    return accounts::installMain(argv[2], argv[3], argc >= 5 ? argv[4] : argv[3], cmd == "--stores-uninstall");
  if (cmd == "integrations")
    return cmdIntegraciones(argc - 2, argv + 2);
  if (cmd == "mako") return cmdMako(argc - 2, argv + 2);
  if (cmd == "plugin") return cmdPlugin(argc - 2, argv + 2);   /* (2.8.0) */
  if (cmd == "report") return cmdReport(argc - 2, argv + 2);   /* (3.0.14) */
  if (cmd == "smoke") return cmdGuard(argc - 2, argv + 2);
  if (cmd == "crash") return cmdCrash(argc - 2, argv + 2);    /* (3.0.56) the games Smoke saw die */     /* (3.0.24) Smoke, the layer's crash monitor */
  if (cmd == "effects") return cmdEfectos(argc - 2, argv + 2);
  if (cmd == "neural") return cmdNeural(argc - 2, argv + 2);   /* (2.6.19) */
  if (cmd == "depth-planes")
    return cmdPlanos(argc - 2, argv + 2);
  if (cmd == "depthmap")
    return cmdMapa(argc - 2, argv + 2);
  if (cmd == "service") return cmdService(argc - 2, argv + 2);   /* (v1.95) */
  if (cmd == "update") return cmdActualizar(argc - 2, argv + 2);
  if (cmd == "uninstall") return cmdDesinstalar(argc - 2, argv + 2);
  if (cmd == "rollback") return cmdVolver(argc - 2, argv + 2);
  if (cmd == "environment") {   /* (v1.18) what this desktop offers and what works on it (entorno.h) */
    ensureWaylandEnv();
    const char *prueba = std::getenv("ODYSSEYVK_ENTORNO_PRUEBA");
    const entorno::Visto visto = prueba ? entorno::deTexto(prueba) : entorno::mira();
    std::fputs(entorno::texto(visto, entorno::evalua(visto)).c_str(), stdout);
    return 0;
  }
  if (cmd == "displays") {   /* (v1.18) the connected screens and which one does 3D (pantallas.h) */
    const std::vector<pantallas::Pantalla> v = pantallas::lista();
    if (v.empty()) std::printf("no se sabe de ninguna pantalla conectada\n");
    for (const pantallas::Pantalla &p : v) {
      std::printf("%-10s %-4s %-16s %4dx%-4d  %s\n", p.conector.c_str(), p.fabricante.c_str(), p.nombre.c_str(), p.ancho, p.alto,
                  p.clase == pantallas::Con3D ? "3D" : p.clase == pantallas::Candidata ? "monitor 3D sin gafas: todavia no" : "sin 3D");
      if (p.row && !p.row->confirmed) {   /* a candidate of the table: what is known of it */
        std::printf("           %s (%s%04x), %s\n", p.row->name, p.fabricante.c_str(), p.producto,
                    p.trial ? "on trial: `probar_3d = si`" : "its 3D can be tried: `probar_3d = si` in serve.conf, at your own risk");
        if (pantallas::pitchMismatch(p))
          std::printf("           by its EDID a pixel is %.5f cm and the table says %.5f: it is another model, its 3D will not come out well\n",
                      p.edidPitch, p.row->pxPcm);
      }
    }
    return 0;
  }   /* (v1.18) to a stored earlier version */
  if (cmd == "attrs") {
    ViewerOpts o{};
    if (!parseViewerFlags(argc - 2, argv + 2, o)) return 2;
    return cmdAttrs(o);
  }
  if (cmd == "weave") {
    ViewerOpts o{};
    if (!parseViewerFlags(argc - 2, argv + 2, o)) return 2;
    return cmdWeavePng(o);
  }
  if (cmd == "serve") return cmdServe(argc - 1, argv + 1);
  if (cmd == "capture3d") {
#ifndef HAVE_CAPTURE
    (void)argc; (void)argv;
    std::fprintf(stderr, "compilado sin soporte de captura (hace falta libpipewire-0.3 y plasma-wayland-protocols)\n");
    return 1;
#else
    ViewerOpts o{};
    if (!parseViewerFlags(argc - 2, argv + 2, o)) return 2;
    std::string uuid;
    WindowInfo wi{};
    bool haveWin = false;
    if (!pickWindow(argc - 2, argv + 2, uuid, wi, haveWin)) return 1;
    o.captureUuid = uuid;
    if (!o.no3d && !o.noPanel && !o.noLens && !o.noScaler && !o.legado && std::getenv("ODYSSEYVK_SAME_VIEWER_RETURN")) {
      if (!haveWin) {
        WindowMonitor wm;
        if (wm.open()) {
          wm.settle(30);
          haveWin = wm.find(uuid, wi);
        }
      }
      o.desktopReturn = haveWin && videoprofile::youtubeTitle(wi.title);
    }
    return hasFlag(argc - 2, argv + 2, "--gl") ? runViewer(o, SourceKind::Capture)
                                               : runViewerVk(o, SourceKind::Capture);
#endif
  }
  if (cmd == "screensaver") {   /* (1.98) saver.h */
    if (!entorno::desktop(entorno::mira())) {
      std::fprintf(stderr, "the screen savers cannot be done on this desktop (see spatialhub environment)\n");
      return 1;
    }
    return cmdSaver(argc - 2, argv + 2);
  }
  if (cmd == "full3d") {   /* (2.0, in the making) Full 3D mode: the desktop of the 3D monitor (desk3d.h) */
#ifndef HAVE_CAPTURE
    std::fprintf(stderr, "built without capture: Full 3D mode needs it\n");
    return 1;
#else
    ViewerOpts o{};
    std::vector<char *> rest;
    for (int i = 2; i < argc; i++)
      if (std::strcmp(argv[i], "--any")) rest.push_back(argv[i]);   /* for tests: on a screen that is not a 3D one too */
    if (!parseViewerFlags((int)rest.size(), rest.data(), o)) return 2;
    const entorno::Visto seen = entorno::mira();
    if (!entorno::full3d(seen)) {
      std::fprintf(stderr, "Full 3D mode cannot be done on this desktop (see spatialhub environment)\n");
      return 1;
    }
    std::string why;
    o.output = desk3d::Session::pick(o.output, hasFlag(argc - 2, argv + 2, "--any"), &why);
    if (o.output.empty()) {
      std::fprintf(stderr, "%s\n", why.c_str());
      return 1;
    }
    o.desktop = true, o.fmtGiven = true;
    o.conver = false;   /* --model is the videos' network here: the screen is not converted whole */
    return runViewerVk(o, SourceKind::Capture);
#endif
  }
  if (cmd == "play") return cmdPlay(argc - 2, argv + 2, argv[0]);
  if (cmd == "test" || cmd == "doctor") {
    ViewerOpts o{};
    if (!parseViewerFlags(argc - 2, argv + 2, o)) return 2;
    if (cmd == "doctor") return cmdDoctor(o, waylandSocket);
    return hasFlag(argc - 2, argv + 2, "--gl") ? runViewer(o, SourceKind::Test)
                                               : runViewerVk(o, SourceKind::Test);
  }
  std::fputs(kUsage, stderr);
  return 2;
}
