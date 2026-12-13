# Wijzigingen Geloof in IJsselstein (GIIJ)

Basis: BUTT 1.47.0 (zie UPSTREAM.md). Versie: **1.47.0-giij.3**.

## Nieuwe bestanden

| Bestand | Wat |
|---|---|
| `src/preek_core.h/.cpp` | Titelformaat (`Titel \| Spreker \| Serie \| JJJJ-MM-DD`), datums, JSON-antwoorden van de website, HTML-entiteiten, de wachtrij voor de songtitel. Geen FLTK, geen netwerk. |
| `src/preek_net.h/.cpp` | De drie adressen van de website met libcurl in een eigen thread, 5 seconden time-out, resultaat via `Fl::awake`. |
| `src/preek_store.h/.cpp` | `preek.ini` (instellingen en laatst verstuurde gegevens) en `preek-lijsten.json` (cache van series en sprekers). |
| `src/preek_window.h/.cpp` | Het venster Preekgegevens in FLTK, huisstijl van geloofinijsselstein.nl. |
| `src/preek.h/.cpp` | Koppeling met BUTT: init, knop Preek, songtitel-override, resultaat, verbinden. |
| `src/preek_logo.xpm` | Logo van de kerk (uit de mediabibliotheek van de website), 56×56. |
| `src/third_party/nlohmann/` | nlohmann/json 3.12.0, single header, MIT (`LICENSE.MIT`). |
| `res/fonts/` | Archivo (variabel) en Archivo Black, SIL Open Font License (`OFL-Archivo.txt`). |
| `tests/test_preek_core.cpp` | Unittests voor de logica (104 controles). |
| `tests/fake-server/` | Nepserver voor de drie adressen (normal, slow, broken) en een controle-script. |
| `tests/net_check.cpp` | Controle van de netwerklaag tegen de nepserver. |
| `tests/preview_window.cpp` | Voorbeeldprogramma om het venster zonder BUTT te tekenen. |
| `scripts/run-tests.sh` | Unittests draaien. |
| `scripts/build-windows.sh` | Bouwen voor Windows (MSYS2) en inpakken in `dist/`. |
| `scripts/check-net.sh`, `scripts/preview-window.sh` | Hulpscripts voor de netwerk- en vormgevingscontrole. |
| `.github/workflows/windows.yml` | Dezelfde build op een Windows-runner. |
| `README-GIIJ.md`, `UPSTREAM.md`, `CHANGES-GIIJ.md`, `PLAN.md`, `plugin-spec.md` | Documentatie. |

## Wijzigingen in bestaande bestanden (gemarkeerd met `GIIJ:`)

| Bestand | Wijziging |
|---|---|
| `src/FLTK/fl_callbacks.cpp` | `update_song()`: als er een preek-titel is, gebruikt die de songtitel (prefix/suffix en `cfg.main.song` worden dan overgeslagen). Het resultaat gaat naar `preek::song_result()`. Na het verbinden: `preek::on_connected()`. Venstertitel bij twee plekken. |
| `src/FLTK/flgui.cpp` | Venstertitel `BUTT (Geloof in IJsselstein)`. Include van `preek.h`. |
| `src/butt.cpp` | Startup: `preek::attach_main_window()` voor het tonen van het hoofdvenster, `preek::init()` erna. Extra regel in de opstartmelding. |
| `src/update.cpp` | Updatecontrole uitgeschakeld: BUTT maakt geen verbinding meer met danielnoethen.de (alleen het basisadres en de streamserver zijn toegestaan). |
| `src/Makefile.am` | Nieuwe bronbestanden. |
| `configure.ac` | Versie `1.47.0-giij.1`. |

Niets anders is veranderd. De audiothread, het verbinden en herverbinden, de opdrachtregel (`-u`), de command server en het instellingenbestand van BUTT blijven zoals ze waren.

## Keuzes die bewust zijn gemaakt

