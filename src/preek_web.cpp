// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// Kleine webserver voor de bediening op de Raspberry Pi. Eén thread neemt verbindingen aan; elke
// verbinding krijgt een eigen korte thread. Alles wat BUTT raakt, gaat via een wachtrij naar de
// GUI-thread (dezelfde aanpak als preek_net.cpp, zonder Fl::awake()).
//
// Beveiliging: een pincode (gezouten SHA-256 in giij-web.json), een sessiecookie (HttpOnly,
// SameSite=Strict) en voor elke wijziging de kop X-GIIJ: 1, zodat een andere website in de browser
// niets kan versturen. Na 5 foute pogingen 60 seconden geen nieuwe poging. Het wachtwoord van de
// streamserver komt nooit in de webapp. Er gaat niets naar buiten: de server antwoordt alleen.

#include "preek_web.h"

#ifdef _WIN32

namespace preek {
void web_start(int, const std::string &) {}
} // namespace preek

#else

#include "preek.h"
#include "preek_settings.h"
#include "preek_monitor.h"
#include "preek_web_page.h"
#include <openssl/evp.h>
#include "FLTK/fl_funcs.h"

#include <FL/Fl.H>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include <atomic>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <fstream>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "third_party/nlohmann/json.hpp"

namespace preek {

namespace {

using nlohmann::json;

const int MAX_BODY = 64 * 1024;
const int MAX_QR_BODY = 6 * 1024 * 1024; // foto van een QR-code (base64), alleen voor /api/wg/qr
const int MAX_CLIENTS = 16;
const int MAX_FAILS = 5;
const int LOCK_SECONDS = 60;
const std::time_t SESSION_SECONDS = 90 * 24 * 3600;
const size_t MAX_SESSIONS = 30;

// ---------- naar de GUI-thread ----------

struct Job {
    std::function<std::string()> fn;
    std::promise<std::string> result;
};

std::mutex jobs_mutex;
std::deque<std::shared_ptr<Job>> jobs;

void run_jobs(void *)
{
    for (;;) {
        std::shared_ptr<Job> job;
        {
            std::lock_guard<std::mutex> lock(jobs_mutex);
            if (jobs.empty()) {
                break;
            }
            job = jobs.front();
            jobs.pop_front();
        }
        job->result.set_value(job->fn());
    }
    Fl::repeat_timeout(0.05, run_jobs);
}

// Voert fn uit op de GUI-thread en wacht op het antwoord. ok = false na 5 seconden.
std::string on_gui(std::function<std::string()> fn, bool &ok)
{
    auto job = std::make_shared<Job>();
    job->fn = std::move(fn);
    std::future<std::string> f = job->result.get_future();
    {
        std::lock_guard<std::mutex> lock(jobs_mutex);
        jobs.push_back(job);
    }
    ok = f.wait_for(std::chrono::seconds(5)) == std::future_status::ready;
    return ok ? f.get() : std::string();
}

// ---------- pincode en sessies ----------

struct Auth {
    std::mutex mutex;
    std::string path;
    std::string salt;
    std::string hash;
    std::vector<std::pair<std::string, std::time_t>> sessions; // token, verloopt
    int fails = 0;
    std::time_t locked_until = 0;
};

Auth auth;

std::string random_hex(size_t bytes)
{
    std::vector<unsigned char> buf(bytes);
    FILE *f = std::fopen("/dev/urandom", "rb");
    size_t got = f != nullptr ? std::fread(buf.data(), 1, bytes, f) : 0;
    if (f != nullptr) {
        std::fclose(f);
    }
    if (got != bytes) {
        return std::string(); // zonder goede willekeur geen sessie
    }
    static const char *hex = "0123456789abcdef";
    std::string out;
    for (unsigned char c : buf) {
        out += hex[c >> 4];
        out += hex[c & 15];
    }
    return out;
}

std::string pin_hash(const std::string &salt, const std::string &pin) // leeg bij een fout
{
    // PBKDF2-HMAC-SHA256 met 100.000 rondes: een gestolen bestand is niet snel te kraken
    unsigned char key[32];
    if (PKCS5_PBKDF2_HMAC(pin.data(), static_cast<int>(pin.size()), reinterpret_cast<const unsigned char *>(salt.data()),
                          static_cast<int>(salt.size()), 100000, EVP_sha256(), sizeof(key), key) != 1) {
        return std::string();
    }
    static const char *hex = "0123456789abcdef";
    std::string out;
    for (unsigned char c : key) {
        out += hex[c >> 4];
        out += hex[c & 15];
    }
    return out;
}

bool equal_const(const std::string &a, const std::string &b)
{
    if (a.size() != b.size()) {
        return false;
    }
    unsigned char d = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        d |= static_cast<unsigned char>(a[i] ^ b[i]);
    }
    return d == 0;
}

void auth_save() // met auth.mutex
{
    json j;
    j["pin_salt"] = auth.salt;
    j["pin_hash"] = auth.hash;
    json s = json::array();
    for (const auto &p : auth.sessions) {
        s.push_back({{"token", p.first}, {"expires", static_cast<long long>(p.second)}});
    }
    j["sessions"] = s;
    std::string tmp = auth.path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << j.dump(2) << "\n";
    }
    chmod(tmp.c_str(), 0600);
    std::rename(tmp.c_str(), auth.path.c_str());
}

