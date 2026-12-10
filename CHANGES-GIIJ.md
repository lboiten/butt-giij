# Wijzigingen Geloof in IJsselstein (GIIJ)

Basis: BUTT 1.47.0 (zie UPSTREAM.md). Versie: **1.47.0-giij.1**.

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
| `tests/test_preek_core.cpp` | Unittests voor de logica (93 controles). |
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