- **Songtitel via de bestaande functie.** De preek-titel gaat via `update_song()` en `ic_update_song()`, dezelfde weg als het veld Song Name. Zolang er een preek-titel is, vervangt die het veld Song Name (prefix en suffix vervallen). Het veld Song Name blijft zichtbaar en werkt weer zodra er geen preek-titel is.
- **Songtekst uit bestand of URL.** Zolang er een preek-titel is, heeft die voorrang op de songtekst uit een bestand of URL van BUTT. Die functies blijven werken zodra er geen preek-titel is.
- **Updatecontrole uit.** De upstream-controle belt danielnoethen.de. Dat mag volgens de eisen niet. De knop "controleer op updates" in de instellingen meldt daarom alleen dat de controle niet lukt.
- **Aparte instellingen.** De instellingen staan in `preek.ini` naast het BUTT-instellingenbestand. Het BUTT-instellingenbestand wordt niet aangepast, dus bestaande instellingen blijven werken.
- **Lettergrootte.** Alle tekst is minimaal 21 pixels, wat bij 96 dpi ongeveer 16 punten is.
- **Geen installatieprogramma.** De broncode bevat geen installatiescript voor Windows. Er is dus een zip, geen installer.
- **Logo.** Het logo is als XPM in de exe gecompileerd, zodat er geen los bestand nodig is.

## Testen

Zie README-GIIJ.md en de sectie "Testresultaten" in de oplevering. Wat wel en niet is getest staat daar.

## 2026-12-10: één venster, Mac-versie, eigen icoon

- Preekgegevens is nu een paneel in het hoofdvenster, tussen de knoppen en het log, in plaats van een apart venster. De knop **Preek** onderaan vervalt. `src/FLTK/fl_callbacks.cpp` en `src/FLTK/fl_funcs.cpp`: de minimale vensterhoogte en het terugzetten van de opgeslagen hoogte rekenen nu vanaf de plek van het log (die lager ligt).
- De preek-titel gaat naar Icecast met `charset=UTF-8` als er in de instellingen geen tekenset staat. Zonder dat werd "Desirée" "DesirÃ©e". Alleen voor de preek-titel; andere titels gaan zoals in BUTT.
- Mac-versie: `scripts/build-mac.sh` maakt een app met alle bibliotheken erin. `macos/sb/*.h` vervangen de ScriptingBridge-headers die normaal met Xcode gemaakt worden. `src/FLTK/Fl_My_Native_File_Chooser_MAC.mm`: eigen klassenamen, zodat ze niet botsen met de gedeelde FLTK-bibliotheek.
- Lettertypen: Archivo Regular (statisch) in plaats van het variabele lettertype; op de Mac geladen via CoreText. Tekstgrootte 21 pixels op Windows, 16 punten op de Mac (even groot).
- Eigen icoon (`icons/giij/`, getekend met `make_icon.py`): oranje microfoon met een kruis als standaard en witte golven op een donker vlak. Voor `butt.exe` (via `src/resource.rc`) en de Mac-app.
- Windows-build: FLTK 1.3.9 en PortMidi worden uit de bron gebouwd (`scripts/install-deps-windows.sh`); ze staan niet meer in MSYS2.

## 2026-12-12: heel BUTT in de huisstijl, crash bij het opstarten opgelost

- Alle vensters (hoofdvenster, instellingen, mixer, codec, server toevoegen) in de huisstijl: Archivo, oranje accenten, pilknoppen, velden met ronde hoeken. Nieuw: `src/preek_theme.cpp/.h` en `src/preek_style.h` (gedeelde kleuren en tekenhulpen). Het thema vervangt de kleuren, lettertypen en randen van FLTK op één plek; de schermen zelf zijn niet herbouwd.
- De verbindknop is oranje in plaats van groen als BUTT uitzendt (`src/FLTK/fl_callbacks.cpp`). De VU-meter houdt groen, geel en rood.
- In het display staat "Geloof in IJsselstein" in plaats van de wisselende reclame (`src/FLTK/fl_timer_funcs.cpp`). De vermelding van Daniel Nöthen in het log en het tabblad Donate blijven staan.
- `src/FLTK/FL/Fl_My_Value_Slider.H`: het invoervenstertje van een schuif heeft de gewone achtergrond.
- Opgelost: BUTT kon bij het opstarten crashen als de website snel een fout gaf. Drie netwerkthreads gebruikten tegelijk `Fl::awake()`, dat zijn slot pas bij het eerste gebruik aanmaakt. `src/preek_net.cpp` gebruikt nu een eigen wachtrij die de GUI-thread uitleest.