bool valid_pin(const std::string &pin)
{
    if (pin.size() < 4 || pin.size() > 8) {
        return false;
    }
    for (char c : pin) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

void set_pin(const std::string &pin) // met auth.mutex
{
    auth.salt = random_hex(16);
    auth.hash = pin_hash(auth.salt, pin);
    auth.sessions.clear(); // nieuwe pincode: overal opnieuw inloggen
}

void auth_load(const std::string &path)
{
    std::lock_guard<std::mutex> lock(auth.mutex);
    auth.path = path;
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    json j = json::parse(ss.str(), nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        return;
    }
    auth.salt = j.value("pin_salt", std::string());
    auth.hash = j.value("pin_hash", std::string());
    std::time_t now = std::time(nullptr);
    if (j.contains("sessions") && j["sessions"].is_array()) {
        for (const auto &s : j["sessions"]) {
            std::time_t exp = static_cast<std::time_t>(s.value("expires", 0LL));
            std::string token = s.value("token", std::string());
            if (exp > now && token.size() == 64) {
                auth.sessions.emplace_back(token, exp);
            }
        }
    }
    // Pincode vooraf ingesteld bij de installatie: nu versleutelen en de leesbare versie wissen.
    std::string initial = j.value("pin_initial", std::string());
    if (auth.hash.empty() && valid_pin(initial)) {
        set_pin(initial);
        auth_save();
    }
}

std::string new_session() // met auth.mutex
{
    std::string token = random_hex(32);
    if (token.empty()) {
        return token;
    }
    if (auth.sessions.size() >= MAX_SESSIONS) {
        auth.sessions.erase(auth.sessions.begin());
    }
    auth.sessions.emplace_back(token, std::time(nullptr) + SESSION_SECONDS);
    auth_save();
    return token;
}

bool session_ok(const std::string &token)
{
    std::lock_guard<std::mutex> lock(auth.mutex);
    std::time_t now = std::time(nullptr);
    for (const auto &s : auth.sessions) {
        if (s.second > now && equal_const(s.first, token)) {
            return true;
        }
    }
    return false;
}

// ---------- HTTP ----------

struct Request {
    std::string method;
    std::string path;
    std::string body;
    std::string cookie_token;
    bool giij_header = false;
};

struct Response {
    int code = 200;
    std::string type = "application/json; charset=utf-8";
    std::string body;
    std::string set_cookie;
};

std::string lower(std::string s)
{
    for (char &c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

std::string trim_ws(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t");
    size_t b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

bool read_request(int fd, Request &req)
{
    std::string data;
    char buf[4096];
    size_t header_end = std::string::npos;
    while (header_end == std::string::npos) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) {
            return false;
        }
        data.append(buf, static_cast<size_t>(n));
        header_end = data.find("\r\n\r\n");
        if (header_end == std::string::npos && data.size() > 16384) {
            return false;
        }
    }
    std::istringstream head(data.substr(0, header_end));
    std::string line;
    std::getline(head, line);
    std::istringstream first(line);
    std::string version;
    first >> req.method >> req.path >> version;
    size_t q = req.path.find('?');
    if (q != std::string::npos) {
        req.path.erase(q);
    }
    long length = 0;
    while (std::getline(head, line)) {
        size_t colon = line.find(':');
        if (colon == std::string::npos) {
            continue;
        }
        std::string key = lower(trim_ws(line.substr(0, colon)));
        std::string val = trim_ws(line.substr(colon + 1));
        if (key == "content-length") {
            length = std::strtol(val.c_str(), nullptr, 10);
        }
        else if (key == "x-giij") {
            req.giij_header = val == "1";
        }
        else if (key == "cookie") {
            size_t p = val.find("giij=");
            if (p != std::string::npos) {
                req.cookie_token = val.substr(p + 5, 64);
            }
        }
    }
    if (length < 0 || length > (req.path == "/api/wg/qr" ? MAX_QR_BODY : MAX_BODY)) {
        return false;
    }
    req.body = data.substr(header_end + 4);
    while (static_cast<long>(req.body.size()) < length) {
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) {
            return false;
        }
        req.body.append(buf, static_cast<size_t>(n));
    }
    req.body.resize(static_cast<size_t>(length));
    return true;
}

void send_all_file(int fd, const std::string &s)
{
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = write(fd, s.data() + off, s.size() - off);
        if (n <= 0) {
            return;
        }
        off += static_cast<size_t>(n);
    }
}

