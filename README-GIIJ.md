# BUTT voor Geloof in IJsselstein

Dit is BUTT met een extra paneel in het hoofdvenster: **Preekgegevens**. Daarin staan de datum, de serie, de titel en de spreker van de dienst. Die gegevens gaan mee met de stream, zodat het archief de preek zonder handwerk goed zet.

**Op zondag hoeft niemand iets te doen.** Zet de computer aan. BUTT start zoals altijd, en het paneel haalt de dienst van vandaag uit de agenda en stuurt die door zodra BUTT verbonden is. Invullen is alleen nodig als het anders loopt dan de agenda zegt.

## Raspberry Pi

Voor de Pi in het rack, met bediening vanaf een telefoon: zie [pi/README-PI.md](pi/README-PI.md).

## Installeren op de kerkcomputer

1. Pak `butt-giij-<versie>-win64.zip` uit in een map.
2. Kopieer alles uit die map over de bestaande BUTT-map heen (waar `butt.exe` staat). Bestaande instellingen blijven staan; je hoeft de server niet opnieuw in te vullen.
3. Start BUTT. Het paneel **Preekgegevens** staat in het hoofdvenster, onder de knoppen van BUTT.

Terug naar de oude versie kan altijd: zet de oude `butt.exe` terug.

## Installeren op een Mac

1. Pak `butt-giij-<versie>-macos-arm64.zip` uit (dubbelklik) en sleep **BUTT GIIJ** naar de map Apps.
2. De eerste keer: klik met de rechtermuisknop op de app en kies **Open**, en daarna nog eens **Open**. De app is niet door Apple ondertekend, dus macOS vraagt dit één keer.
3. Geef toestemming voor de microfoon als macOS daarom vraagt; anders hoort BUTT niets.
4. Vul bij **Settings** de server in (zoals op de kerkcomputer). De Mac-versie gebruikt eigen instellingen in `~/.buttrc`.

De zip werkt op Macs met Apple-chip (M1 en nieuwer).

## Het paneel gebruiken

- **Datum**: staat op vandaag. Typ een andere datum als dat nodig is (dd-mm-jjjj).
- **Ophalen uit agenda**: vult de velden voor de datum die er staat.
- **Serie** en **Spreker**: kies uit de lijst, of typ zelf. De voorganger staat bovenaan.
- **Versturen**: stuurt de gegevens naar de server. Pas dan gaan ze mee. Tijdens het typen gebeurt niets.
- De **statusregel** onder de knop zegt wat er gebeurt, bijvoorbeeld "Verstuurd om 10:02".
- Het bolletje rechtsboven in het paneel is **oranje** als BUTT uitzendt, **licht oranje** bij stand-by en **grijs** als er geen verbinding is.

Alles werkt ook met het toetsenbord: Tab gaat van veld naar veld, Enter bij de titel verstuurt.

## Stand-by en live

Met de twee knoppen bovenaan het paneel kies je wat de luisteraars horen:

- **Stand-by**: BUTT is verbonden met de server, maar luisteraars horen stilte. De meters tonen wel het echte geluid, zodat je de microfoons kunt controleren.
- **Ga live**: luisteraars horen het geluid. De preektitel gaat pas nu mee. De ronde verbindknop van BUTT doet hetzelfde.
- **Naar stand-by**: terug van live naar stilte, zonder de verbinding te verbreken.

Goed om te weten:

- Stand-by is nooit verplicht. Automatisch starten gaat altijd direct **live**. Wil je eerst stand-by, klik daar dan op vóórdat er geluid is. Wie stand-by kiest, moet zelf op **Ga live** klikken.
- Is er een minuut geluid terwijl je op stand-by staat, dan wordt de kopbalk oranje met **"Je bent niet live!"**.
- Automatisch stoppen bij stilte telt niet tijdens stand-by. Eenmaal live werkt het weer.
- Een opname in BUTT bevat ook tijdens stand-by het echte geluid.
- Na een storing verbindt BUTT opnieuw in dezelfde stand. Na de stopknop of een herstart vervalt stand-by.
- Voor de server is stand-by al een verbinding. De website kan dus "live" tonen, en een opname op de server bevat dan de stilte.

## Als het misgaat

- **"Geen dienst in de agenda voor deze datum."** Er staat op die datum niets in de agenda. Vul zelf in of laat het zo.
- **"Agenda niet bereikbaar, vul zelf in."** De website antwoordt niet. Vul de velden zelf in en klik op Versturen. De lijsten met series en sprekers van de laatste keer zijn dan nog beschikbaar.
- **"Wordt verstuurd zodra BUTT live is"**: de titel staat klaar. Zodra BUTT verbonden is, gaat hij vanzelf naar de server. Dat hoef je niet opnieuw te doen.
- **"Versturen mislukt, probeert het opnieuw"**: BUTT probeert het elke 10 seconden opnieuw zolang de verbinding er is.
- **Herstart op dezelfde dag**: de laatst verstuurde gegevens komen terug en worden opnieuw verstuurd. Op een nieuwe dag begint het paneel weer bij de agenda.

## Instellingen (`preek.ini`)

Het bestand `preek.ini` staat naast het BUTT-instellingenbestand. Daarin staan:

- `base_url`: het adres van de website (standaard `https://luisteren.geloofinijsselstein.nl`).
- `auto_open`: wordt niet meer gebruikt (het paneel staat altijd in het hoofdvenster).
- `auto_agenda`: `1` om de dienst van vandaag bij het starten op te halen, `0` om dat niet te doen.

Bewerk dit bestand alleen als BUTT is afgesloten.

## Bouwen

Voor de Windows-versie is een Windows-computer met MSYS2 nodig, of de GitHub-workflow in `.github/workflows/windows.yml`. Met MSYS2 (MINGW64) start je:

    bash scripts/build-windows.sh

Het script draait eerst de unittests, bouwt BUTT en zet de zip en de broncode in `dist/`. De afhankelijkheden installeer je eenmalig met (in MSYS2 MINGW64):

    bash scripts/install-deps-windows.sh

Dat script bouwt ook FLTK en PortMidi, omdat die niet meer als pakket in MSYS2 staan.

Voor de Mac-versie (met Homebrew, zie de pakketten bovenin het script):

    bash scripts/build-mac.sh

Dat maakt `dist/BUTT GIIJ.app` en een zip daarvan.


De broncode is GPL-2.0. Wordt de exe buiten de kerk gedeeld, dan moet de broncode openbaar zijn; zie de zip met de broncode in `dist/`.
