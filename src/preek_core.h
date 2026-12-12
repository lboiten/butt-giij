// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Pure logica voor het venster Preekgegevens: titelformaat, datums, JSON-antwoorden
// van de website en de wachtrij voor de songtitel. Geen FLTK, geen netwerk, geen
// bestanden, zodat dit los te testen is (zie tests/test_preek_core.cpp).

#ifndef PREEK_CORE_H
#define PREEK_CORE_H

#include <ctime>
#include <string>
#include <vector>

namespace preek {

// Standaardadres van de website; instelbaar in preek.ini.
extern const char *const DEFAULT_BASE_URL;
// Keuze in de serielijst die betekent: geen serie.
extern const char *const NO_SERIES;
// De voorganger staat altijd bovenaan de sprekerslijst.
extern const char *const VOORGANGER;

// Haalt spaties en tabs aan begin en eind weg.
std::string trim(const std::string &s);

// Vervangt | door / en haalt spaties aan begin en eind weg.
std::string clean_field(const std::string &s);

// Bouwt de songtitel in het vaste formaat:
//   Titel | Spreker | Serie | JJJJ-MM-DD
// Een lege serie blijft leeg (zie de voorbeelden in de specificatie).
// Lange titels worden op een UTF-8-grens ingekort tot MAX_SONG_BYTES.
std::string format_song_title(const std::string &titel, const std::string &spreker,
                              const std::string &serie, const std::string &iso_date);
extern const size_t MAX_SONG_BYTES;

// Leest dd-mm-jjjj (ook d-m-jjjj, met -, / of . als scheiding) en zet die om naar
// JJJJ-MM-DD. Geeft false als het geen geldige kalenderdatum is.
bool parse_date_nl(const std::string &text, std::string &iso_out);

// JJJJ-MM-DD -> dd-mm-jjjj. Geeft de invoer terug als die niet klopt.
std::string iso_to_nl(const std::string &iso);

// Vandaag in lokale tijd als JJJJ-MM-DD, en de tijd als HH:MM.
std::string today_iso(std::time_t now);
std::string clock_hhmm(std::time_t t);

// Eén dienst uit GET /wp-json/giij/v1/dienst?datum=...
struct Dienst {
    std::string titel;
    std::string spreker;
    std::string serie; // leeg als er geen serie is
    std::string aanvang;
};

// Leest {"titel","spreker","serie","aanvang"}. serie mag null of leeg zijn.
// Geeft false bij kapotte JSON of als titel ontbreekt.
bool parse_dienst(const std::string &json, Dienst &out);

// Leest een lijst met namen. Accepteert [{"name":"..."}] (WordPress REST met
// _fields=name) en ["..."]. Namen worden ontdaan van HTML-entiteiten.
// Geeft false bij kapotte JSON of een ander formaat.
bool parse_names(const std::string &json, std::vector<std::string> &out);

// Zet &amp; &quot; &#8217; &#x2019; e.d. om naar UTF-8.
std::string html_unescape(const std::string &s);

// Bouwt de keuzelijst voor sprekers: voorganger eerst, daarna de rest zonder dubbelen.
std::vector<std::string> speaker_choices(const std::vector<std::string> &names);

// Bouwt de keuzelijst voor series: "Geen serie" eerst.
std::vector<std::string> series_choices(const std::vector<std::string> &names);

// Bewaakt stand-by: geeft een waarschuwing als er al een tijd geluid is terwijl we niet live zijn.
// Korte stiltes (spreekpauzes) tellen mee als geluid; na een lange stilte begint het opnieuw.
class StandbyWatch {
public:
    static constexpr double WARN_SECONDS = 60.0;
    static constexpr double GAP_SECONDS = 20.0;

    // Elke dt seconden aanroepen. Geeft true zolang de waarschuwing zichtbaar moet zijn.
    bool update(double dt, bool standby, bool sound);

private:
    double sound_for_ = 0; // seconden sinds het geluid begon (0 = geen geluid)
    double quiet_for_ = 0; // seconden stilte sinds het laatste geluid
};

// Wachtrij voor de songtitel. Bewaart de titel tot BUTT verbonden is en stuurt
// hem opnieuw na elke herverbinding.
class TitleQueue {
public:
    // Nieuwe titel (of leeg om te wissen). Een nieuwe titel moet worden verstuurd.
    void set_title(const std::string &line);
    bool has_title() const { return !title_.empty(); }
    const std::string &title() const { return title_; }

    // Moet er nu een titel naar de server?
    bool pending() const { return pending_ && has_title(); }

    // BUTT is (opnieuw) verbonden: de huidige titel moet opnieuw.
    void on_connected();
    // Server heeft de titel aangenomen.
    void mark_sent(std::time_t when);
    // Versturen mislukt: blijft in de wachtrij.
    void mark_failed() {}

    std::time_t last_sent() const { return sent_at_; }

private:
    std::string title_;
    bool pending_ = false;
    std::time_t sent_at_ = 0;
};

} // namespace preek

#endif