void send_all(int fd, const std::string &s)
{
    size_t off = 0;
    while (off < s.size()) {
        ssize_t n = send(fd, s.data() + off, s.size() - off, 0);
        if (n <= 0) {
            return;
        }
        off += static_cast<size_t>(n);
    }
}

void write_response(int fd, const Response &r)
{
    const char *reason = r.code == 200 ? "OK" : r.code == 400 ? "Bad Request" : r.code == 401 ? "Unauthorized"
                       : r.code == 403 ? "Forbidden" : r.code == 404 ? "Not Found" : r.code == 409 ? "Conflict"
                       : r.code == 429 ? "Too Many Requests" : "Service Unavailable";
    std::string out = "HTTP/1.1 " + std::to_string(r.code) + " " + reason + "\r\n";
    out += "Content-Type: " + r.type + "\r\n";
    out += "Content-Length: " + std::to_string(r.body.size()) + "\r\n";
    out += "Cache-Control: no-store\r\n";
    out += "X-Content-Type-Options: nosniff\r\n";
    out += "X-Frame-Options: DENY\r\n";
    out += "Referrer-Policy: no-referrer\r\n";
    if (!r.set_cookie.empty()) {
        out += "Set-Cookie: " + r.set_cookie + "\r\n";
    }
    out += "Connection: close\r\n\r\n";
    send_all(fd, out + r.body);
}

Response json_reply(int code, const json &j)
{
    Response r;
    r.code = code;
    r.body = j.dump();
    return r;
}

Response error_reply(int code, const std::string &msg)
{
    return json_reply(code, {{"error", msg}});
}

std::string session_cookie(const std::string &token)
{
    return "giij=" + token + "; Path=/; HttpOnly; SameSite=Strict; Max-Age=" + std::to_string(SESSION_SECONDS);
}

std::string g_fonts_dir;
std::string g_state_dir;
int g_web_port = 80;

void send_all_file(int fd, const std::string &s);
Response json_reply(int code, const json &j);
Response error_reply(int code, const std::string &msg);

// ---------- WireGuard (via het hulpprogramma pi/giij-wg, als root via sudo) ----------

std::mutex wg_mutex;

std::string wg_helper()
{
    const char *h = std::getenv("GIIJ_WG_HELPER"); // bijv. "sudo -n /opt/butt-giij/giij-wg"
    return h != nullptr ? std::string(h) : std::string();
}

// Voert het hulpprogramma uit en leest sleutel=waarde-regels.
bool wg_run(const std::string &args, json &out)
{
    std::string cmd = wg_helper();
    if (cmd.empty()) {
        return false;
    }
    FILE *f = popen((cmd + " " + args + " 2>/dev/null").c_str(), "r");
    if (f == nullptr) {
        return false;
    }
    char line[512];
    while (std::fgets(line, sizeof(line), f) != nullptr) {
        std::string l(line);
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) {
            l.pop_back();
        }
        size_t eq = l.find('=');
        if (eq != std::string::npos) {
            out[l.substr(0, eq)] = l.substr(eq + 1);
        }
    }
    int rc = pclose(f);
    return rc == 0;
}

bool wg_value_ok(const std::string &v)
{
    for (char c : v) {
        if (c == '\n' || c == '\r' || c == '\'' || c == '\0') {
            return false;
        }
    }
    return v.size() < 300;
}

