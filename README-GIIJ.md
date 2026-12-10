# BUTT voor Geloof in IJsselstein

Dit is BUTT met een extra venster: **Preekgegevens**. Daarin staan de datum, de serie, de titel en de spreker van de dienst. Die gegevens gaan mee met de stream, zodat het archief de preek zonder handwerk goed zet.

**Op zondag hoeft niemand iets te doen.** Zet de computer aan. BUTT start zoals altijd, en het venster haalt de dienst van vandaag uit de agenda en stuurt die door zodra BUTT verbonden is. Invullen is alleen nodig als het anders loopt dan de agenda zegt.

## Installeren op de kerkcomputer

1. Pak `butt-giij-<versie>-win64.zip` uit in een map.
2. Kopieer alles uit die map over de bestaande BUTT-map heen (waar `butt.exe` staat). Bestaande instellingen blijven staan; je hoeft de server niet opnieuw in te vullen.
3. Start BUTT. Het venster **Preekgegevens** opent naast het hoofdvenster.

Terug naar de oude versie kan altijd: zet de oude `butt.exe` terug.

## Het venster gebruiken

- **Datum**: staat op vandaag. Typ een andere datum als dat nodig is (dd-mm-jjjj).
- **Ophalen uit agenda**: vult de velden voor de datum die er staat.
- **Serie** en **Spreker**: kies uit de lijst, of typ zelf. De voorganger staat bovenaan.
- **Versturen**: stuurt de gegevens naar de server. Pas dan gaan ze mee. Tijdens het typen gebeurt niets.
- De **statusregel** onder de knop zegt wat er gebeurt, bijvoorbeeld "Verstuurd om 10:02".
- In het hoofdvenster staat onderaan de titel die nu verstuurd is, met de knop **Preek** om het venster weer te openen.
- Het bolletje rechtsboven in het venster is **oranje** als BUTT uitzendt en **grijs** als niet.

Alles werkt ook met het toetsenbord: Tab gaat van veld naar veld, Enter bij de titel verstuurt.

## Als het misgaat

- **"Geen dienst in de agenda voor deze datum."** Er staat op die datum niets in de agenda. Vul zelf in of laat het zo.
- **"Agenda niet bereikbaar, vul zelf in."** De website antwoordt niet. Vul de velden zelf in en klik op Versturen. De lijsten met series en sprekers van de laatste keer zijn dan nog beschikbaar.
- **"Wordt verstuurd zodra BUTT live is"**: de titel staat klaar. Zodra BUTT verbonden is, gaat hij vanzelf naar de server. Dat hoef je niet opnieuw te doen.
- **"Versturen mislukt, probeert het opnieuw"**: BUTT probeert het elke 10 seconden opnieuw zolang de verbinding er is.
- **Herstart op dezelfde dag**: de laatst verstuurde gegevens komen terug en worden opnieuw verstuurd. Op een nieuwe dag begint het venster weer bij de agenda.

## Instellingen (`preek.ini`)

Het bestand `preek.ini` staat naast het BUTT-instellingenbestand. Daarin staan:

- `base_url`: het adres van de website (standaard `https://luisteren.geloofinijsselstein.nl`).
- `auto_open`: `1` om het venster bij het starten te openen, `0` om het niet te openen.
- `auto_agenda`: `1` om de dienst van vandaag bij het starten op te halen, `0` om dat niet te doen.

Bewerk dit bestand alleen als BUTT is afgesloten.

## Bouwen

Voor de Windows-versie is een Windows-computer met MSYS2 nodig, of de GitHub-workflow in `.github/workflows/windows.yml`. Met MSYS2 (MINGW64) start je:

    bash scripts/build-windows.sh

Het script draait eerst de unittests, bouwt BUTT en zet de zip en de broncode in `dist/`. De pakketten staan in de workflow. Na installatie van MSYS2 kun je ze zo installeren:

    pacman -S --needed base-devel autoconf automake libtool zip git mingw-w64-x86_64-toolchain mingw-w64-x86_64-pkgconf mingw-w64-x86_64-fltk mingw-w64-x86_64-curl mingw-w64-x86_64-libogg mingw-w64-x86_64-libvorbis mingw-w64-x86_64-lame mingw-w64-x86_64-flac mingw-w64-x86_64-opus mingw-w64-x86_64-portaudio mingw-w64-x86_64-portmidi mingw-w64-x86_64-libsamplerate mingw-w64-x86_64-libdatachannel

De broncode is GPL-2.0. Wordt de exe buiten de kerk gedeeld, dan moet de broncode openbaar zijn; zie de zip met de broncode in `dist/`.
