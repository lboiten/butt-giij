// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Ingang voor de aanpassingen aan BUTT. De haken in de bestaande code roepen alleen
// de functies in deze header aan (gemarkeerd met // GIIJ:).

#ifndef PREEK_H
#define PREEK_H

#include <cstddef>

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

} // namespace preek

#endif
