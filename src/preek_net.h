// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Netwerk voor het venster Preekgegevens: de drie adressen van de website, met
// libcurl in een eigen thread. Het antwoord komt via Fl::awake terug in de GUI-thread.
// Nooit in de audiothread of de GUI-thread zelf netwerk doen.

#ifndef PREEK_NET_H
#define PREEK_NET_H

#include <functional>
#include <string>

namespace preek {

enum class Kind {
    Series,   // GET /wp-json/wp/v2/serie?per_page=100&_fields=name
    Speakers, // GET /wp-json/wp/v2/spreker?per_page=100&_fields=name
    Agenda,   // GET /wp-json/giij/v1/dienst?datum=JJJJ-MM-DD
};

struct Reply {
    Kind kind = Kind::Series;
    long http = 0;       // 0 = geen verbinding of time-out
    bool ok = false;     // true alleen bij HTTP 200 en een afgeronde overdracht
    std::string body;    // ruwe tekst van het antwoord (ook bij fouten)
    std::string date;    // bij Agenda: de datum die is opgevraagd
};

// Maximaal 5 seconden wachten op een antwoord.
constexpr long REQUEST_TIMEOUT_SECONDS = 5;

// Bouwt het adres voor een soort, uitgaande van het basisadres.
std::string build_url(const std::string &base_url, Kind kind, const std::string &iso_date);

// Haalt het adres op in een eigen thread. done wordt aangeroepen in de GUI-thread.
void fetch_async(const std::string &url, Kind kind, const std::string &iso_date,
                 std::function<void(const Reply &)> done);

// Eenmalig aanroepen bij het starten van BUTT (libcurl global init).
void net_init();

} // namespace preek

#endif