## 2026-12-12: stand-by (versie 1.47.0-giij.2)

- Nieuwe stand tussen niet verbonden en live: verbonden, maar de server krijgt stilte. Knoppen **Stand-by** en **Ga live** in het paneel (`src/preek_window.cpp`), logica in `src/preek.cpp`.
- `src/port_audio.cpp`: tijdens stand-by gaat er stilte in de buffer naar de server. De meters, de signaal- en stiltedetectie en de opname krijgen het echte geluid.
- `src/FLTK/fl_timer_funcs.cpp`: automatisch stoppen bij stilte telt niet tijdens stand-by. Zonder stand-by is er niets veranderd.
- `src/FLTK/fl_callbacks.cpp`: songtitels wachten tot live; stand-by vervalt bij het verbreken of mislukken van de verbinding, zodat een automatische start altijd live is. Bij opnieuw verbinden na een storing blijft de stand zoals hij was.
- Automatisch starten roept `button_connect_cb()` ook aan als er al verbinding is. Daarom heft alleen een klik op de verbindknop stand-by op, niet die functie.
- Waarschuwing "Je bent niet live!" na een minuut geluid tijdens stand-by (`StandbyWatch` in `src/preek_core`, met unittests).

## 2026-12-13: Raspberry Pi met webapp, Bidden, WireGuard (versie 1.47.0-giij.3)

