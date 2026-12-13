// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md

#include "preek_store.h"

#include "preek_core.h"
#include "third_party/nlohmann/json.hpp"

#include <FL/fl_utf8.h> // fl_fopen: ondersteunt UTF-8-paden op Windows (zoals parseconfig.cpp)

#include <cstdio>

namespace preek {

namespace {

bool read_file(const std::string &path, std::string &out)
{
    FILE *f = fl_fopen(path.c_str(), "rb");
    if (f == nullptr) {
        return false;
    }
    out.clear();
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
        out.append(buf, n);
    }
    std::fclose(f);
    return true;
}

bool write_file(const std::string &path, const std::string &data)
{
    // Eerst naar een tijdelijk bestand, dan vervangen: een half geschreven bestand
    // kan zo nooit de enige kopie worden.
    std::string tmp = path + ".tmp";
    FILE *f = fl_fopen(tmp.c_str(), "wb");
    if (f == nullptr) {
        return false;
    }
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = (std::fclose(f) == 0) && ok;
    if (!ok) {
        std::remove(tmp.c_str());
        return false;
    }
    std::remove(path.c_str());
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

// Regels met een newline in de waarde zouden het bestand breken: die worden vervangen.
std::string one_line(const std::string &s)
{
    std::string out = s;
    for (char &c : out) {
        if (c == '\n' || c == '\r') {
            c = ' ';
        }
    }
    return out;
}

} // namespace

bool load_ini(const std::string &path, Settings &settings, Saved &saved)
{
    settings = Settings();
    saved = Saved();

    std::string data;
    if (!read_file(path, data)) {
        return false;
    }

    size_t pos = 0;
    while (pos < data.size()) {
        size_t end = data.find('\n', pos);
        if (end == std::string::npos) {
            end = data.size();
        }
        std::string line = trim(data.substr(pos, end - pos));
        pos = end + 1;

        if (line.empty() || line[0] == '[' || line[0] == ';' || line[0] == '#') {
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = trim(line.substr(0, eq));
        std::string val = trim(line.substr(eq + 1));

        if (key == "base_url" && !val.empty()) {
            settings.base_url = val;
        }
        else if (key == "auto_open") {
            settings.auto_open = (val != "0");
        }
        else if (key == "auto_agenda") {
            settings.auto_agenda = (val != "0");
        }
        else if (key == "autostart") {
            settings.autostart_buffer = (val == "buffer");
        }
        else if (key == "saved_day") {
            saved.day = val;
        }
        else if (key == "saved_datum") {
            saved.datum = val;
        }
        else if (key == "saved_serie") {
            saved.serie = val;
        }
        else if (key == "saved_titel") {
            saved.titel = val;
        }
        else if (key == "saved_spreker") {
            saved.spreker = val;
        }
    }
    return true;
}

bool save_ini(const std::string &path, const Settings &settings, const Saved &saved)
{
    std::string out;
    out += "; Instellingen voor het venster Preekgegevens (Geloof in IJsselstein)\n";
    out += "[preek]\n";
    out += "base_url=" + one_line(settings.base_url) + "\n";
    out += std::string("auto_open=") + (settings.auto_open ? "1" : "0") + "\n";
    out += std::string("auto_agenda=") + (settings.auto_agenda ? "1" : "0") + "\n";
    out += "; automatisch verbinden: live of buffer (stand-by)\n";
    out += std::string("autostart=") + (settings.autostart_buffer ? "buffer" : "live") + "\n";
    out += "\n; Laatst verstuurde gegevens. Worden alleen op dezelfde dag hergebruikt.\n";
    out += "[laatst]\n";
    out += "saved_day=" + one_line(saved.day) + "\n";
    out += "saved_datum=" + one_line(saved.datum) + "\n";
    out += "saved_serie=" + one_line(saved.serie) + "\n";
    out += "saved_titel=" + one_line(saved.titel) + "\n";
    out += "saved_spreker=" + one_line(saved.spreker) + "\n";
    return write_file(path, out);
}

bool load_lists(const std::string &path, Lists &lists)
{
    std::string data;
    if (!read_file(path, data)) {
        return false;
    }
    nlohmann::json j = nlohmann::json::parse(data, nullptr, false);
    if (j.is_discarded() || !j.is_object() || !j.contains("series") || !j.contains("speakers")) {
        return false;
    }
    Lists out;
    for (const auto &s : j["series"]) {
        if (s.is_string()) {
            out.series.push_back(s.get<std::string>());
        }
    }
    for (const auto &s : j["speakers"]) {
        if (s.is_string()) {
            out.speakers.push_back(s.get<std::string>());
        }
    }
    lists = out;
    return true;
}

bool save_lists(const std::string &path, const Lists &lists)
{
    nlohmann::json j;
    j["series"] = lists.series;
    j["speakers"] = lists.speakers;
    return write_file(path, j.dump(2));
}

} // namespace preek
