// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Koppelt het venster Preekgegevens aan BUTT: instellingen, agenda, lijsten, de
// wachtrij voor de songtitel en de haken in update_song() en het verbinden.

#include "preek.h"

#include "butt.h"
#include "FLTK/fl_callbacks.h"
#include "preek_core.h"
#include "preek_net.h"
#include "preek_store.h"
#include "preek_window.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Window.H>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace preek {

namespace {

const double TICK_SECONDS = 2.0;
const std::time_t RETRY_SECONDS = 10; // tussen twee pogingen om de titel te versturen

struct Module {
    bool inited = false;
    Settings settings;
    Saved saved;
    Lists lists;
    TitleQueue queue;
    std::string ini_path;
    std::string lists_path;
    Fl_Window *main_window = nullptr;
    Fl_Box *main_label = nullptr;
    bool busy = false;          // agenda wordt opgehaald
    bool user_touched = false;  // de vrijwilliger heeft zelf iets ingevuld
    std::time_t last_attempt = 0;
    std::string status;
};

Module m;

std::string dirname_of(const char *path)
{
    if (path == nullptr) {
        return ".";
    }
    std::string p(path);
    size_t slash = p.find_last_of("/\\");
    return slash == std::string::npos ? "." : p.substr(0, slash);
}

std::string today()
{
    return today_iso(std::time(nullptr));
}

void set_status(const std::string &text)
{
    m.status = text;
    window_set_status(text);
}

std::string main_label_text()
{
    if (!m.queue.has_title()) {
        return "Nog geen preekgegevens";
    }
    if (m.queue.pending()) {
        return "Wordt verstuurd: " + m.queue.title();
    }
    return "Nu verstuurd: " + m.queue.title();
}

void refresh_main_label()
{
    if (m.main_label != nullptr) {
        m.main_label->copy_label(main_label_text().c_str());
        m.main_label->redraw();
    }
}

// Alleen de sprekers/series die de website gaf (of de cache) worden getoond.
void apply_lists()
{
    window_set_lists(m.lists.series, m.lists.speakers);
}

// Titel uit de velden opbouwen. Geeft een lege string als er iets ontbreekt.
bool title_from_fields(std::string &line, std::string &iso_out, std::string &error)
{
    std::string datum;
    std::string serie;
    std::string titel;
    std::string spreker;
    window_get_fields(datum, serie, titel, spreker);

    if (!parse_date_nl(datum, iso_out)) {
        error = "Datum klopt niet. Gebruik dd-mm-jjjj.";
        return false;
    }
    if (trim(titel).empty()) {
        error = "Vul een titel in.";
        return false;
    }
    line = format_song_title(titel, spreker, serie, iso_out);
    return true;
}

// Stuurt de titel naar de server via update_song(), in de GUI-thread.
void send_timeout(void *)
{
    if (!connected || !m.queue.pending()) {
        return;
    }
    update_song(nullptr);
}

void trigger_send()
{
    if (!connected || !m.queue.pending()) {
        return;
    }
    std::time_t now = std::time(nullptr);
    if (m.last_attempt != 0 && now - m.last_attempt < RETRY_SECONDS) {
        return;
    }
    m.last_attempt = now;
    Fl::add_timeout(0.0, send_timeout);
}

void persist_saved()
{
    if (!save_ini(m.ini_path, m.settings, m.saved)) {
        // Niet fataal: het geluid gaat voor. De gegevens staan nog in het venster.
        std::fprintf(stderr, "preek: kon %s niet schrijven\n", m.ini_path.c_str());
    }
}

void apply_dienst_to_fields(const Dienst &d, const std::string &iso)
{
    window_set_fields(iso_to_nl(iso), d.serie.empty() ? NO_SERIES : d.serie, d.titel, d.spreker);
}

void on_agenda_reply(const Reply &r, bool automatic)
{
    m.busy = false;
    window_set_busy(false);

    // Het antwoord is van een datum die de vrijwilliger inmiddels heeft veranderd.
    std::string now_iso;
    std::string datum;
    std::string serie;
    std::string titel;
    std::string spreker;
    window_get_fields(datum, serie, titel, spreker);
    if (!parse_date_nl(datum, now_iso) || now_iso != r.date) {
        return;
    }

    if (r.http == 404) {
        set_status("Geen dienst in de agenda voor deze datum.");
        return;
    }
    if (!r.ok) {
        set_status("Agenda niet bereikbaar, vul zelf in.");
        return;
    }
    Dienst d;
    if (!parse_dienst(r.body, d)) {
        set_status("Agenda niet bereikbaar, vul zelf in.");
        return;
    }

    if (automatic && m.user_touched) {
        return; // de vrijwilliger heeft intussen zelf ingevuld
    }
    apply_dienst_to_fields(d, r.date);

    if (automatic) {
        std::string line;
        std::string iso;
        std::string error;
        if (title_from_fields(line, iso, error)) {
            m.queue.set_title(line);
            refresh_main_label();
            set_status(connected ? "Wordt verstuurd…" : "Wordt verstuurd zodra BUTT live is");
            trigger_send();
            return;
        }
    }
    set_status("Uit de agenda ingevuld.");
}

void fetch_agenda(bool automatic)
{
    std::string datum;
    std::string serie;
    std::string titel;
    std::string spreker;
    window_get_fields(datum, serie, titel, spreker);

    std::string iso;
    if (!parse_date_nl(datum, iso)) {
        set_status("Datum klopt niet. Gebruik dd-mm-jjjj.");
        return;
    }
    if (m.busy) {
        return;
    }
    m.busy = true;
    window_set_busy(true);
    set_status("Agenda ophalen…");

    std::string url = build_url(m.settings.base_url, Kind::Agenda, iso);
    fetch_async(url, Kind::Agenda, iso, [automatic](const Reply &r) {
        on_agenda_reply(r, automatic);
    });
}

void fetch_lists()
{
    std::string base = m.settings.base_url;
    fetch_async(build_url(base, Kind::Series, ""), Kind::Series, "", [](const Reply &r) {
        if (!r.ok) {
            return; // de cache blijft staan
        }
        std::vector<std::string> names;
        if (parse_names(r.body, names)) {
            m.lists.series = names;
            save_lists(m.lists_path, m.lists);
            apply_lists();
        }
    });
    fetch_async(build_url(base, Kind::Speakers, ""), Kind::Speakers, "", [](const Reply &r) {
        if (!r.ok) {
            return;
        }
        std::vector<std::string> names;
        if (parse_names(r.body, names)) {
            m.lists.speakers = names;
            save_lists(m.lists_path, m.lists);
            apply_lists();
        }
    });
}

void on_send()
{
    m.user_touched = true;

    std::string line;
    std::string iso;
    std::string error;
    if (!title_from_fields(line, iso, error)) {
        set_status(error);
        return;
    }

    std::string datum;
    std::string serie;
    std::string titel;
    std::string spreker;
    window_get_fields(datum, serie, titel, spreker);

    m.queue.set_title(line);
    m.saved.day = today();
    m.saved.datum = iso;
    m.saved.serie = clean_field(serie) == NO_SERIES ? "" : clean_field(serie);
    m.saved.titel = trim(titel);
    m.saved.spreker = clean_field(spreker);
    persist_saved();
    refresh_main_label();

    if (connected) {
        set_status("Versturen…");
        m.last_attempt = 0;
        trigger_send();
    }
    else {
        set_status("Wordt verstuurd zodra BUTT live is");
    }
}

void on_window_action_fetch()
{
    m.user_touched = true;
    fetch_agenda(false);
}

// Elke twee seconden: live-bolletje, opnieuw proberen na een mislukte verzending.
void tick(void *)
{
    window_set_live(connected);
    if (connected && m.queue.pending()) {
        trigger_send();
    }
    Fl::repeat_timeout(TICK_SECONDS, tick);
}

} // namespace

