// GIIJ: unittests voor src/preek_core.cpp (titelformaat, datums, JSON, wachtrij).
// Bouwen en draaien: zie scripts/run-tests.sh

#include "preek_core.h"

#include <cstdio>
#include <cstring>
#include <string>

using namespace preek;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                           \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                     \
    } while (0)

#define CHECK_EQ(a, b)                                                                        \
    do {                                                                                      \
        ++checks;                                                                             \
        std::string _a = (a);                                                                 \
        std::string _b = (b);                                                                 \
        if (_a != _b) {                                                                       \
            ++failures;                                                                       \
            std::fprintf(stderr, "FAIL %s:%d: %s\n   got:  [%s]\n   want: [%s]\n", __FILE__, __LINE__, #a, _a.c_str(), _b.c_str()); \
        }                                                                                     \
    } while (0)

static bool valid_utf8(const std::string &s)
{
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t n = 0;
        if (c < 0x80) {
            n = 0;
        }
        else if ((c >> 5) == 0x6) {
            n = 1;
        }
        else if ((c >> 4) == 0xE) {
            n = 2;
        }
        else if ((c >> 3) == 0x1E) {
            n = 3;
        }
        else {
            return false;
        }
        if (i + n >= s.size()) {
            return false;
        }
        for (size_t k = 1; k <= n; ++k) {
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0) != 0x80) {
                return false;
            }
        }
        i += n + 1;
    }
    return true;
}

static void test_format()
{
    CHECK_EQ(format_song_title("Ik ben bij je!", "Ewoud Holsappel", "Advent", "2026-12-06"),
             "Ik ben bij je! | Ewoud Holsappel | Advent | 2026-12-06");
    // Lege serie blijft leeg, het voorbeeld uit de specificatie
    CHECK_EQ(format_song_title("Vrede", "Desiree Onvlee", "", "2026-10-25"),
             "Vrede | Desiree Onvlee |  | 2026-10-25");
    CHECK_EQ(format_song_title("Vrede", "Desiree Onvlee", NO_SERIES, "2026-10-25"),
             "Vrede | Desiree Onvlee |  | 2026-10-25");
    // Een | die iemand zelf typt wordt /
    CHECK_EQ(format_song_title("Licht | Donker", "A|B", "Serie|X", "2026-01-01"),
             "Licht / Donker | A/B | Serie/X | 2026-01-01");
    // Spaties aan begin en eind weg
    CHECK_EQ(format_song_title("   Titel  ", "  Naam ", "  Serie ", "2026-01-01"),
             "Titel | Naam | Serie | 2026-01-01");
    // Eén woord
    CHECK_EQ(format_song_title("X", "Y", "", "2026-01-01"), "X | Y |  | 2026-01-01");
    // Namen met accenten blijven UTF-8
    CHECK_EQ(format_song_title("Één", "Desirée Onvlée", "Gewoon", "2026-10-25"),
             "Één | Desirée Onvlée | Gewoon | 2026-10-25");
}

static void test_format_long()
{
    std::string longt;
    for (int i = 0; i < 200; ++i) {
        longt += "ë";  // 2 bytes per teken
    }
    std::string out = format_song_title(longt, "Ewoud Holsappel", "Advent", "2026-12-06");
    CHECK(out.size() <= MAX_SONG_BYTES);
    CHECK(valid_utf8(out));
    CHECK(out.size() > 4 + 3 + 17 + 10);
    CHECK(out.substr(out.size() - 10) == "2026-12-06");
    CHECK(out.find(" | Ewoud Holsappel | Advent | 2026-12-06") != std::string::npos);
}

