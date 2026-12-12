// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Zet alle vensters van BUTT in de huisstijl. Alleen uiterlijk, geen werking.

#ifndef PREEK_THEME_H
#define PREEK_THEME_H

#include <FL/Enumerations.H>

class flgui;

namespace preek {

// Kleuren, lettertypen en randen voor heel FLTK. Mag vaker worden aangeroepen.
void theme_colors();

// Werkt de widgets van BUTT bij. Aanroepen na new flgui() en voor show().
void theme_apply(flgui *gui);

// Kleur van de verbindknop als BUTT uitzendt (zelfde oranje als het bolletje Live).
Fl_Color theme_live_color();

// Kleur van de verbindknop tijdens stand-by (licht oranje).
Fl_Color theme_standby_color();

} // namespace preek

#endif
