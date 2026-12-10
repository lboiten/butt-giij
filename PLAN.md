# PLAN.md — BUTT (Geloof in IJsselstein)

Status: **plan, nog geen code gewijzigd.** Wacht op akkoord voordat de broncode wordt aangepast (volgens de werkwijze in het prompt-document).

## 1. Wat ik heb gelezen

- Bron: BUTT **1.47.0** (`https://danielnoethen.de/butt/release/1.47.0/butt-1.47.0.tar.gz`), uitgepakt in de scratchmap onder `butt-src/butt-1.47.0`.
- Songtitel-flow (de functie die het veld *Song Name* gebruikt):
  - `src/FLTK/fl_callbacks.cpp:1278` `update_song()`: bouwt de titel uit `cfg.main.song` + `song_prefix`/`song_suffix`, kiest `ic_update_song` (Icecast) of `sc_update_song` (Shoutcast), en stuurt via `xc_update_song()`. Doet niets als `connected == 0`.
  - `src/icecast.cpp:489` `ic_update_song()`: HTTP `GET /admin/metadata?mode=updinfo&mount=…&song=…` met basic auth (source-gebruiker + bronwachtwoord), `uri_encode` van de titel.
  - `src/FLTK/fl_timer_funcs.cpp:158` `CMD_UPDATE_SONGNAME` (`-u` op de opdrachtregel / command server): zet het veld `input_cfg_song` en roept `button_cfg_song_go` aan. **Dit blijft werken als we de titel via de bestaande weg sturen.**
