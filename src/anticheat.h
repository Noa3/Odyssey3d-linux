/* anticheat.h — (v1.18) el anticheat de cada juego de Steam (ver capa/anticheat.h, que es quien lo reconoce).
   Rodolfo: «los juegos con dlss que tienen anticheat deberían usar una alternativa para la profundidad y que no se
   detecte». En esos juegos la capa de OdysseyVK no entra (integ::efectivo le quita ODYSSEYVK=1) y la profundidad sale de
   la red, por fuera. Aqui, de un appid a su carpeta y a la cache de Steam. Para probarlo solo: tools/prueba_anticheat.cpp */
#pragma once

#include <string>

namespace anticheat {

/* el anticheat de ese juego de Steam: «EasyAntiCheat», «BattlEye», «VAC»... o vacio si no se le ve ninguno (o no es un
   juego instalado). Se guarda mientras no cambien su appmanifest (Steam lo reescribe al actualizar el juego) ni la cache
   de Steam */
std::string deJuego(const std::string &appid);
/* la carpeta de un juego instalado (steamapps/common/<installdir> de su biblioteca), o vacio */
std::string carpetaDeJuego(const std::string &appid);

}  // namespace anticheat
