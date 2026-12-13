// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Live monitoring voor de webapp. Elke seconde een meting in de GUI-thread (goedkoop: tellers en
// bestanden in /proc en /sys). De ping naar de server en de spanningscontrole van de Pi draaien in
// een eigen thread, zodat een trage server de bediening nooit ophoudt. Geschiedenis: 5 minuten.
// Er gaan geen gegevens naar buiten; alles blijft in BUTT en is alleen via de webapp te zien.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include "preek_monitor.h"

#include "butt.h"
#include "cfg.h"
#include "ringbuffer.h"
#include "FLTK/flgui.h"
#include "FLTK/fl_funcs.h"
#include "FLTK/Fl_vu_meter.h"

#include <FL/Fl.H>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <sys/statvfs.h>
#include <unistd.h>
#endif

extern ringbuf_t stream_rb;

using json = nlohmann::json;

namespace preek {

namespace {

const size_t HISTORY = 300; // seconden

struct Sample {
    long long t;
    double kbps;     // naar de streamserver
    double buf;      // % gevuld, buffer tussen geluid en verzenden
    double l, r;     // dB
    double lan_rx, lan_tx; // kbit/s over kabel + wifi
    double wg_rx, wg_tx;   // kbit/s door de tunnel
};

struct IfCount {
    unsigned long long rx = 0, tx = 0;
};

struct State {
    bool started = false;
    std::deque<Sample> hist;
    double last_kbytes = -1;
    std::chrono::steady_clock::time_point last_tick;
    std::map<std::string, IfCount> if_prev;
    std::map<std::string, std::pair<double, double>> if_rate; // kbit/s rx, tx
    int connects = 0;
    int drops = 0;
    long long connected_at = 0;
    long long last_drop = 0;
    long long started_at = 0;
    bool was_connected = false;
    bool manual_off = false; // uitgezet met Uit: telt niet als wegvallen
    // gezondheid van de Pi (GUI-thread)
    double temp_c = NAN;
    double load1 = NAN;
    double mem_used = NAN;
    double disk_free_mb = NAN;
    double uptime_s = NAN;
} st;

// Gedeeld met de ping-thread
std::mutex ping_mutex;
std::string ping_host;
double ping_ms = NAN;
long long ping_at = 0;
long long throttled = -1; // bits van de Pi-firmware, -1 = onbekend

long long now_s()
{
    return static_cast<long long>(std::time(nullptr));
}

double finite_db(float v)
{
    return std::isfinite(v) ? std::max(-90.0, static_cast<double>(v)) : -90.0;
}

bool read_text(const char *path, std::string &out)
{
    std::ifstream in(path);
    if (!in) {
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

// /proc/net/dev: bytes per netwerkaansluiting (alleen Linux)
void read_interfaces(std::map<std::string, IfCount> &out)
{
    std::ifstream in("/proc/net/dev");
    std::string line;
    while (std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) {
            continue;
        }
        std::string name = line.substr(0, colon);
        name.erase(0, name.find_first_not_of(' '));
        if (name == "lo") {
            continue;
        }
        std::istringstream f(line.substr(colon + 1));
        unsigned long long v[9] = {0};
        for (int i = 0; i < 9 && (f >> v[i]); ++i) {
        }
        out[name].rx = v[0];
        out[name].tx = v[8];
    }
}

bool is_tunnel(const std::string &n)
{
    return n == "giij" || n.rfind("wg", 0) == 0;
}

bool is_lan(const std::string &n)
{
    return n.rfind("eth", 0) == 0 || n.rfind("en", 0) == 0 || n.rfind("wlan", 0) == 0 || n.rfind("wl", 0) == 0;
}

void read_health()
{
    std::string s;
    if (read_text("/sys/class/thermal/thermal_zone0/temp", s)) {
        st.temp_c = std::atof(s.c_str()) / 1000.0;
    }
    if (read_text("/proc/loadavg", s)) {
        st.load1 = std::atof(s.c_str());
    }
    if (read_text("/proc/uptime", s)) {
        st.uptime_s = std::atof(s.c_str());
    }
    if (read_text("/proc/meminfo", s)) {
        double total = 0, avail = 0;
        std::istringstream in(s);
        std::string key;
        double val;
        std::string unit;
        while (in >> key >> val) {
            std::getline(in, unit);
            if (key == "MemTotal:") {
                total = val;
            }
            else if (key == "MemAvailable:") {
                avail = val;
            }
        }
        if (total > 0) {
            st.mem_used = 100.0 * (total - avail) / total;
        }
    }
#ifndef _WIN32
    struct statvfs fs;
    if (statvfs("/", &fs) == 0) {
        st.disk_free_mb = static_cast<double>(fs.f_bavail) * fs.f_frsize / (1024.0 * 1024.0);
    }
#endif
}

bool host_ok(const std::string &h)
{
    if (h.empty() || h.size() > 253) {
        return false;
    }
    for (char c : h) {
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == ':')) {
            return false;
        }
    }
    return h[0] != '-';
}

// Draait in een eigen thread: ping naar de server en spanning van de Pi, elke 10 seconden.
void slow_loop()
{
#ifndef _WIN32
    for (;;) {
        std::string host;
        {
            std::lock_guard<std::mutex> lock(ping_mutex);
            host = ping_host;
        }
        double ms = NAN;
        if (host_ok(host)) {
#ifdef __APPLE__
            std::string cmd = "ping -n -c 1 -W 2000 " + host + " 2>/dev/null";
#else
            std::string cmd = "ping -n -c 1 -W 2 " + host + " 2>/dev/null";
#endif
            if (FILE *f = popen(cmd.c_str(), "r")) {
                char line[512];
                while (std::fgets(line, sizeof(line), f) != nullptr) {
                    const char *p = std::strstr(line, "time=");
                    if (p != nullptr) {
                        ms = std::atof(p + 5);
                    }
                }
                pclose(f);
            }
        }
        long long thr = -1;
        std::string s;
        if (read_text("/sys/devices/platform/soc/soc:firmware/get_throttled", s) && !s.empty()) {
            thr = std::strtoll(s.c_str(), nullptr, 16);
        }
        else if (FILE *f = popen("vcgencmd get_throttled 2>/dev/null", "r")) {
            char line[128];
            if (std::fgets(line, sizeof(line), f) != nullptr) {
                const char *p = std::strstr(line, "throttled=");
                if (p != nullptr) {
                    thr = std::strtoll(p + 10, nullptr, 16);
                }
            }
            pclose(f);
        }
        {
            std::lock_guard<std::mutex> lock(ping_mutex);
            ping_ms = ms;
            ping_at = now_s();
            throttled = thr;
        }
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
#endif
}

double stream_buffer_pct()
{
    if (stream_rb.size == 0) {
        return 0.0; // nog niet aangemaakt
    }
    return 100.0 * rb_filled(&stream_rb) / static_cast<double>(stream_rb.size);
}

void tick(void *)
{
    auto now = std::chrono::steady_clock::now();
    double dt = std::chrono::duration<double>(now - st.last_tick).count();
    st.last_tick = now;
    if (dt <= 0.2) {
        dt = 1.0;
    }

    // Verbinding gemaakt of weggevallen? (BUTT meldt wegvallen niet apart: stand-by en bidden blijven)
    if (connected && !st.was_connected) {
        st.connects++;
        st.connected_at = now_s();
        st.manual_off = false;
    }
    else if (!connected && st.was_connected) {
        if (!st.manual_off) {
            st.drops++;
            st.last_drop = now_s();
        }
        st.connected_at = 0;
    }
    st.was_connected = connected;

    Sample s{};
    s.t = now_s();
    double kb = kbytes_sent;
    if (st.last_kbytes < 0 || kb < st.last_kbytes) {
        st.last_kbytes = kb; // eerste meting of teller opnieuw gestart
    }
    s.kbps = connected ? (kb - st.last_kbytes) * 1024.0 * 8.0 / 1000.0 / dt : 0.0;
    st.last_kbytes = kb;
    s.buf = connected ? stream_buffer_pct() : 0.0;
    s.l = fl_g != nullptr ? finite_db(fl_g->vumeter->left_dB) : -90.0;
    s.r = fl_g != nullptr ? finite_db(fl_g->vumeter->right_dB) : -90.0;

    std::map<std::string, IfCount> cur;
    read_interfaces(cur);
    st.if_rate.clear();
    for (const auto &kv : cur) {
        auto prev = st.if_prev.find(kv.first);
        double rx = 0, tx = 0;
        if (prev != st.if_prev.end() && kv.second.rx >= prev->second.rx && kv.second.tx >= prev->second.tx) {
            rx = (kv.second.rx - prev->second.rx) * 8.0 / 1000.0 / dt;
            tx = (kv.second.tx - prev->second.tx) * 8.0 / 1000.0 / dt;
        }
        st.if_rate[kv.first] = {rx, tx};
        if (is_tunnel(kv.first)) {
            s.wg_rx += rx;
            s.wg_tx += tx;
        }
        else if (is_lan(kv.first)) {
            s.lan_rx += rx;
            s.lan_tx += tx;
        }
    }
    st.if_prev = cur;
    read_health();

    st.hist.push_back(s);
    while (st.hist.size() > HISTORY) {
        st.hist.pop_front();
    }

    // Serveradres voor de ping (configuratie verandert alleen via de GUI-thread)
    std::string host;
    if (cfg.main.num_of_srv > 0 && cfg.selected_srv >= 0 && cfg.selected_srv < cfg.main.num_of_srv &&
        cfg.srv[cfg.selected_srv]->addr != nullptr) {
        host = cfg.srv[cfg.selected_srv]->addr;
    }
    {
        std::lock_guard<std::mutex> lock(ping_mutex);
        ping_host = host;
    }
    Fl::repeat_timeout(1.0, tick);
}

double avg_kbps(size_t secs)
{
    double sum = 0;
    size_t n = 0;
    for (auto it = st.hist.rbegin(); it != st.hist.rend() && n < secs; ++it, ++n) {
        sum += it->kbps;
    }
    return n > 0 ? sum / n : 0.0;
}

json num(double v, int decimals = 1)
{
    if (!std::isfinite(v)) {
        return nullptr;
    }
    double f = std::pow(10.0, decimals);
    return std::round(v * f) / f;
}

// Waarschuwingen in gewone taal; level: 0 goed, 1 let op, 2 probleem
void warnings(json &list, int &level, long long thr, double ping)
{
    auto add = [&](int lv, const std::string &msg) {
        list.push_back(msg);
        level = std::max(level, lv);
    };
    if (connected && st.hist.size() >= 10) {
        double k = avg_kbps(10);
        double target = cfg.audio.bitrate;
        bool fixed = std::strcmp(cfg.audio.codec, "flac") != 0; // flac heeft geen vaste bitrate
        if (k < 1.0) {
            add(2, "Er gaat geen data naar de server.");
        }
        else if (fixed && target > 0 && k < 0.75 * target) {
            add(1, "Er gaat minder data naar de server dan ingesteld.");
        }
    }
    if (!connected && try_to_connect) {
        add(2, "Geen verbinding met de server. BUTT probeert het opnieuw.");
    }
    if (connected && !st.hist.empty() && st.hist.back().buf > 50) {
        add(1, "De verzendbuffer loopt vol: het netwerk houdt het niet bij.");
    }
    if (st.drops > 0 && st.last_drop > 0 && now_s() - st.last_drop < 600) {
        add(1, "De verbinding is de afgelopen 10 minuten weggevallen.");
    }
    if (connected && std::isfinite(ping) && ping > 250) {
        add(1, "Trage verbinding met de server.");
    }
    if (std::isfinite(st.temp_c) && st.temp_c >= 80) {
        add(2, "De Pi is te warm en wordt trager. Zorg voor koeling in het rack.");
    }
    else if (std::isfinite(st.temp_c) && st.temp_c >= 70) {
        add(1, "De Pi wordt warm.");
    }
    if (thr > 0) {
        if (thr & 0x1) {
            add(2, "De voeding van de Pi is nu te zwak. Gebruik de officiële voeding.");
        }
        else if (thr & 0x10000) {
            add(1, "De voeding van de Pi is sinds het opstarten te zwak geweest.");
        }
        if (thr & 0x4) {
            add(2, "De Pi remt nu af (te warm of te weinig spanning).");
        }
    }
    if (std::isfinite(st.disk_free_mb) && st.disk_free_mb < 500) {
        add(1, "De SD-kaart is bijna vol.");
    }
}

} // namespace

void monitor_start()
{
    if (st.started) {
        return;
    }
    st.started = true;
    st.started_at = now_s();
    st.last_tick = std::chrono::steady_clock::now();
    Fl::add_timeout(1.0, tick);
    std::thread([] {
        std::this_thread::sleep_for(std::chrono::seconds(2)); // eerst het serveradres laten ophalen
        slow_loop();
    }).detach();
}

void monitor_note_connected()
{
    st.manual_off = false;
}

void monitor_note_disconnected()
{
    st.manual_off = true; // gestopt met Uit of door stilte: geen storing
}

void monitor_summary(json &j)
{
    if (!st.started) {
        return;
    }
    double ping;
    long long thr;
    {
        std::lock_guard<std::mutex> lock(ping_mutex);
        ping = ping_ms;
        thr = throttled;
    }
    json w = json::array();
    int level = 0;
    warnings(w, level, thr, ping);
    j["mon"] = {
        {"kbps", num(avg_kbps(5), 0)},
        {"buf", num(st.hist.empty() ? 0.0 : st.hist.back().buf, 0)},
        {"temp_c", num(st.temp_c, 0)},
        {"ping_ms", num(ping, 0)},
        {"level", level},
        {"warnings", w},
    };
}

std::string monitor_json()
{
    double ping;
    long long ping_when, thr;
    {
        std::lock_guard<std::mutex> lock(ping_mutex);
        ping = ping_ms;
        ping_when = ping_at;
        thr = throttled;
    }
    json j;
    long long now = now_s();

    json w = json::array();
    int level = 0;
    warnings(w, level, thr, ping);
    j["level"] = level;
    j["warnings"] = w;

    std::string host;
    int port = 0;
    if (cfg.main.num_of_srv > 0 && cfg.selected_srv >= 0 && cfg.selected_srv < cfg.main.num_of_srv) {
        host = cfg.srv[cfg.selected_srv]->addr != nullptr ? cfg.srv[cfg.selected_srv]->addr : "";
        port = static_cast<int>(cfg.srv[cfg.selected_srv]->port);
    }
    j["stream"] = {
        {"connected", connected},
        {"codec", cfg.audio.codec != nullptr ? cfg.audio.codec : ""},
        {"target_kbps", cfg.audio.bitrate},
        {"kbps_5s", num(avg_kbps(5), 0)},
        {"kbps_60s", num(avg_kbps(60), 0)},
        {"sent_mb", num(kbytes_sent / 1024.0, 1)},
        {"connected_seconds", connected && st.connected_at > 0 ? now - st.connected_at : 0},
        {"connects", st.connects},
        {"drops", st.drops},
        {"last_drop_ago", st.last_drop > 0 ? now - st.last_drop : -1},
        {"buffer_pct", num(st.hist.empty() ? 0.0 : st.hist.back().buf, 0)},
        {"server", host},
        {"port", port},
        {"ping_ms", num(ping, 0)},
        {"ping_age", ping_when > 0 ? now - ping_when : -1},
    };

    json ifs = json::array();
    for (const auto &kv : st.if_rate) {
        std::string kind = is_tunnel(kv.first) ? "tunnel" : kv.first.rfind("wl", 0) == 0 ? "wifi" : is_lan(kv.first) ? "kabel" : "overig";
        ifs.push_back({{"name", kv.first}, {"kind", kind}, {"rx_kbps", num(kv.second.first, 0)}, {"tx_kbps", num(kv.second.second, 0)}});
    }
    j["interfaces"] = ifs;

    json thr_flags = json::array();
    if (thr >= 0) {
        if (thr & 0x1) thr_flags.push_back("te weinig spanning (nu)");
        if (thr & 0x2) thr_flags.push_back("snelheid beperkt (nu)");
        if (thr & 0x4) thr_flags.push_back("afgeremd (nu)");
        if (thr & 0x8) thr_flags.push_back("warmtegrens (nu)");
        if (thr & 0x10000) thr_flags.push_back("te weinig spanning (eerder)");
        if (thr & 0x40000) thr_flags.push_back("afgeremd (eerder)");
    }
    j["pi"] = {
        {"temp_c", num(st.temp_c, 1)},
        {"load1", num(st.load1, 2)},
        {"cpus", static_cast<int>(std::thread::hardware_concurrency())},
        {"mem_used_pct", num(st.mem_used, 0)},
        {"disk_free_mb", num(st.disk_free_mb, 0)},
        {"uptime_s", num(st.uptime_s, 0)},
        {"butt_uptime_s", now - st.started_at},
        {"power_known", thr >= 0},
        {"power_flags", thr_flags},
    };

    // Geschiedenis als kolommen (compact)
    json h = {{"t", json::array()}, {"kbps", json::array()}, {"buf", json::array()}, {"l", json::array()}, {"r", json::array()},
              {"lan_rx", json::array()}, {"lan_tx", json::array()}, {"wg_rx", json::array()}, {"wg_tx", json::array()}};
    for (const Sample &s : st.hist) {
        h["t"].push_back(s.t);
        h["kbps"].push_back(num(s.kbps, 0));
        h["buf"].push_back(num(s.buf, 0));
        h["l"].push_back(num(s.l, 0));
        h["r"].push_back(num(s.r, 0));
        h["lan_rx"].push_back(num(s.lan_rx, 0));
        h["lan_tx"].push_back(num(s.lan_tx, 0));
        h["wg_rx"].push_back(num(s.wg_rx, 0));
        h["wg_tx"].push_back(num(s.wg_tx, 0));
    }
    j["history"] = h;
    j["now"] = now;
    return j.dump();
}

} // namespace preek
