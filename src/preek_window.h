// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Het venster Preekgegevens (FLTK). Het venster bevat alleen de weergave; de logica
// staat in preek.cpp, dat via deze functies met het venster praat.

#ifndef PREEK_WINDOW_H
#define PREEK_WINDOW_H

#include <functional>
#include <string>
#include <vector>

class Fl_Window;

namespace preek {

struct WindowActions {
    std::function<void()> fetch_agenda; // knop Ophalen uit agenda
    std::function<void()> send;         // knop Versturen
    std::function<void()> closed;       // venster gesloten met de kruisknop
};

// Bouwt het venster (verborgen). Moet op de GUI-thread.
void window_create(const WindowActions &actions);

// Toont het venster naast het hoofdvenster (of op de vorige plek).
void window_show(Fl_Window *main_window);
void window_hide();
bool window_visible();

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

// Oranje bolletje als BUTT uitzendt, grijs als niet.
void window_set_live(bool live);

// Knoppen aan- of uitzetten (tijdens het ophalen uit de agenda).
void window_set_busy(bool busy);

// Voor voorbeelden en controles van de vormgeving (zie tests/preview_window.cpp).
Fl_Window *window_widget();

} // namespace preek

#endif