- Verbinden: `src/FLTK/fl_callbacks.cpp:60` `connect_thread()` met retry-loop; `src/icecast.cpp:62` `ic_connect()` zet `connected = 1` op `icecast.cpp:443`. Herverbinden via `reconnect_timer` (`fl_timer_funcs.cpp:436`) en `is_connected_timer` (`:444`).
- Instellingen: `src/cfg.cpp` (`cfg_write_file`, `cfg_set_values`, `cfg_create_default`), `src/parseconfig.cpp` (`cfg_parse_file`, `cfg_get_int`). Ini-achtig bestand; nieuwe sectie kan erbij.
- Logo: website-logo is een 512×512 PNG (`geloofinijsselstein.nl/wp-content/uploads/2022/10/…-vierkant-….png`). Gedownload, kan als resource in de exe.
- Huisstijl: de doc-kleuren (#FFA000, #212121, #1F6C7C, #7A4300, enz.) gebruik ik als bron. De publieke site gebruikt daarnaast o.a. #f48600 — ik volg de kleuren uit het prompt-document.
- **Niet bereikbaar:** `https://luisteren.geloofinijsselstein.nl/` gaf HTTP 000 (geen verbinding). De luisterpagina-plugin bestaat dus nog niet; ik bouw tegen het contract en test met een nepserver.
- **Installer:** de broncode bevat geen NSIS/Inno-script (alleen `usr/share`). Volgens de regel "als er een installatiescript is" maak ik dus **geen installatieprogramma**, alleen de zip. Dit meld ik in de oplevering.

## 2. Wat er komt (nieuwe bestanden)

| Bestand | Inhoud |
|---|---|
| `src/preek.h` / `src/preek.cpp` | Titelformaat (`Titel | Spreker | Serie | JJJJ-MM-DD`, `|` → `/`, trim), wachtrij (titel bewaren tot verbonden, opnieuw sturen na elke herverbinding), state (laatst verstuurd, tijd). |
| `src/preek_http.h` / `.cpp` | libcurl in eigen thread: lijsten `serie` en `spreker` (`per_page=100&_fields=name`), agenda `giij/v1/dienst?datum=…` (404 = geen dienst). Timeout 5 s. Resultaat via `Fl::awake`. Lijsten cachen in lokaal bestand. |
| `src/preek_json.h` / `.cpp` | Parser voor de drie JSON-antwoorden (nlohmann/json, header-only, MIT). Kapotte JSON = geen crash, gewoon "Agenda niet bereikbaar". |
| `src/preek_ui.h` / `.cpp` | Venster *Preekgegevens* in FLTK: kopbalk met logo + "Live"-bolletje, velden Datum/Serie/Titel/Spreker, knoppen Ophalen uit agenda / Versturen (pil, oranje), statusregel. Font Archivo/Archivo Black via `Fl::set_font` uit programmamap, val terug op Segoe UI. |
| `src/preek_settings.h` / `.cpp` | Instellingen: basisadres (standaard `https://luisteren.geloofinijsselstein.nl`), venster automatisch openen (ja), automatisch ophalen uit agenda (ja). Eigen sectie `[giij]` in het BUTT-instellingenbestand. |
| `res/` | Logo (PNG), Archivo + Archivo Black (OFL-licentietekst meeleveren). |
| `tests/` | Unittests (C++ of Python-driven) voor titel, JSON, wachtrij. `tests/fake_server.py` met normale, trage en kapotte variant. |
| `scripts/build-windows.sh` | MSYS2 mingw64 build, DLL's naast `butt.exe`, zip `dist/butt-giij-<versie>-win64.zip`. |
| `.github/workflows/windows.yml` | Zelfde build op `windows-latest` met `msys2/setup-msys2`. |
| `UPSTREAM.md`, `CHANGES-GIIJ.md`, `README-GIIJ.md`, `PLAN.md` | Documentatie. Ook `plugin-spec.md` met de drie endpoints en voorbeeldantwoorden (voor de WordPress-plugin). |

## 3. Haken in bestaande code (klein, gemarkeerd met `// GIIJ:`)

1. `src/FLTK/fl_callbacks.cpp` — in `connect_thread()` na succesvol verbinden: `preek_on_connected()`. Ook bij herverbinden (die loop loopt via dezelfde functie).
2. `src/FLTK/fl_callbacks.cpp` — in `update_song()`: als een preek-titel in de wachtrij staat, die gebruiken i.p.v. `cfg.main.song` (één regel ervoor).
3. `src/FLTK/fl_timer_funcs.cpp` — in `app_timer()` of een eigen timer: `preek_tick()` (vensterstatus, live-bolletje).
4. `src/FLTK/flgui.cpp` / `fl_funcs.cpp` — menu/knop *Preek* in het hoofdvenster, en venstertitel `BUTT (Geloof in IJsselstein)`.
5. `src/cfg.cpp` — laden/schrijven van sectie `[giij]` (`cfg_write_file` / `cfg_set_values`).
6. `src/butt.cpp` — startup: `preek_init()`; bij `-u` ongewijzigd laten.
7. `Makefile.am` / `src/Makefile.am` — nieuwe bronnen en `-lcurl`.
8. Over-dialoog: "Aangepaste versie voor Geloof in IJsselstein" (zelfde regel als venstertitel).

Bestaande gedrag blijft: start na opstarten, signaal-start na 10 s, stop na 600 s stilte, herverbinden — geen wijzigingen in die code.

## 4. Ontwerpkeuzes die ik zelf maak (tenzij je anders wilt)

- **Titel via de bestaande functie:** de preek-titel gaat via `update_song()` / `ic_update_song()`. Die functie leest `cfg.main.song`. Dat betekent: zolang de preek-titel actief is, staat die in het veld *Song Name* van het hoofdvenster. Prefix/suffix van BUTT blijven van toepassing zoals nu (ik zet ze op leeg voor de preek-titel, zodat het formaat exact klopt). **Zie vraag 1.**
- **Geen eigen netwerkcode voor metadata.** Alleen `ic_update_song` gebruiken.
- **Opslag "laatst verstuurd":** `preek_state.json` naast het instellingenbestand, met datum. Bij start op dezelfde dag: opnieuw versturen; anders leeg/agenda.
- **Geen geheimen in code:** bronwachtwoord blijft in BUTT-instellingen.
- **Geen verbindingen behalve** basisadres en streamserver (geen telemetrie, geen update-check nieuw toevoegen).
- **Thread-model:** libcurl in worker-thread, resultaten via `Fl::awake`; de audiothread wordt niet aangeraakt.
- **Automatisch versturen bij start:** agenda ophalen na start; zodra `connected == 1` en er een dienst is, titel in wachtrij en verzenden. Geen klik nodig.

## 5. Bouwen en testen

Eerst het origineel bouwen op Windows (MSYS2 mingw64), dan wijzigingen. **Let op:** deze Mac kan geen Windows-exe bouwen. Voor de Windows-build heb ik óf een Windows-machine met MSYS2 nodig, óf de GitHub Actions-runner (dat vereist een GitHub-repository; zie vraag 3).

Test-volgorde:
1. Origineel bouwen en starten (Windows).
2. Titelformaat, lege serie, `|` in titel, lange titel → unittests.
3. JSON-parser met de drie voorbeeldantwoorden + kapotte JSON → unittests.
4. Wachtrij: niet verbonden → bewaard; herverbinden → opnieuw verstuurd → unittests.
5. Fake server: normaal, traag (>5 s), kapot, 404 (geen dienst).
6. Icecast/Liquidsoap in Docker: verbinden, titel sturen, controleren in `status-json.xsl`. (Vereist Docker; ik check dat eerst.)
7. Handmatige lijst (opstarten, signaal, herverbinden, website uit, oude instellingen).

## 6. Vragen die de werking op zondag raken

1. **Song Name:** mag de preek-titel het veld *Song Name* van het hoofdvenster overschrijven zolang de preek-titel actief is? (Mijn voorstel: ja, dat is wat de server nodig heeft, en de prefix/suffix worden dan leeg.)
2. **Bronwachtwoord en instellingen:** mag ik bij het eerste opstarten van de nieuwe versie de bestaande `[giij]`-sectie zelf aanmaken, zonder de bestaande Icecast-instellingen te wijzigen? (Mijn voorstel: ja.)
3. **Repository en Windows-build:** waar komt de repo (GitHub-account/naam), en heb ik een Windows-machine of Actions-runner om de exe te bouwen en te testen? Zonder dat kan ik alleen code en tests op de Mac maken.
4. **Docker:** is Docker op deze Mac beschikbaar voor de Icecast/Liquidsoap-test? (Anders op de Windows-machine of op de Azure-server.)
5. **Installer:** de broncode heeft geen installatiescript. Ik lever alleen de zip, tenzij je een installer wilt (dan ga ik dat apart bouwen met bijvoorbeeld Inno Setup).

## 7. Volgorde na akkoord

1. Git: broncode als één commit op `upstream`, daarbovenop kleine commits op `main`. `UPSTREAM.md` schrijven.
2. Origineel bouwen (Windows of Actions).
3. Titelformaat + wachtrij (+ tests).
4. Lijsten/agenda ophalen + JSON (+ fake server).
5. Venster en huisstijl.
6. Automatisch versturen bij start.
7. Build-scripts, workflow, documentatie, oplevering.