Response wg_get()
{
    std::lock_guard<std::mutex> lock(wg_mutex);
    json r;
    r["available"] = !wg_helper().empty();
    if (!r["available"]) {
        return json_reply(200, r);
    }
    json key = json::object(), show = json::object(), status = json::object(); // ook als het hulpprogramma niets teruggeeft
    wg_run("pubkey", key);
    wg_run("show", show);
    wg_run("status", status);
    r["public_key"] = key.value("public_key", std::string());
    r["enabled"] = show.value("enabled", std::string("0")) == "1";
    r["address"] = show.value("address", std::string());
    r["peer_public_key"] = show.value("peer_public_key", std::string());
    r["endpoint"] = show.value("endpoint", std::string());
    r["allowed_ips"] = show.value("allowed_ips", std::string());
    r["keepalive"] = std::atoi(show.value("keepalive", std::string("25")).c_str());
    r["has_psk"] = show.value("has_psk", std::string("0")) == "1";
    r["active"] = status.value("active", std::string("0")) == "1";
    long long hs = std::atoll(status.value("handshake", std::string("0")).c_str());
    r["handshake_age"] = hs > 0 ? static_cast<long long>(std::time(nullptr)) - hs : -1;
    r["rx"] = std::atoll(status.value("rx", std::string("0")).c_str());
    r["tx"] = std::atoll(status.value("tx", std::string("0")).c_str());
    return json_reply(200, r);
}

// Geheimen uit een gescande QR-code: blijven in BUTT (nooit terug naar de telefoon) tot "Tunnel opslaan".
struct {
    std::string private_key;
    std::string psk;
    std::time_t when = 0;
} qr_secrets;
const int QR_SECRET_SECONDS = 15 * 60;

bool wg_key_ok(const std::string &k)
{
    if (k.size() != 44 || k[43] != '=') {
        return false;
    }
    for (size_t i = 0; i < 43; ++i) {
        char c = k[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/')) {
            return false;
        }
    }
    return std::string("AEIMQUYcgkosw480").find(k[42]) != std::string::npos;
}

// Leest een WireGuard-configuratie (zoals in een QR-code van de server of van wg-quick).
bool parse_wg_config(const std::string &text, json &fields, std::string &priv, std::string &psk)
{
    std::istringstream in(text);
    std::string line, section;
    bool any = false;
    while (std::getline(in, line)) {
        size_t hash = line.find('#');
        if (hash != std::string::npos) {
            line.erase(hash);
        }
        line = trim_ws(line);
        if (line.empty()) {
            continue;
        }
        if (line.front() == '[') {
            section = lower(line);
            if (section == "[peer]" && fields.contains("peer_public_key")) {
                break; // alleen de eerste peer (de server)
            }
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = lower(trim_ws(line.substr(0, eq)));
        std::string val = trim_ws(line.substr(eq + 1));
        if (!wg_value_ok(val)) {
            continue;
        }
        if (section == "[interface]") {
            if (key == "address") {
                fields["address"] = val;
                any = true;
            }
            else if (key == "privatekey" && wg_key_ok(val)) {
                priv = val;
                any = true;
            }
        }
        else if (section == "[peer]") {
            if (key == "publickey") {
                fields["peer_public_key"] = val;
                any = true;
            }
            else if (key == "presharedkey" && wg_key_ok(val)) {
                psk = val;
            }
            else if (key == "endpoint") {
                fields["endpoint"] = val;
            }
            else if (key == "allowedips") {
                fields["allowed_ips"] = val;
            }
            else if (key == "persistentkeepalive") {
                fields["keepalive"] = std::atoi(val.c_str());
            }
        }
    }
    return any;
}

// ---------- QR-code met het adres van de webapp (om andere telefoons toe te voegen) ----------

bool url_ok(const std::string &u)
{
    for (char c : u) {
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == ':' || c == '/' || c == '-')) {
            return false;
        }
    }
    return !u.empty() && u.size() < 200;
}

