// GIIJ: controle van de netwerklaag (preek_net.cpp) tegen de nepserver.
// Gebruik: net_check <basis-url> ; drukt per aanvraag de uitkomst af.
// Gedraait door scripts/check-net.sh met de nepserver in modus normal, slow en broken.

#include "preek_net.h"

#include <FL/Fl.H>

#include <cstdio>
#include <ctime>

static int pending = 0;

static void show(const char *name, const preek::Reply &r)
{
    std::printf("%-10s http=%ld ok=%d bytes=%zu\n", name, r.http, r.ok ? 1 : 0, r.body.size());
    --pending;
}

int main(int argc, char **argv)
{
    std::string base = argc > 1 ? argv[1] : "http://127.0.0.1:8099";
    Fl::lock(); // zoals BUTT doet voordat er threads met Fl::awake werken
    preek::net_init();

    std::time_t start = std::time(nullptr);
    pending = 3;
    preek::fetch_async(preek::build_url(base, preek::Kind::Series, ""), preek::Kind::Series, "",
                       [](const preek::Reply &r) { show("series", r); });
    preek::fetch_async(preek::build_url(base, preek::Kind::Speakers, ""), preek::Kind::Speakers, "",
                       [](const preek::Reply &r) { show("sprekers", r); });
    preek::fetch_async(preek::build_url(base, preek::Kind::Agenda, "2026-12-14"), preek::Kind::Agenda, "2026-12-14",
                       [](const preek::Reply &r) { show("agenda", r); });

    while (pending > 0 && std::time(nullptr) - start < 20) {
        Fl::wait(0.05);
    }
    std::printf("klaar na %ld s, openstaand=%d\n", static_cast<long>(std::time(nullptr) - start), pending);
    return pending == 0 ? 0 : 1;
}