- **Pi-versie** (`pi/`): `install.sh` bouwt BUTT op de Pi en zet het als systeemdienst `butt-giij` neer, zonder scherm (Xvfb). Beginwaarden in `pi/butt-pi.cfg`. Handleiding in `pi/README-PI.md`.
- **Webapp** (`src/preek_web.cpp`, `src/preek_web_page.h`): een kleine webserver in BUTT, alleen actief als `GIIJ_WEB_PORT` gezet is. Bediening (Buffer, Aan, Bidden, Uit), meters, preekgegevens, log en instellingen. Pincode (PBKDF2-SHA256) in `giij-web.json`, sessiecookie, kop `X-GIIJ` tegen verzoeken van andere sites, 60 seconden wachten na 5 foute pogingen.
- **Instellingen via de webapp** (`src/preek_settings.cpp`): server, stream-info, geluidskaart en kanalen, samplerate, codec, bitrate en het automatisch starten en stoppen. Opslaan gaat via het gewone instellingenbestand van BUTT; daarna start BUTT opnieuw. Het wachtwoord van de server gaat nooit naar de webapp.
- **Bidden**: tijdens live even stilte naar de server, terwijl de verbinding blijft. `preek::silent()` in `src/port_audio.cpp` en `src/FLTK/fl_timer_funcs.cpp` vervangt `preek::standby()`; automatisch stoppen bij stilte telt dan niet.
- **Automatisch verbinden in buffer** (`autostart=buffer` in `preek.ini`): alleen als een vrijwilliger dat kiest. Na een storing blijft de stand zoals hij was.
- **Schermloos** (`GIIJ_HEADLESS=1`): meldingen van BUTT worden gelogd en vanzelf gesloten. Een USB-kaart wordt ook gevonden als het ALSA-nummer in de naam verschuift. Ontbreekt de kaart, dan start BUTT elke minuut opnieuw, zonder de ingestelde kaart te overschrijven.
- **WireGuard** (`pi/giij-wg`, `pi/vps-wireguard.sh`): tunnel van de Pi naar de server, in te stellen in de webapp. De geheime sleutel blijft in `/etc/wireguard`; BUTT mag via sudo alleen vier vaste opdrachten van `giij-wg` uitvoeren.
- **CI** (`.github/workflows/pi.yml`): bouwt en test op ARM64 (Debian bookworm en trixie, zoals Raspberry Pi OS) met een rooktest van de webapp (`tests/pi-smoke.sh`).
- Op Windows en de Mac verandert er niets zolang `GIIJ_WEB_PORT` en `GIIJ_HEADLESS` niet gezet zijn.
- Webapp, Preekgegevens: knop ▾ bij Serie en Spreker toont eerdere keuzes als knoppen (een datalist zie je op telefoons niet), voorbeeldteksten in de velden en een regel "Zo zien luisteraars het".
- WireGuard via QR-code: in de webapp knop **QR-code van de server scannen**. De telefoon stuurt een (verkleinde) foto naar de Pi; de Pi leest hem met `zbarimg` (pakket zbar-tools, nieuw in `pi/install.sh`) en vult de velden in. Een geheime sleutel of preshared key uit de QR-code blijft in BUTT (15 minuten) en gaat alleen via `giij-wg apply` (nieuwe sleutel `private_key`) naar `/etc/wireguard`. `pi/vps-wireguard.sh` toont nu zo'n QR-code (met `--pi-key` zonder geheime sleutel). Camera in de browser kan niet: die werkt alleen via https.
- Herstel: BUTT liep vast als het tunnelhulpprogramma niets teruggaf (bijv. als sudo weigert).
- Demo: instellingen en tunnel werden in de demo niet geladen.
- QR-scannen: de knop opent nu direct de camera van de telefoon (`capture="environment"`); een schermafbeelding kiezen kan via een aparte link.
- **Live monitoring** (`src/preek_monitor.cpp`, route `/api/monitor`, monitorpagina in de webapp): elke seconde de verzonden kbit/s (uit `kbytes_sent`), de vulling van de verzendbuffer (`stream_rb`), geluidsniveau, netwerkverkeer per aansluiting (`/proc/net/dev`, ook de tunnel), en de Pi (temperatuur, belasting, geheugen, SD-kaart, voeding via `get_throttled`). Ping naar de server elke 10 seconden in een eigen thread. Geschiedenis 5 minuten, alleen in het geheugen. Waarschuwingen in gewone taal; een korte samenvatting op de bedieningspagina. Weggevallen verbindingen telt de monitor zelf (BUTT meldt die niet apart). Gebruiker `butt` zit nu ook in groep `video` (spanning uitlezen).
- Rooktest: wacht tot 5 minuten op de webapp (ARM64 nagebootst in CI is traag); beide Debian-versies lopen door als er een faalt.
- **QR-code naar de webapp**: `/api/qr` geeft het adres op naam (`<hostnaam>.local`) en per IP-adres, met een QR-code (SVG van `qrencode`, nieuw in `pi/install.sh`). In de webapp de kaart **Telefoon toevoegen** bij Instellingen, af te drukken. `pi/install.sh` toont aan het eind een QR-code in het terminalvenster.
- **Herstel: BUTT bleef hangen zonder geluidsingang.** Op een schermloze Pi sluit BUTT meldingen nu vanaf het begin van `main()` vanzelf (`preek::headless_early()` in `src/butt.cpp`); eerder pas na het hoofdvenster, waardoor de melding "geen geluidskaart met ingang" BUTT liet hangen. Een Pi 4 heeft zelf geen geluidsingang; staat het mengpaneel bij het opstarten uit, dan zorgt de stille reserve-ingang `giij_stil` (`pi/asoundrc`, wordt `~/.asoundrc` van gebruiker `butt`) dat BUTT toch start. De webapp meldt dan dat de kaart ontbreekt; BUTT zoekt elke minuut opnieuw.
- CI: ook een snelle test op Debian bookworm amd64 (zonder nabootsing), naast arm64.
- **Raspberry Pi 3**: `pi/install.sh` bouwt bij weinig geheugen met minder taken tegelijk (1 GB: één taak), zodat het bouwen op een Pi 3 niet vastloopt. CI test ook 32-bit (armv7). Handleiding: Pi 3 B/B+ ondersteund, met advies over voeding en koeling.