// SVG van een QR-code via qrencode (pakket qrencode). Leeg als het niet lukt.
std::string qr_svg(const std::string &url)
{
    if (!url_ok(url)) {
        return std::string();
    }
    const char *q = std::getenv("GIIJ_QRENCODE");
    std::string cmd = std::string(q != nullptr ? q : "qrencode") + " -t SVG -l M -m 2 -o - '" + url + "' 2>/dev/null";
    std::string svg;
    if (FILE *f = popen(cmd.c_str(), "r")) {
        char buf[4096];
        size_t got;
        while ((got = std::fread(buf, 1, sizeof(buf), f)) > 0 && svg.size() < 200000) {
            svg.append(buf, got);
        }
        if (pclose(f) != 0) {
            svg.clear();
        }
    }
    size_t start = svg.find("<svg");
    return start == std::string::npos ? std::string() : svg.substr(start);
}

Response web_qr()
{
    std::string suffix = g_web_port == 80 ? std::string("/") : ":" + std::to_string(g_web_port) + "/";
    json list = json::array();
    char host[256] = {0};
    if (gethostname(host, sizeof(host) - 1) == 0 && host[0] != '\0') {
        std::string h(host);
        size_t dot = h.find('.');
        if (dot != std::string::npos) {
            h.erase(dot);
        }
        std::string url = "http://" + h + ".local" + suffix;
        if (url_ok(url)) {
            list.push_back({{"label", "Op naam"}, {"url", url}, {"svg", qr_svg(url)}});
        }
    }
    struct ifaddrs *ifs = nullptr;
    if (getifaddrs(&ifs) == 0) {
        for (struct ifaddrs *i = ifs; i != nullptr; i = i->ifa_next) {
            if (i->ifa_addr == nullptr || i->ifa_addr->sa_family != AF_INET || (i->ifa_flags & IFF_LOOPBACK) || !(i->ifa_flags & IFF_UP)) {
                continue;
            }
            std::string name = i->ifa_name != nullptr ? i->ifa_name : "";
            if (name == "giij" || name.rfind("wg", 0) == 0 || name.rfind("utun", 0) == 0 || name.rfind("docker", 0) == 0) {
                continue; // tunnel: niet bereikbaar vanaf een telefoon in de kerk
            }
            char ip[INET_ADDRSTRLEN] = {0};
            inet_ntop(AF_INET, &reinterpret_cast<struct sockaddr_in *>(i->ifa_addr)->sin_addr, ip, sizeof(ip));
            std::string url = std::string("http://") + ip + suffix;
            std::string label = name.rfind("wl", 0) == 0 ? "Via wifi (" + std::string(ip) + ")" : "Via IP-adres (" + std::string(ip) + ")";
            list.push_back({{"label", label}, {"url", url}, {"svg", qr_svg(url)}});
        }
        freeifaddrs(ifs);
    }
    return json_reply(200, {{"addresses", list}});
}

// Foto met een QR-code: de Pi leest hem met zbarimg (pakket zbar-tools) en vult de velden in.
Response wg_qr(const json &body)
{
    if (wg_helper().empty()) {
        return error_reply(409, "WireGuard is op dit apparaat niet beschikbaar.");
    }
    std::string b64 = body.value("image", std::string());
    size_t comma = b64.find(',');
    if (b64.rfind("data:", 0) == 0 && comma != std::string::npos) {
        b64.erase(0, comma + 1);
    }
    if (b64.empty() || b64.size() > static_cast<size_t>(MAX_QR_BODY)) {
        return error_reply(400, "Geen foto ontvangen.");
    }
    std::string img(b64.size() / 4 * 3 + 3, '\0');
    int n = EVP_DecodeBlock(reinterpret_cast<unsigned char *>(&img[0]), reinterpret_cast<const unsigned char *>(b64.data()),
                            static_cast<int>(b64.size()));
    if (n < 8) {
        return error_reply(400, "De foto is niet goed aangekomen.");
    }
    img.resize(static_cast<size_t>(n));
    bool jpeg = static_cast<unsigned char>(img[0]) == 0xFF && static_cast<unsigned char>(img[1]) == 0xD8;
    bool png = img.compare(0, 8, "\x89PNG\r\n\x1a\n") == 0;
    if (!jpeg && !png) {
        return error_reply(400, "Gebruik een foto (JPEG of PNG).");
    }
    std::string tmp = g_state_dir + (png ? "/wg-qr.png" : "/wg-qr.jpg");
    if (tmp.find('\'') != std::string::npos) {
        return error_reply(503, "Map met instellingen heeft een ongeldige naam.");
    }
    {
        int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd < 0) {
            return error_reply(503, "Kon de foto niet opslaan.");
        }
        send_all_file(fd, img);
        close(fd);
    }
    const char *z = std::getenv("GIIJ_ZBARIMG");
    std::string cmd = std::string(z != nullptr ? z : "zbarimg") + " --raw -q -Sdisable -Sqrcode.enable '" + tmp + "' 2>/dev/null";
    std::string text;
    int rc = -1;
    if (FILE *f = popen(cmd.c_str(), "r")) {
        char buf[1024];
        size_t got;
        while ((got = std::fread(buf, 1, sizeof(buf), f)) > 0 && text.size() < 8192) {
            text.append(buf, got);
        }
        rc = pclose(f);
    }
    std::remove(tmp.c_str());
    if (rc != -1 && WIFEXITED(rc) && WEXITSTATUS(rc) == 127) {
        return error_reply(503, "De QR-lezer ontbreekt op de Pi (installeer zbar-tools).");
    }
    if (text.empty()) {
        return error_reply(422, "Geen QR-code gevonden. Zorg dat de hele code scherp en recht in beeld is.");
    }
    json fields = json::object();
    std::string priv, psk;
    if (!parse_wg_config(text, fields, priv, psk)) {
        return error_reply(422, "Dit is geen WireGuard-QR-code.");
    }
    {
        std::lock_guard<std::mutex> lock(wg_mutex);
        qr_secrets.private_key = priv;
        qr_secrets.psk = psk;
        qr_secrets.when = std::time(nullptr);
    }
    fields["has_private_key"] = !priv.empty();
    fields["has_psk"] = !psk.empty();
    return json_reply(200, fields);
}

