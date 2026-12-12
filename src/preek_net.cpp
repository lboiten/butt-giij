// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md

#include "preek_net.h"

#include "preek_core.h"

#include <curl/curl.h>
#include <FL/Fl.H>

#include <deque>
#include <mutex>
#include <thread>

namespace preek {

namespace {

// Maximum om een kapot of misbruikt antwoord niet onbeperkt in het geheugen te laten groeien.
constexpr size_t MAX_BODY_BYTES = 2 * 1024 * 1024;

size_t write_cb(char *ptr, size_t size, size_t nmemb, void *userdata)
{
    std::string *body = static_cast<std::string *>(userdata);
    size_t total = size * nmemb;
    if (body->size() + total > MAX_BODY_BYTES) {
        return 0; // libcurl breekt dan af
    }
    body->append(ptr, total);
    return total;
}

struct Handoff {
    std::function<void(const Reply &)> done;
    Reply reply;
};

// Antwoorden van de netwerkthreads, opgehaald door de GUI-thread (poll).
// Bewust niet via Fl::awake(): dat maakt zijn interne slot pas bij het eerste gebruik aan,
// en als drie threads dat bij het opstarten tegelijk doen, crasht BUTT (2026-12-12).
struct Inbox {
    std::mutex lock;
    std::deque<Handoff *> ready;
};

// Wordt nooit opgeruimd: een thread kan nog bezig zijn als BUTT stopt.
Inbox &inbox()
{
    static Inbox *box = new Inbox();
    return *box;
}

const double POLL_SECONDS = 0.1;
int in_flight = 0; // alleen gebruikt in de GUI-thread

// Draait in de GUI-thread zolang er aanvragen lopen.
void poll(void *)
{
    std::deque<Handoff *> ready;
    {
        std::lock_guard<std::mutex> guard(inbox().lock);
        ready.swap(inbox().ready);
    }
    in_flight -= static_cast<int>(ready.size());
    if (in_flight > 0) {
        Fl::repeat_timeout(POLL_SECONDS, poll);
    }
    for (Handoff *h : ready) {
        if (h->done) {
            h->done(h->reply);
        }
        delete h;
    }
}

void run_request(std::string url, Kind kind, std::string iso_date, std::function<void(const Reply &)> done)
{
    Handoff *h = new Handoff();
    h->done = std::move(done);
    h->reply.kind = kind;
    h->reply.date = iso_date;

    CURL *curl = curl_easy_init();
    if (curl != nullptr) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, REQUEST_TIMEOUT_SECONDS);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, REQUEST_TIMEOUT_SECONDS);
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "butt-giij/1.47.0-giij.1");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &h->reply.body);

        CURLcode res = curl_easy_perform(curl);
        long http = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
        curl_easy_cleanup(curl);

        h->reply.http = (res == CURLE_OK) ? http : 0;
        h->reply.ok = (res == CURLE_OK && http == 200);
    }

    // Terug naar de GUI-thread
    std::lock_guard<std::mutex> guard(inbox().lock);
    inbox().ready.push_back(h);
}

} // namespace

std::string build_url(const std::string &base_url, Kind kind, const std::string &iso_date)
{
    std::string base = trim(base_url);
    while (!base.empty() && base.back() == '/') {
        base.pop_back();
    }
    switch (kind) {
    case Kind::Series:
        return base + "/wp-json/wp/v2/serie?per_page=100&_fields=name";
    case Kind::Speakers:
        return base + "/wp-json/wp/v2/spreker?per_page=100&_fields=name";
    case Kind::Agenda:
        return base + "/wp-json/giij/v1/dienst?datum=" + iso_date;
    }
    return base;
}

void fetch_async(const std::string &url, Kind kind, const std::string &iso_date,
                 std::function<void(const Reply &)> done)
{
    // Eigen thread per aanvraag: er zijn er maar drie per keer, en de thread is
    // na het antwoord klaar.
    if (in_flight++ == 0) {
        Fl::add_timeout(POLL_SECONDS, poll);
    }
    std::thread(run_request, url, kind, iso_date, std::move(done)).detach();
}

void net_init()
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

} // namespace preek
