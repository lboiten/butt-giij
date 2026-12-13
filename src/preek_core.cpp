// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md

#include "preek_core.h"

#include "third_party/nlohmann/json.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace preek {

const char *const DEFAULT_BASE_URL = "https://luisteren.geloofinijsselstein.nl";
const char *const NO_SERIES = "Geen serie";
const char *const VOORGANGER = "Ewoud Holsappel";
// update_song() in BUTT gebruikt een buffer van 512 bytes; dit blijft ruim binnen de grens.
const size_t MAX_SONG_BYTES = 400;

namespace {

void append_utf8(std::string &out, unsigned long cp)
{
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    }
    else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
    else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

bool is_leap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int days_in_month(int y, int m)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && is_leap(y)) {
        return 29;
    }
    return days[m - 1];
}

// Kort en veilig: geeft false bij niet-cijfers of te lange getallen.
bool parse_uint(const std::string &s, int &out)
{
    if (s.empty() || s.size() > 6) {
        return false;
    }
    int v = 0;
    for (char c : s) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
        v = v * 10 + (c - '0');
    }
    out = v;
    return true;
}

// Veelvoorkomende benoemde entiteiten in namen en titels (Nederlands en typografie).
unsigned long named_entity(const std::string &ent)
{
    struct Named {
        const char *name;
        unsigned long cp;
    };
    static const Named table[] = {
        {"nbsp", 0xA0},    {"eacute", 0xE9}, {"egrave", 0xE8}, {"ecirc", 0xEA}, {"euml", 0xEB},
        {"iacute", 0xED},  {"igrave", 0xEC}, {"iuml", 0xEF},   {"oacute", 0xF3}, {"ograve", 0xF2},
        {"ouml", 0xF6},    {"ocirc", 0xF4},  {"uacute", 0xFA}, {"uuml", 0xFC},   {"aacute", 0xE1},
        {"agrave", 0xE0},  {"auml", 0xE4},   {"acirc", 0xE2},  {"ccedil", 0xE7}, {"ntilde", 0xF1},
        {"Eacute", 0xC9},  {"Euml", 0xCB},   {"Ouml", 0xD6},   {"Uuml", 0xDC},    {"Auml", 0xC4},
        {"lsquo", 0x2018}, {"rsquo", 0x2019}, {"ldquo", 0x201C}, {"rdquo", 0x201D},
        {"ndash", 0x2013}, {"mdash", 0x2014}, {"hellip", 0x2026}, {"laquo", 0xAB}, {"raquo", 0xBB},
        {"copy", 0xA9},    {"euro", 0x20AC},
    };
    for (const auto &n : table) {
        if (ent == n.name) {
            return n.cp;
        }
    }
    return 0;
}

std::string json_string_or_empty(const nlohmann::json &j, const char *key)
{
    if (!j.contains(key)) {
        return "";
    }
    const nlohmann::json &v = j[key];
    if (v.is_string()) {
        return v.get<std::string>();
    }
    return "";
}

} // namespace

std::string trim(const std::string &s)
{
    size_t b = 0;
    size_t e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) {
        ++b;
    }
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) {
        --e;
    }
    return s.substr(b, e - b);
}

std::string clean_field(const std::string &s)
{
    std::string out = s;
    for (char &c : out) {
        if (c == '|') {
            c = '/';
        }
    }
    return trim(out);
}

std::string format_song_title(const std::string &titel, const std::string &spreker,
                              const std::string &serie, const std::string &iso_date)
{
    std::string t = clean_field(titel);
    std::string sp = clean_field(spreker);
    std::string se = clean_field(serie);
    if (se == NO_SERIES) {
        se = "";
    }

    std::string rest = " | " + sp + " | " + se + " | " + trim(iso_date);
    size_t allowed = MAX_SONG_BYTES > rest.size() ? MAX_SONG_BYTES - rest.size() : 0;
    if (t.size() > allowed) {
        size_t cut = allowed;
        // Niet midden in een UTF-8-teken afbreken.
        while (cut > 0 && (static_cast<unsigned char>(t[cut]) & 0xC0) == 0x80) {
            --cut;
        }
        t = trim(t.substr(0, cut));
    }
    return t + rest;
}

bool parse_date_nl(const std::string &text, std::string &iso_out)
{
    std::string s = trim(text);
    // Splits op -, / of .
    std::string parts[3];
    int n = 0;
    std::string cur;
    for (char c : s) {
        if (c == '-' || c == '/' || c == '.') {
            if (n >= 2) {
                return false;
            }
            parts[n++] = cur;
            cur.clear();
        }
        else {
            cur += c;
        }
    }
    if (n != 2) {
        return false;
    }
    parts[2] = cur;

    int d = 0;
    int m = 0;
    int y = 0;
    if (!parse_uint(parts[0], d) || !parse_uint(parts[1], m) || !parse_uint(parts[2], y)) {
        return false;
    }
    if (parts[2].size() != 4 || y < 1900 || y > 2999) {
        return false;
    }
    if (m < 1 || m > 12 || d < 1 || d > days_in_month(y, m)) {
        return false;
    }

    char buf[40]; // ruim: GCC 12 rekent met het grootst mogelijke int
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    iso_out = buf;
    return true;
}

std::string iso_to_nl(const std::string &iso)
{
    // Verwacht JJJJ-MM-DD
    if (iso.size() != 10 || iso[4] != '-' || iso[7] != '-') {
        return iso;
    }
    return iso.substr(8, 2) + "-" + iso.substr(5, 2) + "-" + iso.substr(0, 4);
}