Response wg_apply(const json &body)
{
    std::lock_guard<std::mutex> lock(wg_mutex);
    if (wg_helper().empty()) {
        return error_reply(409, "WireGuard is op dit apparaat niet beschikbaar.");
    }
    std::string lines;
    lines += std::string("enabled=") + (body.value("enabled", false) ? "1" : "0") + "\n";
    for (const char *k : {"address", "peer_public_key", "endpoint", "allowed_ips", "psk"}) {
        std::string v = body.value(k, std::string());
        if (!wg_value_ok(v)) {
            return error_reply(400, "Ongeldige tekens in de tunnelinstellingen.");
        }
        lines += std::string(k) + "=" + v + "\n";
    }
    lines += "keepalive=" + std::to_string(body.value("keepalive", 25)) + "\n";
    bool used_qr = false;
    if (body.value("use_qr", false)) {
        if (std::time(nullptr) - qr_secrets.when > QR_SECRET_SECONDS) {
            return error_reply(409, "De gescande QR-code is verlopen. Scan hem opnieuw.");
        }
        if (!qr_secrets.private_key.empty()) {
            lines += "private_key=" + qr_secrets.private_key + "\n";
        }
        if (!qr_secrets.psk.empty() && body.value("psk", std::string()).empty()) {
            lines += "psk=" + qr_secrets.psk + "\n";
        }
        used_qr = true;
    }

    // Via een bestand dat alleen BUTT kan lezen (de preshared key kan erin staan); daarna weg.
    std::string tmp = g_state_dir + "/wg-request.tmp";
    if (tmp.find('\'') != std::string::npos) {
        return error_reply(503, "Map met instellingen heeft een ongeldige naam.");
    }
    {
        int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
        if (fd < 0) {
            return error_reply(503, "Kon de tunnelinstellingen niet wegschrijven.");
        }
        send_all_file(fd, lines);
        close(fd);
    }
    json out = json::object();
    bool ok = wg_run("apply < '" + tmp + "'", out);
    std::remove(tmp.c_str());
    if (!ok || out.value("ok", std::string()) != "1") {
        return error_reply(409, out.value("error", std::string("Tunnel instellen mislukt.")));
    }
    if (used_qr) {
        qr_secrets.private_key.clear();
        qr_secrets.psk.clear();
        qr_secrets.when = 0;
    }
    return json_reply(200, {{"ok", true}});
}

bool read_file(const std::string &path, std::string &out)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return false;
    }
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