static void test_dates()
{
    std::string iso;
    CHECK(parse_date_nl("13-12-2026", iso) && iso == "2026-12-13");
    CHECK(parse_date_nl("1-1-2026", iso) && iso == "2026-01-01");
    CHECK(parse_date_nl("13/12/2026", iso) && iso == "2026-12-13");
    CHECK(parse_date_nl("13.12.2026", iso) && iso == "2026-12-13");
    CHECK(parse_date_nl(" 06-12-2026 ", iso) && iso == "2026-12-06");
    CHECK(parse_date_nl("29-02-2028", iso) && iso == "2028-02-29");
    CHECK(!parse_date_nl("29-02-2027", iso));
    CHECK(!parse_date_nl("31-04-2026", iso));
    CHECK(!parse_date_nl("00-01-2026", iso));
    CHECK(!parse_date_nl("13-13-2026", iso));
    CHECK(!parse_date_nl("13-12-26", iso));
    CHECK(!parse_date_nl("13-12", iso));
    CHECK(!parse_date_nl("2026-12-13", iso));
    CHECK(!parse_date_nl("", iso));
    CHECK(!parse_date_nl("abc", iso));
    CHECK(!parse_date_nl("13-12-2026-1", iso));
    CHECK_EQ(iso_to_nl("2026-12-13"), "13-12-2026");
    CHECK_EQ(iso_to_nl("nonsense"), "nonsense");
}

static void test_dienst_json()
{
    Dienst d;
    CHECK(parse_dienst(R"({"titel":"Ik ben bij je!","spreker":"Ewoud Holsappel","serie":"Advent","aanvang":"2026-12-13T10:00:00"})", d));
    CHECK_EQ(d.titel, "Ik ben bij je!");
    CHECK_EQ(d.spreker, "Ewoud Holsappel");
    CHECK_EQ(d.serie, "Advent");
    CHECK_EQ(d.aanvang, "2026-12-13T10:00:00");

    CHECK(parse_dienst(R"({"titel":"Vrede","spreker":"Desiree Onvlee","serie":null,"aanvang":"2026-10-25T10:00:00"})", d));
    CHECK_EQ(d.serie, "");

    CHECK(parse_dienst(R"({"titel":"Ik &amp; jij","spreker":"Ann&eacute;","serie":""})", d));
    CHECK_EQ(d.titel, "Ik & jij");

    CHECK(!parse_dienst(R"({"spreker":"X"})", d));          // geen titel
    CHECK(!parse_dienst(R"({"titel":""})", d));             // lege titel
    CHECK(!parse_dienst("{kapot", d));                     // kapotte JSON
    CHECK(!parse_dienst("", d));
    CHECK(!parse_dienst("[1,2]", d));                      // verkeerd type
    CHECK(!parse_dienst("<html>404</html>", d));
    CHECK(parse_dienst(R"({"titel":"Ok","spreker":5,"serie":["x"]})", d));  // verkeerde typen: leeg
    CHECK_EQ(d.spreker, "");
    CHECK_EQ(d.serie, "");
}

static void test_names_json()
{
    std::vector<std::string> names;
    CHECK(parse_names(R"([{"name":"Ewoud Holsappel"},{"name":"Desir&eacute;e Onvlee"},{"name":"Gast"}])", names));
    CHECK(names.size() == 3);
    CHECK_EQ(names[0], "Ewoud Holsappel");
    CHECK_EQ(names[1], "Desir\xC3\xA9" "e Onvlee");
    CHECK(parse_names(R"(["Advent","Vastentijd"])", names));
    CHECK(names.size() == 2);
    CHECK(parse_names("[]", names) && names.empty());
    CHECK(!parse_names(R"({"name":"x"})", names));
    CHECK(!parse_names("niet json", names));
    CHECK(!parse_names("", names));
    // Lege of ontbrekende namen worden overgeslagen
    CHECK(parse_names(R"([{"name":"  "},{"x":1},{"name":"A"}])", names));
    CHECK(names.size() == 1 && names[0] == "A");
}