void init(const char *cfg_path, Fl_Window *main_window)
{
    if (m.inited) {
        return;
    }
    m.inited = true;
    m.main_window = main_window;

    net_init();

    std::string dir = dirname_of(cfg_path);
    m.ini_path = dir + "/preek.ini";
    m.lists_path = dir + "/preek-lijsten.json";

    load_ini(m.ini_path, m.settings, m.saved);
    load_lists(m.lists_path, m.lists);

    WindowActions actions;
    actions.fetch_agenda = on_window_action_fetch;
    actions.send = on_send;
    window_create(actions);
    apply_lists();

    std::string t = today();
    if (!m.saved.day.empty() && m.saved.day == t && !m.saved.titel.empty()) {
        // Zelfde dag: de laatst verstuurde gegevens terugzetten en opnieuw versturen.
        m.user_touched = true;
        window_set_fields(iso_to_nl(m.saved.datum), m.saved.serie, m.saved.titel, m.saved.spreker);
        std::string iso = m.saved.datum;
        std::string line = format_song_title(m.saved.titel, m.saved.spreker, m.saved.serie, iso);
        m.queue.set_title(line);
        set_status("Wordt verstuurd zodra BUTT live is");
    }
    else {
        // Nieuwe dag: beginnen bij de agenda.
        window_set_fields(iso_to_nl(t), "", "", "");
        if (m.settings.auto_agenda) {
            fetch_agenda(true);
        }
        else {
            set_status("Vul de gegevens in en klik op Versturen.");
        }
    }

    fetch_lists();

    if (m.settings.auto_open) {
        window_show(main_window);
    }
    Fl::add_timeout(TICK_SECONDS, tick);
    refresh_main_label();
}

void attach_main_window(Fl_Window *main_window)
{
    if (main_window == nullptr) {
        return;
    }
    // Onderaan het hoofdvenster een strook met de knop Preek en de huidige titel.
    const int strip = 48;
    int old_h = main_window->h();
    main_window->begin();
    main_window->size(main_window->w(), old_h + strip);

    Fl_Button *open = new Fl_Button(8, old_h + 8, 96, 32, "Preek");
    open->callback([](Fl_Widget *, void *) {
        window_show(m.main_window);
    });

    m.main_label = new Fl_Box(112, old_h + 8, main_window->w() - 120, 32, "");
    m.main_label->box(FL_NO_BOX);
    m.main_label->labelsize(16);
    m.main_label->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    main_window->end();
    refresh_main_label();
}

bool song_override(char *buf, size_t len)
{
    if (!m.queue.has_title() || buf == nullptr || len == 0) {
        return false;
    }
    std::snprintf(buf, len, "%s", m.queue.title().c_str());
    return true;
}

void song_result(int ret)
{
    if (ret == 0) {
        m.queue.mark_sent(std::time(nullptr));
        set_status("Verstuurd om " + clock_hhmm(m.queue.last_sent()));
    }
    else {
        m.queue.mark_failed();
        set_status("Versturen mislukt, probeert het opnieuw");
    }
    refresh_main_label();
}

void on_connected()
{
    m.queue.on_connected();
    if (m.queue.pending()) {
        set_status("Wordt verstuurd…");
        m.last_attempt = 0;
        refresh_main_label();
        trigger_send();
    }
}

} // namespace preek