Response handle(const Request &req)
{
    // ---- zonder pincode
    if (req.method == "GET" && (req.path == "/" || req.path == "/index.html")) {
        Response r;
        r.type = "text/html; charset=utf-8";
        r.body = WEB_PAGE;
        return r;
    }
    if (req.method == "GET" && req.path == "/manifest.json") {
        Response r;
        r.type = "application/manifest+json";
        r.body = WEB_MANIFEST;
        return r;
    }
    if (req.method == "GET" && (req.path == "/fonts/Archivo-Regular.ttf" || req.path == "/fonts/ArchivoBlack-Regular.ttf" ||
                                req.path == "/icon.png")) {
        Response r;
        std::string file = req.path == "/icon.png" ? g_fonts_dir + "/../icon.png" : g_fonts_dir + req.path.substr(6);
        if (!read_file(file, r.body)) {
            return error_reply(404, "Niet gevonden.");
        }
        r.type = req.path == "/icon.png" ? "image/png" : "font/ttf";
        return r;
    }

    if (!req.path.empty() && req.path.rfind("/api/", 0) != 0) {
        return error_reply(404, "Niet gevonden.");
    }
    // Wijzigingen alleen vanuit de eigen pagina (zie de uitleg bovenaan)
    if (req.method != "GET" && !req.giij_header) {
        return error_reply(403, "Geweigerd.");
    }

    json body = req.body.empty() ? json::object() : json::parse(req.body, nullptr, false);
    if (body.is_discarded() || !body.is_object()) {
        return error_reply(400, "Ongeldige gegevens.");
    }

    if (req.path == "/api/auth" && req.method == "GET") {
        std::lock_guard<std::mutex> lock(auth.mutex);
        return json_reply(200, {{"pin_set", !auth.hash.empty()}});
    }

    if ((req.path == "/api/login" || req.path == "/api/pin/setup") && req.method == "POST") {
        std::string pin = body.value("pin", std::string());
        std::lock_guard<std::mutex> lock(auth.mutex);
        std::time_t now = std::time(nullptr);
        if (auth.locked_until > now) {
            return error_reply(429, "Te vaak fout. Wacht " + std::to_string(auth.locked_until - now) + " seconden.");
        }
        if (req.path == "/api/pin/setup") {
            if (!auth.hash.empty()) {
                return error_reply(403, "Er is al een pincode.");
            }
            if (!valid_pin(pin)) {
                return error_reply(400, "De pincode is 4 tot 8 cijfers.");
            }
            set_pin(pin);
        }
        else if (auth.hash.empty() || pin.empty() || !equal_const(pin_hash(auth.salt, pin), auth.hash)) {
            if (++auth.fails >= MAX_FAILS) {
                auth.fails = 0;
                auth.locked_until = now + LOCK_SECONDS;
            }
            return error_reply(401, "Pincode klopt niet.");
        }
        auth.fails = 0;
        std::string token = new_session();
        if (token.empty()) {
            return error_reply(503, "Kon geen sessie maken.");
        }
        Response r = json_reply(200, {{"ok", true}});
        r.set_cookie = session_cookie(token);
        return r;
    }

    // ---- vanaf hier alleen met een geldige sessie
    if (!session_ok(req.cookie_token)) {
        return error_reply(401, "Log in met de pincode.");
    }

    if (req.path == "/api/logout" && req.method == "POST") {
        std::lock_guard<std::mutex> lock(auth.mutex);
        for (auto it = auth.sessions.begin(); it != auth.sessions.end(); ++it) {
            if (it->first == req.cookie_token) {
                auth.sessions.erase(it);
                break;
            }
        }
        auth_save();
        Response r = json_reply(200, {{"ok", true}});
        r.set_cookie = "giij=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0";
        return r;
    }

    if (req.path == "/api/pin/change" && req.method == "POST") {
        std::string old_pin = body.value("old", std::string());
        std::string new_pin = body.value("new", std::string());
        std::lock_guard<std::mutex> lock(auth.mutex);
        if (!equal_const(pin_hash(auth.salt, old_pin), auth.hash)) {
            return error_reply(401, "De huidige pincode klopt niet.");
        }
        if (!valid_pin(new_pin)) {
            return error_reply(400, "De pincode is 4 tot 8 cijfers.");
        }
        set_pin(new_pin);
        std::string token = new_session();
        Response r = json_reply(200, {{"ok", true}});
        r.set_cookie = session_cookie(token);
        return r;
    }

    if (req.path == "/api/wg" && req.method == "GET") {
        return wg_get();
    }
    if (req.path == "/api/wg" && req.method == "POST") {
        bool idle = false;
        std::string busy = on_gui([] { return std::string(preek::remote::busy() ? "1" : ""); }, idle);
        if (!idle || !busy.empty()) {
            return error_reply(409, "Zet de uitzending eerst uit. De tunnel wordt opnieuw opgebouwd.");
        }
        return wg_apply(body);
    }
    if (req.path == "/api/qr" && req.method == "GET") {
        return web_qr();
    }
    if (req.path == "/api/wg/qr" && req.method == "POST") {
        return wg_qr(body);
    }

    bool ok = false;
    std::string out;
    if (req.path == "/api/state" && req.method == "GET") {
        out = on_gui([] { return remote::state_json(); }, ok);
        if (!ok) {
            return error_reply(503, "BUTT reageert niet.");
        }
        Response r;
        r.body = out;
        return r;
    }
    if (req.path == "/api/monitor" && req.method == "GET") {
        out = on_gui([] { return monitor_json(); }, ok);
        if (!ok) {
            return error_reply(503, "BUTT reageert niet.");
        }
        Response r;
        r.body = out;
        return r;
    }
    if (req.path == "/api/action" && req.method == "POST") {
        std::string name = body.value("name", std::string());
        out = on_gui([name] { return remote::action(name); }, ok);
    }
    else if (req.path == "/api/sermon" && req.method == "POST") {
        std::string d = body.value("datum", std::string());
        std::string s = body.value("serie", std::string());
        std::string t = body.value("titel", std::string());
        std::string p = body.value("spreker", std::string());
        out = on_gui([d, s, t, p] { return remote::sermon_send(d, s, t, p); }, ok);
    }
    else if (req.path == "/api/sermon/fetch" && req.method == "POST") {
        std::string d = body.value("datum", std::string());
        out = on_gui([d] { return remote::sermon_fetch(d); }, ok);
    }
    else if (req.path == "/api/settings" && req.method == "GET") {
        out = on_gui([] { return settings_json(); }, ok);
        if (!ok) {
            return error_reply(503, "BUTT reageert niet.");
        }
        Response r;
        r.body = out;
        return r;
    }
    else if (req.path == "/api/settings" && req.method == "POST") {
        std::string text = req.body;
        out = on_gui([text] { return settings_apply(text); }, ok);
        if (ok && !out.empty()) {
            return error_reply(409, out);
        }
    }
    else {
        return error_reply(404, "Niet gevonden.");
    }
    if (!ok) {
        return error_reply(503, "BUTT reageert niet.");
    }
    if (!out.empty()) {
        return error_reply(409, out);
    }
    return json_reply(200, {{"ok", true}});
}

