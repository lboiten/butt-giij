// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Ingang voor de aanpassingen aan BUTT. De haken in de bestaande code roepen alleen
// de functies in deze header aan (gemarkeerd met // GIIJ:).

#ifndef PREEK_H
#define PREEK_H

#include <cstddef>
#include <string>

class Fl_Window;

// Venstertitel en Over-tekst: dit is een aangepaste versie, geen officiële release.
#define GIIJ_WINDOW_TITLE "BUTT (Geloof in IJsselstein)"

namespace preek {

// Eenmalig, na het opbouwen van het hoofdvenster. cfg_path is het BUTT-instellingenbestand;
// de bestanden preek.ini en preek-lijsten.json komen naast dat bestand.
void init(const char *cfg_path, Fl_Window *main_window);

// Knop Preek en de regel met de huidige titel in het hoofdvenster.
void attach_main_window(Fl_Window *main_window);

// Aangeroepen vanuit update_song(): als er een preek-titel is, gebruikt die de songtitel.
// Geeft true als de titel is gezet in buf.
bool song_override(char *buf, size_t len);

// Aangeroepen na het versturen van een preek-titel met de resultaatcode van de server (0 = goed).
void song_result(int ret);

// Aangeroepen zodra BUTT (opnieuw) verbonden is.
void on_connected();

// Aangeroepen zodra er geen verbinding meer is of komt (niet bij een korte storing waarna
// BUTT zelf opnieuw verbindt). Stand-by vervalt: de volgende start is gewoon live.
void on_disconnected();

// Stand-by: wel verbonden, maar de server krijgt stilte. Alleen een vrijwilliger zet dit aan;
// automatisch starten gaat altijd direct live. Mag vanuit elke thread worden gelezen.
bool standby();

// Bidden: live, maar de server krijgt even stilte (privacy). Alleen tijdens live.
bool prayer();

// Stilte naar de server: stand-by of bidden. Gelezen door de audiothread.
bool silent();

// Bediening op afstand (webapp). Alleen op de GUI-thread aanroepen.
namespace remote {
// "standby", "live", "prayer_on", "prayer_off" of "off". Geeft een foutmelding of "".
std::string action(const std::string &name);
// Stand, meters, preekgegevens en de laatste regels van het log, als JSON-tekst.
std::string state_json();
// Preekgegevens invullen en versturen (zoals de knop Versturen). Geeft een foutmelding of "".
std::string sermon_send(const std::string &datum_nl, const std::string &serie,
                        const std::string &titel, const std::string &spreker);
// Ophalen uit agenda voor datum_nl.
std::string sermon_fetch(const std::string &datum_nl);
// Instellingen van preek.ini voor de webapp.
void get_settings(std::string &base_url, bool &auto_agenda, bool &autostart_buffer);
void set_settings(const std::string &base_url, bool auto_agenda, bool autostart_buffer);
// Is er een verbinding of wordt er verbonden?
bool busy();
} // namespace remote

// Schermloos (Raspberry Pi): meldingen van BUTT worden gelogd en vanzelf gesloten, en als de
// ingestelde geluidskaart ontbreekt, start BUTT elke minuut opnieuw om hem te zoeken.
void headless_early();
void headless_init();
bool headless();

} // namespace preek

#endif
