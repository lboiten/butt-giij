// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Instellingen van BUTT lezen en schrijven voor de webapp: server, stream-info, geluidskaart,
// codec en het automatisch starten en stoppen. Schrijven gaat via het gewone
// instellingenbestand van BUTT; daarna start BUTT opnieuw (systemd op de Pi).

#ifndef PREEK_SETTINGS_H
#define PREEK_SETTINGS_H

#include <string>

namespace preek {

// Alle instellingen als JSON-tekst. Het wachtwoord van de server staat er nooit in.
std::string settings_json();

// Past de instellingen toe en slaat ze op. Geeft een foutmelding of "". Bij succes start BUTT
// een halve seconde later opnieuw. Alleen als er geen verbinding is.
std::string settings_apply(const std::string &json_text);

} // namespace preek

#endif