std::atomic<int> clients{0};

void serve_client(int fd)
{
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#ifdef SO_NOSIGPIPE
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#endif
    Request req;
    if (read_request(fd, req)) {
        write_response(fd, handle(req));
    }
    close(fd);
    clients--;
}

void accept_loop(int listen_fd)
{
    for (;;) {
        int fd = accept(listen_fd, nullptr, nullptr);
        if (fd < 0) {
            continue;
        }
        if (clients >= MAX_CLIENTS) {
            close(fd);
            continue;
        }
        clients++;
        std::thread(serve_client, fd).detach();
    }
}

std::string program_dir()
{
    char buf[PATH_MAX];
#if defined(__APPLE__)
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) != 0) {
        return ".";
    }
    std::string p(buf);
#else
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) {
        return ".";
    }
    std::string p(buf, static_cast<size_t>(n));
#endif
    size_t slash = p.find_last_of('/');
    return slash == std::string::npos ? "." : p.substr(0, slash);
}

} // namespace

void web_start(int port, const std::string &state_dir)
{
    static bool started = false;
    if (started || port < 1 || port > 65535) {
        return;
    }
    started = true;
    g_web_port = port;
    auth_load(state_dir + "/giij-web.json");
    g_state_dir = state_dir;
    g_fonts_dir = program_dir() + "/fonts";

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        print_info("Webapp: kon geen socket maken", 1);
        return;
    }
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 || listen(fd, 16) != 0) {
        print_info(("Webapp: poort " + std::to_string(port) + " is niet beschikbaar").c_str(), 1);
        close(fd);
        return;
    }
    Fl::add_timeout(0.05, run_jobs);
    std::thread(accept_loop, fd).detach();
    print_info(("Webapp actief op poort " + std::to_string(port)).c_str(), 0);
}

} // namespace preek

#endif
