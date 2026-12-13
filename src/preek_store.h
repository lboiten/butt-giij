// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Opslag voor het venster Preekgegevens. Alles staat in eigen bestanden naast het
// BUTT-instellingenbestand; het instellingenbestand van BUTT zelf wordt niet gewijzigd.
//   preek.ini        instellingen en de laatst verstuurde gegevens
//   preek-lijsten.json  laatst opgehaalde series en sprekers (voor als er geen internet is)

#ifndef PREEK_STORE_H
#define PREEK_STORE_H

#include <string>
#include <vector>

namespace preek {

struct Settings {
    std::string base_url = "https://luisteren.geloofinijsselstein.nl";
    bool auto_open = true;   // venster Preekgegevens openen bij het starten
    bool auto_agenda = true; // dienst van vandaag ophalen bij het starten
    bool autostart_buffer = false; // automatisch verbinden in stand-by (buffer) in plaats van live
};

// Laatst verstuurde gegevens. day is de dag (JJJJ-MM-DD) waarop ze zijn bewaard.
struct Saved {
    std::string day;
    std::string datum; // JJJJ-MM-DD
    std::string serie;
    std::string titel;
    std::string spreker;
};

struct Lists {
    std::vector<std::string> series;
    std::vector<std::string> speakers;
};

// Leest preek.ini. Ontbrekende sleutels krijgen de standaardwaarde. Geeft false als
// het bestand niet bestaat of niet te lezen is (de standaarden worden dan gebruikt).
bool load_ini(const std::string &path, Settings &settings, Saved &saved);

// Schrijft preek.ini. Geeft false bij een schrijffout.
bool save_ini(const std::string &path, const Settings &settings, const Saved &saved);

// Leest de lijsten uit de cache. Geeft false als er geen (geldige) cache is.
bool load_lists(const std::string &path, Lists &lists);

// Schrijft de lijsten naar de cache.
bool save_lists(const std::string &path, const Lists &lists);

} // namespace preek

#endif
