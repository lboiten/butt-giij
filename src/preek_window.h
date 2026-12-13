// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Het paneel Preekgegevens (FLTK), ingebouwd in het hoofdvenster van BUTT.
// Het paneel bevat alleen de weergave; de logica staat in preek.cpp, dat via deze
// functies met het paneel praat.

#ifndef PREEK_WINDOW_H
#define PREEK_WINDOW_H

#include <functional>
#include <string>
#include <vector>

class Fl_Group;

namespace preek {

struct WindowActions {
    std::function<void()> fetch_agenda; // knop Ophalen uit agenda
    std::function<void()> send;         // knop Versturen
    std::function<void()> standby;      // knop Stand-by
    std::function<void()> go_live;      // knop Ga live
};

// Breedte en hoogte van het paneel in pixels.
int panel_width();
int panel_height();

// Bouwt het paneel op (x, y) in de groep of het venster dat nu open staat
// (tussen begin() en end()). Moet op de GUI-thread.
Fl_Group *panel_create(int x, int y, const WindowActions &actions);

// Velden lezen en zetten. Datum is dd-mm-jjjj zoals de vrijwilliger het ziet.
void window_set_fields(const std::string &datum_nl, const std::string &serie,
                       const std::string &titel, const std::string &spreker);
void window_get_fields(std::string &datum_nl, std::string &serie,
                       std::string &titel, std::string &spreker);

// Keuzelijsten voor serie en spreker (de eerste van elke lijst is al gekozen door de aanroeper).
void window_set_lists(const std::vector<std::string> &series,
                      const std::vector<std::string> &speakers);

// Statusregel onder de knoppen, in gewone taal.
void window_set_status(const std::string &text);

// De drie standen van de uitzending: bolletje in de kopbalk en de twee knoppen eronder.
enum class Air { Off, Standby, Live, Prayer };
void window_set_air(Air air);

// Kopbalk oranje met "Je bent niet live!": er is al een tijd geluid tijdens stand-by.
void window_set_warning(bool on);

// Knoppen aan- of uitzetten (tijdens het ophalen uit de agenda).
void window_set_busy(bool busy);

} // namespace preek

#endif