static void test_html_unescape()
{
    CHECK_EQ(html_unescape("a &amp; b"), "a & b");
    CHECK_EQ(html_unescape("&quot;x&quot;"), "\"x\"");
    CHECK_EQ(html_unescape("&#8217;"), "\xE2\x80\x99");
    CHECK_EQ(html_unescape("&#x2019;"), "\xE2\x80\x99");
    CHECK_EQ(html_unescape("&#xE9;"), "\xC3\xA9");
    CHECK_EQ(html_unescape("&onbekend; &"), "&onbekend; &");
    CHECK_EQ(html_unescape("&#0;"), "&#0;");
    CHECK_EQ(html_unescape("geen entiteit"), "geen entiteit");
}

static void test_choices()
{
    std::vector<std::string> sp = speaker_choices({"Desiree Onvlee", "Ewoud Holsappel", "Desiree Onvlee"});
    CHECK(sp.size() == 2);
    CHECK_EQ(sp[0], VOORGANGER);
    CHECK_EQ(sp[1], "Desiree Onvlee");

    std::vector<std::string> se = series_choices({"Advent", NO_SERIES, "Advent", "Kerst"});
    CHECK(se.size() == 3);
    CHECK_EQ(se[0], NO_SERIES);
    CHECK_EQ(se[1], "Advent");
    CHECK_EQ(se[2], "Kerst");

    CHECK(speaker_choices({}).size() == 1);
    CHECK(series_choices({}).size() == 1);
}

static void test_queue()
{
    TitleQueue q;
    CHECK(!q.pending());
    CHECK(!q.has_title());

    // Niet verbonden: titel wordt bewaard
    q.set_title("A | B |  | 2026-12-13");
    CHECK(q.pending());
    CHECK(q.has_title());

    // Verzonden
    q.mark_sent(1000);
    CHECK(!q.pending());
    CHECK(q.last_sent() == 1000);
    CHECK_EQ(q.title(), "A | B |  | 2026-12-13");

    // Herverbinden: opnieuw versturen
    q.on_connected();
    CHECK(q.pending());
    q.mark_failed();
    CHECK(q.pending());
    q.mark_sent(2000);
    CHECK(!q.pending());

    // Nieuwe titel is opnieuw te versturen
    q.set_title("C | D |  | 2026-12-13");
    CHECK(q.pending());

    // Wissen
    q.set_title("");
    CHECK(!q.pending());
    CHECK(!q.has_title());
    q.on_connected();
    CHECK(!q.pending());
}

static void test_standby_watch()
{
    auto run = [](StandbyWatch &w, double seconds, bool standby, bool sound) {
        bool r = false;
        for (double t = 0; t < seconds; t += 0.5) {
            r = w.update(0.5, standby, sound);
        }
        return r;
    };
    StandbyWatch w;
    CHECK(!run(w, 300, true, false));  // stilte: nooit waarschuwen
    CHECK(!run(w, 59, true, true));    // nog net niet
    CHECK(run(w, 2, true, true));      // een minuut geluid: waarschuwen
    CHECK(run(w, 10, true, false));    // spreekpauze: blijft staan
    CHECK(!run(w, 15, true, false));   // lange stilte: weg
    CHECK(!run(w, 30, true, true));    // en opnieuw beginnen
    CHECK(run(w, 40, true, true));
    CHECK(!run(w, 1, false, true));    // live: geen waarschuwing
    CHECK(!run(w, 30, true, true));    // terug naar stand-by begint op nul
    StandbyWatch kort;
    CHECK(!run(kort, 5, true, true));  // een tik op de microfoon
    CHECK(!run(kort, 300, true, false));
}

static void test_clock_and_today()
{
    std::string t = today_iso(1700000000);
    CHECK(t.size() == 10 && t[4] == '-' && t[7] == '-');
    CHECK(clock_hhmm(1700000000).size() == 5);
}

int main()
{
    test_format();
    test_format_long();
    test_dates();
    test_dienst_json();
    test_names_json();
    test_html_unescape();
    test_choices();
    test_queue();
    test_standby_watch();
    test_clock_and_today();

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
