// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Koppelt het paneel Preekgegevens (in het hoofdvenster) aan BUTT: instellingen, agenda, lijsten, de
// wachtrij voor de songtitel en de haken in update_song() en het verbinden.

#include "preek.h"

#include "butt.h"
#include "FLTK/fl_callbacks.h"
#include "FLTK/fl_funcs.h"
#include "FLTK/flgui.h"
#include "cfg.h"
#include "port_audio.h"
#include "preek_core.h"
#include "preek_net.h"
#include "preek_store.h"
#include "preek_theme.h"
#include "preek_window.h"

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Window.H>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace preek {

namespace {

const double TICK_SECONDS = 2.0;
const double AIR_SECONDS = 0.5; // stand van de uitzending en de waarschuwing bijwerken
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
    bool panel_ready = false;
    bool busy = false;          // agenda wordt opgehaald
    bool user_touched = false;  // de vrijwilliger heeft zelf iets ingevuld
    std::time_t last_attempt = 0;
    std::string status;
    StandbyWatch watch;
};

Module m;

// Wordt ook door de audiothread gelezen (zie snd_mixer_thread).
std::atomic<bool> standby_on{false};

const char *const WAIT_FOR_LIVE = "Wordt verstuurd zodra BUTT live is";

// Horen de luisteraars ons?
bool on_air()
{
    return connected && !standby_on;
}

void refresh_air()
{
    window_set_air(!connected ? Air::Off : standby_on ? Air::Standby : Air::Live);
}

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
    if (!on_air() || !m.queue.pending()) {
        return;
    }
    update_song(nullptr);
}

void trigger_send()
{
    if (!on_air() || !m.queue.pending()) {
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
            set_status(on_air() ? "Wordt verstuurd…" : WAIT_FOR_LIVE);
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

    if (on_air()) {
        set_status("Versturen…");
        m.last_attempt = 0;
        trigger_send();
    }
    else {
        set_status(WAIT_FOR_LIVE);
    }
}

// Knop Stand-by: verbinden zonder geluid, of van live terug naar stilte.
void on_standby()
{
    if (standby_on) {
        return;
    }
    standby_on = true;
    if (connected) {
        fl_g->button_connect->color(theme_standby_color());
        fl_g->button_connect->redraw();
        print_info("Stand-by: luisteraars horen stilte", 0);
    }
    else if (!try_to_connect) {
        button_connect_cb(); // komt pas terug als er verbinding is, of als het niet lukt
        if (!connected && !try_to_connect) {
            standby_on = false;
        }
    }
    refresh_air();
}

// Knop Ga live, en de verbindknop van BUTT zelf.
void on_go_live()
{
    const bool was_standby = standby_on.exchange(false);
    if (!connected) {
        if (!try_to_connect) {
            button_connect_cb();
        }
    }
    else if (was_standby) {
        fl_g->button_connect->color(theme_live_color());
        fl_g->button_connect->redraw();
        print_info("Live: luisteraars horen het geluid", 0);
        // De titel is tijdens stand-by niet verstuurd; nu alsnog.
        if (m.queue.has_title()) {
            on_connected();
        }
        else if (cfg.main.song != nullptr) {
            Fl::add_timeout(cfg.main.song_delay, &update_song);
        }
    }
    refresh_air();
}

void on_window_action_fetch()
{
    m.user_touched = true;
    fetch_agenda(false);
}

// Elke twee seconden: opnieuw proberen na een mislukte verzending.
void tick(void *)
{
    trigger_send();
    Fl::repeat_timeout(TICK_SECONDS, tick);
}

// Elke halve seconde: stand van de uitzending, en waarschuwen bij geluid tijdens stand-by.
void air_tick(void *)
{
    refresh_air();
    window_set_warning(m.watch.update(AIR_SECONDS, standby_on, signal_detected));
    Fl::repeat_timeout(AIR_SECONDS, air_tick);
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

    if (!m.panel_ready) {
        return; // attach_main_window() is niet aangeroepen
    }
    apply_lists();

    std::string t = today();
    if (!m.saved.day.empty() && m.saved.day == t && !m.saved.titel.empty()) {
        // Zelfde dag: de laatst verstuurde gegevens terugzetten en opnieuw versturen.
        m.user_touched = true;
        window_set_fields(iso_to_nl(m.saved.datum), m.saved.serie, m.saved.titel, m.saved.spreker);
        std::string iso = m.saved.datum;
        std::string line = format_song_title(m.saved.titel, m.saved.spreker, m.saved.serie, iso);
        m.queue.set_title(line);
        set_status(WAIT_FOR_LIVE);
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

    Fl::add_timeout(TICK_SECONDS, tick);
    Fl::add_timeout(AIR_SECONDS, air_tick);
}

void attach_main_window(Fl_Window *main_window)
{
    if (main_window == nullptr || fl_g == nullptr || fl_g->info_output == nullptr || m.panel_ready) {
        return;
    }
    // Het paneel komt tussen de knoppen van BUTT en het logvenster. Het logvenster
    // schuift omlaag; de rest van BUTT blijft op zijn plek.
    Fl_Text_Display *log = fl_g->info_output;
    const int y0 = log->y();
    const int ph = panel_height();

    Fl_Widget *resizable = main_window->resizable();
    main_window->resizable(nullptr); // venster groter maken zonder dat het log meegroeit
    main_window->size(main_window->w(), main_window->h() + ph);
    log->position(log->x(), y0 + ph);

    WindowActions actions;
    actions.fetch_agenda = on_window_action_fetch;
    actions.send = on_send;
    actions.standby = on_standby;
    actions.go_live = on_go_live;
    // Alleen een klik op de verbindknop heft stand-by op. Niet via button_connect_cb(): die wordt ook
    // door het automatisch starten aangeroepen, en dat mag stand-by niet doorbreken.
    fl_g->button_connect->callback([](Fl_Widget *, void *) { on_go_live(); });
    main_window->begin();
    panel_create((main_window->w() - panel_width()) / 2, y0, actions);
    main_window->end();

    main_window->resizable(resizable);
    main_window->init_sizes();
    // Zelfde minimum als BUTT (276 = log + 64), nu met het paneel erbij
    main_window->size_range(main_window->w(), log->y() + 64, main_window->w(), 0);
    m.panel_ready = true;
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
}

void on_connected()
{
    refresh_air();
    if (standby_on) {
        print_info("Stand-by: verbonden, luisteraars horen stilte", 0);
    }
    m.queue.on_connected();
    if (m.queue.pending() && standby_on) {
        set_status(WAIT_FOR_LIVE);
    }
    else if (m.queue.pending()) {
        set_status("Wordt verstuurd…");
        m.last_attempt = 0;
        trigger_send();
    }
}

void on_disconnected()
{
    standby_on = false;
    refresh_air();
}

bool standby()
{
    return standby_on;
}

} // namespace preek
