// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Webapp voor de Raspberry Pi: een kleine webserver in BUTT zelf, voor bediening (buffer, aan,
// bidden, uit), preekgegevens, meters en instellingen vanaf een telefoon op hetzelfde netwerk.
// Alleen actief als de omgevingsvariabele GIIJ_WEB_PORT gezet is (zie pi/). Op Windows niet
// beschikbaar.

#ifndef PREEK_WEB_H
#define PREEK_WEB_H

#include <string>

namespace preek {

// Start de webserver op poort port. state_dir is de map van het BUTT-instellingenbestand; daar
// komt giij-web.json met de pincode. Aanroepen op de GUI-thread, één keer.
void web_start(int port, const std::string &state_dir);

} // namespace preek

#endif