std::string today_iso(std::time_t now)
{
    std::tm tm_now = *std::localtime(&now);
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm_now.tm_year + 1900, tm_now.tm_mon + 1, tm_now.tm_mday);
    return buf;
}

std::string clock_hhmm(std::time_t t)
{
    std::tm tm_t = *std::localtime(&t);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", tm_t.tm_hour, tm_t.tm_min);
    return buf;
}

std::string html_unescape(const std::string &s)
{
    std::string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] != '&') {
            out += s[i++];
            continue;
        }
        size_t semi = s.find(';', i);
        if (semi == std::string::npos || semi - i > 10) {
            out += s[i++];
            continue;
        }
        std::string ent = s.substr(i + 1, semi - i - 1);
        bool handled = true;
        if (ent == "amp") {
            out += '&';
        }
        else if (ent == "lt") {
            out += '<';
        }
        else if (ent == "gt") {
            out += '>';
        }
        else if (ent == "quot") {
            out += '"';
        }
        else if (ent == "apos") {
            out += '\'';
        }
        else if (unsigned long named = named_entity(ent)) {
            append_utf8(out, named);
        }
        else if (ent.size() > 1 && ent[0] == '#') {
            unsigned long cp = 0;
            bool ok = true;
            if (ent[1] == 'x' || ent[1] == 'X') {
                if (ent.size() == 2) {
                    ok = false;
                }
                for (size_t k = 2; ok && k < ent.size(); ++k) {
                    if (!std::isxdigit(static_cast<unsigned char>(ent[k]))) {
                        ok = false;
                    }
                    else {
                        char h = ent[k];
                        unsigned long v = (h >= '0' && h <= '9') ? static_cast<unsigned long>(h - '0')
                                          : static_cast<unsigned long>(std::tolower(static_cast<unsigned char>(h)) - 'a' + 10);
                        cp = cp * 16 + v;
                    }
                }
            }
            else {
                for (size_t k = 1; ok && k < ent.size(); ++k) {
                    if (!std::isdigit(static_cast<unsigned char>(ent[k]))) {
                        ok = false;
                    }
                    else {
                        cp = cp * 10 + static_cast<unsigned long>(ent[k] - '0');
                    }
                }
            }
            if (ok && cp > 0 && cp <= 0x10FFFF) {
                append_utf8(out, cp);
            }
            else {
                handled = false;
            }
        }
        else {
            handled = false;
        }

        if (handled) {
            i = semi + 1;
        }
        else {
            out += s[i++];
        }
    }
    return out;
}

bool parse_dienst(const std::string &json, Dienst &out)
{
    nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        return false;
    }
    Dienst d;
    d.titel = html_unescape(trim(json_string_or_empty(j, "titel")));
    if (d.titel.empty()) {
        return false;
    }
    d.spreker = html_unescape(trim(json_string_or_empty(j, "spreker")));
    d.serie = html_unescape(trim(json_string_or_empty(j, "serie")));
    d.aanvang = trim(json_string_or_empty(j, "aanvang"));
    out = d;
    return true;
}

bool parse_names(const std::string &json, std::vector<std::string> &out)
{
    nlohmann::json j = nlohmann::json::parse(json, nullptr, false);
    if (j.is_discarded() || !j.is_array()) {
        return false;
    }
    std::vector<std::string> names;
    for (const auto &item : j) {
        std::string name;
        if (item.is_string()) {
            name = item.get<std::string>();
        }
        else if (item.is_object() && item.contains("name") && item["name"].is_string()) {
            name = item["name"].get<std::string>();
        }
        name = trim(html_unescape(name));
        if (!name.empty()) {
            names.push_back(name);
        }
    }
    out = names;
    return true;
}

std::vector<std::string> speaker_choices(const std::vector<std::string> &names)
{
    std::vector<std::string> out;
    out.push_back(VOORGANGER);
    for (const auto &n : names) {
        bool dup = false;
        for (const auto &o : out) {
            if (o == n) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            out.push_back(n);
        }
    }
    return out;
}

std::vector<std::string> series_choices(const std::vector<std::string> &names)
{
    std::vector<std::string> out;
    out.push_back(NO_SERIES);
    for (const auto &n : names) {
        if (n == NO_SERIES) {
            continue;
        }
        bool dup = false;
        for (const auto &o : out) {
            if (o == n) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            out.push_back(n);
        }
    }
    return out;
}

bool StandbyWatch::update(double dt, bool standby, bool sound)
{
    if (!standby) {
        sound_for_ = 0;
        quiet_for_ = 0;
        return false;
    }
    if (sound) {
        quiet_for_ = 0;
        sound_for_ += dt;
    }
    else if (sound_for_ > 0) {
        quiet_for_ += dt;
        sound_for_ += dt;
        if (quiet_for_ >= GAP_SECONDS) {
            sound_for_ = 0;
            quiet_for_ = 0;
        }
    }
    return sound_for_ >= WARN_SECONDS;
}

void TitleQueue::set_title(const std::string &line)
{
    title_ = line;
    pending_ = !line.empty();
}

void TitleQueue::on_connected()
{
    if (has_title()) {
        pending_ = true;
    }
}

void TitleQueue::mark_sent(std::time_t when)
{
    pending_ = false;
    sent_at_ = when;
}

} // namespace preek
