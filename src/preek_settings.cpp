// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Instellingen van BUTT voor de webapp. Leest en schrijft dezelfde velden als de
// instellingenvensters van BUTT (struct cfg). Opslaan gaat met cfg_write_file() via het gewone
// afsluiten van BUTT; systemd start het programma daarna opnieuw, zodat alles op de normale
// manier wordt ingelezen. Er zijn geen eigen regels voor het toepassen van instellingen.

#include "preek_settings.h"

#include "config.h"
#include "cfg.h"
#include "butt.h"
#include "port_audio.h"
#include "FLTK/fl_callbacks.h"
#include "FLTK/fl_funcs.h"
#include "preek.h"

#include <FL/Fl.H>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "third_party/nlohmann/json.hpp"

namespace preek {

namespace {

using nlohmann::json;

const int BITRATES[] = {32, 48, 64, 80, 96, 112, 128, 160, 192, 256, 320};

std::vector<std::string> codecs()
{
    std::vector<std::string> c = {"mp3", "ogg", "opus", "flac"};
#ifdef HAVE_LIBFDK_AAC
    c.push_back("aac");
#endif
    return c;
}

std::string str(const char *s)
{
    return s != nullptr ? std::string(s) : std::string();
}

// Strings in cfg zijn met malloc gemaakt; zo blijft dat.
void set_str(char *&dst, const std::string &v)
{
    std::free(dst);
    dst = static_cast<char *>(std::malloc(v.size() + 1));
    std::memcpy(dst, v.c_str(), v.size() + 1);
}

// Geen tekens die het instellingenbestand van BUTT breken (nieuwe regel, ; tussen namen).
bool clean_line(const std::string &v)
{
    for (char c : v) {
        if (c == '\n' || c == '\r') {
            return false;
        }
    }
    return true;
}

server_t *current_server()
{
    if (cfg.main.num_of_srv < 1 || cfg.selected_srv < 0 || cfg.selected_srv >= cfg.main.num_of_srv) {
        return nullptr;
    }
    return cfg.srv[cfg.selected_srv];
}

icy_t *current_icy()
{
    if (cfg.main.num_of_icy < 1 || cfg.selected_icy < 0 || cfg.selected_icy >= cfg.main.num_of_icy) {
        return nullptr;
    }
    return cfg.icy[cfg.selected_icy];
}

// Voegt een server "Kerk" toe als er nog geen is (eerste keer op de Pi).
server_t *ensure_server()
{
    server_t *s = current_server();
    if (s != nullptr) {
        return s;
    }
    const char *name = "Kerk";
    cfg.srv = static_cast<server_t **>(std::realloc(cfg.srv, sizeof(server_t *) * (cfg.main.num_of_srv + 1)));
    s = static_cast<server_t *>(std::calloc(1, sizeof(server_t)));
    cfg.srv[cfg.main.num_of_srv] = s;
    set_str(s->name, name);
    set_str(s->addr, "");
    set_str(s->pwd, "");
    set_str(s->mount, "stream");
    set_str(s->usr, "source");
    s->port = 8000;
    s->type = ICECAST;
    s->icecast_protocol = ICECAST_PROTOCOL_PUT;
    cfg.selected_srv = cfg.main.num_of_srv;
    cfg.main.num_of_srv += 1;
    set_str(cfg.main.srv, name);
    std::string ent = str(cfg.main.srv_ent);
    set_str(cfg.main.srv_ent, ent.empty() ? std::string(name) : ent + ";" + name);
    return s;
}

icy_t *ensure_icy()
{
    icy_t *i = current_icy();
    if (i != nullptr) {
        return i;
    }
    const char *name = "Kerk";
    cfg.icy = static_cast<icy_t **>(std::realloc(cfg.icy, sizeof(icy_t *) * (cfg.main.num_of_icy + 1)));
    i = static_cast<icy_t *>(std::calloc(1, sizeof(icy_t)));
    cfg.icy[cfg.main.num_of_icy] = i;
    set_str(i->name, name);
    for (char **f : {&i->desc, &i->genre, &i->url, &i->irc, &i->icq, &i->aim}) {
        set_str(*f, "");
    }
    set_str(i->pub, "0");
    cfg.selected_icy = cfg.main.num_of_icy;
    cfg.main.num_of_icy += 1;
    set_str(cfg.main.icy, name);
    std::string ent = str(cfg.main.icy_ent);
    set_str(cfg.main.icy_ent, ent.empty() ? std::string(name) : ent + ";" + name);
    return i;
}

void restart_cb(void *)
{
    window_main_close_cb(false); // schrijft de instellingen en stopt; systemd start opnieuw
}

} // namespace

std::string settings_json()
{
    json j;
    server_t *s = current_server();
    j["server"] = {
        {"type", s != nullptr && s->type == SHOUTCAST ? "shoutcast" : "icecast"},
        {"address", s != nullptr ? str(s->addr) : ""},
        {"port", s != nullptr ? s->port : 8000},
        {"mount", s != nullptr ? str(s->mount) : "stream"},
        {"user", s != nullptr ? str(s->usr) : "source"},
        {"tls", s != nullptr && s->tls != 0},
        {"has_password", s != nullptr && s->pwd != nullptr && s->pwd[0] != '\0'},
#ifdef HAVE_LIBSSL
        {"tls_available", true},
#else
        {"tls_available", false},
#endif
    };

    icy_t *i = current_icy();
    j["info"] = {
        {"name", i != nullptr ? str(i->name) : ""},
        {"description", i != nullptr ? str(i->desc) : ""},
        {"genre", i != nullptr ? str(i->genre) : ""},
        {"url", i != nullptr ? str(i->url) : ""},
        {"public", i != nullptr && str(i->pub) == "1"},
    };

    json devs = json::array();
    for (int d = 0; d < cfg.audio.dev_count; ++d) {
        snd_dev_t *dev = cfg.audio.pcm_list[d];
        std::vector<int> rates;
        for (int r = 0; r < dev->num_of_sr; ++r) {
            rates.push_back(dev->sr_list[r]);
        }
        devs.push_back({{"name", str(dev->name)}, {"channels", dev->num_of_channels}, {"samplerates", rates}});
    }
    j["audio"] = {
        {"device", str(cfg.audio.dev_name)},
        {"devices", devs},
        {"left_ch", cfg.audio.left_ch},
        {"right_ch", cfg.audio.right_ch},
        {"channels", cfg.audio.channel},
        {"samplerate", cfg.audio.samplerate},
    };

    j["stream"] = {
        {"codec", str(cfg.audio.codec)},
        {"bitrate", cfg.audio.bitrate},
        {"codecs", codecs()},
        {"bitrates", std::vector<int>(std::begin(BITRATES), std::end(BITRATES))},
    };

    std::string base_url;
    bool auto_agenda = true;
    bool autostart_buffer = false;
    remote::get_settings(base_url, auto_agenda, autostart_buffer);
    j["auto"] = {
        {"connect_at_startup", cfg.main.connect_at_startup != 0},
        {"signal_detection", cfg.main.signal_detection != 0},
        {"signal_seconds", cfg.main.signal_threshold},
        {"signal_level", cfg.audio.signal_level},
        {"silence_detection", cfg.main.silence_detection != 0},
        {"silence_seconds", cfg.main.silence_threshold},
        {"silence_level", cfg.audio.silence_level},
        {"reconnect_delay", cfg.main.reconnect_delay},
        {"autostart", autostart_buffer ? "buffer" : "live"},
    };
    j["preek"] = {{"base_url", base_url}, {"auto_agenda", auto_agenda}};
    j["connected"] = connected || try_to_connect;
    j["version"] = PACKAGE_VERSION;
    return j.dump();
}

std::string settings_apply(const std::string &json_text)
{
    if (connected || try_to_connect) {
        return "Zet de uitzending eerst uit. Opslaan start het programma opnieuw.";
    }
    json j = json::parse(json_text, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        return "Ongeldige gegevens.";
    }

    try {
        // ---- eerst alles controleren, dan pas toepassen
        const json &sv = j.at("server");
        std::string type = sv.at("type").get<std::string>();
        std::string address = sv.at("address").get<std::string>();
        int port = sv.at("port").get<int>();
        std::string mount = sv.at("mount").get<std::string>();
        while (!mount.empty() && mount[0] == '/') {
            mount.erase(0, 1);
        }
        std::string user = sv.at("user").get<std::string>();
        std::string password = sv.value("password", std::string());
        bool tls = sv.value("tls", false);
        if (type != "icecast" && type != "shoutcast") {
            return "Kies Icecast of Shoutcast.";
        }
        if (address.empty() || !clean_line(address) || address.find(' ') != std::string::npos) {
            return "Vul het adres van de server in (zonder spaties).";
        }
        if (port < 1 || port > 65535) {
            return "De poort moet tussen 1 en 65535 liggen.";
        }
        if (type == "icecast" && mount.empty()) {
            return "Vul het mountpoint in.";
        }
        if (!clean_line(mount) || !clean_line(user) || !clean_line(password)) {
            return "Gebruik geen nieuwe regels in de servergegevens.";
        }

        const json &in = j.at("info");
        std::string desc = in.value("description", std::string());
        std::string genre = in.value("genre", std::string());
        std::string url = in.value("url", std::string());
        bool pub = in.value("public", false);
        if (!clean_line(desc) || !clean_line(genre) || !clean_line(url)) {
            return "Gebruik geen nieuwe regels in de stream-info.";
        }

        const json &au = j.at("audio");
        std::string device = au.at("device").get<std::string>();
        int left = au.at("left_ch").get<int>();
        int right = au.at("right_ch").get<int>();
        int channels = au.at("channels").get<int>();
        int samplerate = au.at("samplerate").get<int>();
        int dev_idx = snd_get_dev_num_by_name(const_cast<char *>(device.c_str()));
        if (channels != 1 && channels != 2) {
            return "Kies mono of stereo.";
        }
        if (dev_idx >= 0) {
            snd_dev_t *dev = cfg.audio.pcm_list[dev_idx];
            if (left < 1 || left > dev->num_of_channels || right < 1 || right > dev->num_of_channels) {
                return "Het kanaal bestaat niet op deze geluidskaart.";
            }
            bool rate_ok = false;
            for (int r = 0; r < dev->num_of_sr; ++r) {
                rate_ok = rate_ok || dev->sr_list[r] == samplerate;
            }
            if (!rate_ok) {
                return "Deze samplerate kan de geluidskaart niet.";
            }
        }
        else if (device != str(cfg.audio.dev_name)) {
            return "Deze geluidskaart is niet gevonden.";
        }

        const json &st = j.at("stream");
        std::string codec = st.at("codec").get<std::string>();
        int bitrate = st.at("bitrate").get<int>();
        bool codec_ok = false;
        for (const std::string &c : codecs()) {
            codec_ok = codec_ok || c == codec;
        }
        bool bitrate_ok = false;
        for (int b : BITRATES) {
            bitrate_ok = bitrate_ok || b == bitrate;
        }
        if (!codec_ok || !bitrate_ok) {
            return "Kies een codec en bitrate uit de lijst.";
        }
        if (codec == "ogg" && bitrate < 48) {
            return "Ogg Vorbis heeft minstens 48 kbit/s nodig.";
        }
        if (type == "shoutcast" && codec == "flac") {
            return "Shoutcast kan geen FLAC.";
        }

        const json &at = j.at("auto");
        double sig_s = at.at("signal_seconds").get<double>();
        double sil_s = at.at("silence_seconds").get<double>();
        double sig_l = at.at("signal_level").get<double>();
        double sil_l = at.at("silence_level").get<double>();
        int reconnect = at.at("reconnect_delay").get<int>();
        std::string autostart = at.value("autostart", std::string("live"));
        if (sig_s < 0 || sil_s < 0 || sig_s > 86400 || sil_s > 86400) {
            return "Seconden moeten tussen 0 en 86400 liggen.";
        }
        if (sig_l < 1 || sig_l > 90 || sil_l < 1 || sil_l > 90) {
            return "Niveaus moeten tussen -1 en -90 dB liggen.";
        }
        if (reconnect < 1 || reconnect > 600) {
            return "Opnieuw verbinden na 1 tot 600 seconden.";
        }

        const json &pr = j.at("preek");
        std::string base_url = pr.at("base_url").get<std::string>();
        if (base_url.rfind("https://", 0) != 0 && base_url.rfind("http://", 0) != 0) {
            return "Het adres van de website begint met https://";
        }

        // ---- toepassen
        server_t *s = ensure_server();
        s->type = type == "shoutcast" ? SHOUTCAST : ICECAST;
        set_str(s->addr, address);
        s->port = port;
        set_str(s->mount, mount);
        set_str(s->usr, user.empty() ? std::string("source") : user);
        if (!password.empty()) {
            set_str(s->pwd, password); // leeg = ongewijzigd; het wachtwoord gaat nooit terug naar de webapp
        }
#ifdef HAVE_LIBSSL
        s->tls = tls ? 1 : 0;
#else
        (void)tls;
#endif

        icy_t *i = ensure_icy();
        set_str(i->desc, desc);
        set_str(i->genre, genre);
        set_str(i->url, url);
        set_str(i->pub, pub ? "1" : "0");

        set_str(cfg.audio.dev_name, device);
        cfg.audio.dev_num = dev_idx >= 0 ? dev_idx : cfg.audio.dev_num;
        cfg.audio.dev_remember = REMEMBER_BY_NAME;
        cfg.audio.left_ch = left;
        cfg.audio.right_ch = right;
        cfg.audio.channel = channels;
        cfg.audio.samplerate = samplerate;

        cfg.audio.codec = static_cast<char *>(std::realloc(cfg.audio.codec, 5));
        std::snprintf(cfg.audio.codec, 5, "%s", codec.c_str());
        cfg.audio.bitrate = bitrate;

        cfg.main.connect_at_startup = at.value("connect_at_startup", false) ? 1 : 0;
        cfg.main.signal_detection = at.value("signal_detection", false) ? 1 : 0;
        cfg.main.signal_threshold = static_cast<float>(sig_s);
        cfg.audio.signal_level = static_cast<float>(sig_l);
        cfg.main.silence_detection = at.value("silence_detection", false) ? 1 : 0;
        cfg.main.silence_threshold = static_cast<float>(sil_s);
        cfg.audio.silence_level = static_cast<float>(sil_l);
        cfg.main.reconnect_delay = reconnect;

        remote::set_settings(base_url, pr.value("auto_agenda", true), autostart == "buffer");
    }
    catch (const std::exception &) {
        return "Er ontbreekt een instelling.";
    }

    print_info("Instellingen gewijzigd via de webapp. BUTT start opnieuw.", 0);
    Fl::add_timeout(0.5, restart_cb);
    return "";
}

} // namespace preek
