# BUTT op de Raspberry Pi

De Pi vervangt de kerkcomputer. Hij staat in het rack, zonder scherm, en zendt uit zoals BUTT op de computer deed. Je bedient hem met een telefoon of tablet via de **webapp**: open `http://uitzending.local` op hetzelfde netwerk.

## Wat je nodig hebt

- Raspberry Pi 4 (2 GB is genoeg) of Raspberry Pi 3 model B of B+, met officiële voeding en een microSD-kaart van minstens 16 GB.
  - **Pi 3:** gebruik de officiële voeding van 2,5 A; met een gewone telefoonlader krijgt hij te weinig spanning en gaat de uitzending haperen. Een behuizing met koelplaatje is aan te raden. De Monitor in de webapp waarschuwt bij te lage spanning en te hoge temperatuur.
  - De Pi 3A+ (512 MB, geen netwerkaansluiting) en oudere modellen worden niet ondersteund.
- Een netwerkkabel van het rack naar de Pi.
- Een USB-kabel van het mengpaneel naar de Pi. **USB werkt tot ongeveer 5 meter.** Staat het rack verder weg, gebruik dan een actieve USB-verlengkabel.
- Een computer om de SD-kaart te maken, en voor de installatie een keer SSH (zie hieronder).

## Installeren

1. Zet **Raspberry Pi OS Lite (64-bit)** op de SD-kaart (ook voor de Pi 3; de 32-bit-versie werkt ook) met **Raspberry Pi Imager**. Stel daarin vooraf in:
   - hostnaam `uitzending`
   - een gebruiker met wachtwoord
   - **SSH aan**
2. Steek de kaart in de Pi, sluit de netwerkkabel en de USB-kabel van het mengpaneel aan en zet de Pi aan.
3. Log vanaf een computer in hetzelfde netwerk in op de Pi:

        ssh <gebruiker>@uitzending.local

4. Download de nieuwste versie en installeer:

        wget https://github.com/lboiten/butt-giij/releases/latest/download/butt-giij-pi.tar.gz
        tar xzf butt-giij-pi.tar.gz
        cd butt-giij-*-pi
        sudo bash pi/install.sh --pin 1234

   (Geen internet op de Pi? Download `butt-giij-pi.tar.gz` op een computer bij [Releases](https://github.com/lboiten/butt-giij/releases) en kopieer het met `scp butt-giij-pi.tar.gz <gebruiker>@uitzending.local:`.)

   Kies zelf een pincode van 4 tot 8 cijfers. Heb je het instellingenbestand van de oude kerkcomputer (`butt.cfg`, meestal in de map van BUTT), voeg dan `--config butt.cfg` toe. De server staat er dan meteen goed in.

   Het bouwen duurt op een Pi 4 een paar minuten, op een Pi 3 20 tot 30 minuten.
5. Open op een telefoon `http://uitzending.local`. Lukt dat niet, gebruik dan het IP-adres dat het script aan het eind toont. Tip: vraag de netwerkbeheerder de Pi een vast IP-adres te geven.

## Telefoons toevoegen

Aan het eind van de installatie toont het script een QR-code. Scan die met de camera van een telefoon in hetzelfde netwerk en de webapp gaat open.

Later voeg je meer telefoons toe via de webapp: **Instellingen → Telefoon toevoegen**. Daar staan twee QR-codes, een op naam (`uitzending.local`) en een met het IP-adres. Sommige Android-telefoons vinden de naam niet; gebruik dan de code met het IP-adres. Met **Afdrukken** maak je er een vel van, bijvoorbeeld voor op het rack. Wie scant, heeft daarna nog steeds de pincode nodig.

Tip: tik in Safari of Chrome op **Zet op beginscherm**. Dan staat de webapp als app-icoon op de telefoon.

## Eerste keer instellen (webapp, Instellingen)

1. **Geluid**: kies het mengpaneel als geluidskaart en de kanalen voor links en rechts. Bij een mengpaneel met veel USB-kanalen staat de stereomix vaak niet op 1 en 2. Kijk in de handleiding van het mengpaneel welke kanalen de mix zijn.
2. **Streamserver**: adres, poort, mountpoint, gebruiker en wachtwoord. Gaat het via WireGuard, vul dan het tunneladres van de server in (bijv. `10.8.0.1`).
3. **Automatisch**: standaard start de uitzending na 10 seconden geluid en stopt hij na 10 minuten stilte, net als op de computer.
4. Klik op **Opslaan en opnieuw starten**. Dat kan alleen als de uitzending uit staat.

Het wachtwoord van de server is nooit in de webapp te zien. Laat het veld leeg om het te houden.

## WireGuard naar de server

De Pi bouwt zelf een versleutelde tunnel naar de server op. In de kerk hoeft geen poort open. Het makkelijkst gaat het met een **QR-code**.

1. Open in de webapp **Instellingen → WireGuard-tunnel**. Kopieer de **publieke sleutel van deze Pi** en geef die aan de beheerder van de server.
2. De beheerder draait op de server (Azure-VPS) het script `pi/vps-wireguard.sh`:

        sudo bash vps-wireguard.sh --endpoint <publiek-adres-van-de-vps> --pi-key <publieke-sleutel-van-de-pi>

   Het script zet WireGuard op, voegt de Pi toe en toont een **QR-code** in het terminalvenster. In Azure moet bij de netwerkbeveiligingsgroep van de VPS **inkomend UDP 51820** open staan.
3. Tik in de webapp op **QR-code scannen met de camera**. De camera van de telefoon gaat open: richt op de QR-code op het scherm van de beheerder en maak een foto. Heb je een schermafbeelding van de code, tik dan op **Kies een afbeelding**. De Pi leest de code en vult alle velden in.

   Een live zoeker in de pagina (zoals in de WireGuard-app) kan niet: telefoons geven de camera alleen aan pagina's via https, en de webapp op de Pi is http.
4. Controleer de velden en tik op **Tunnel opslaan**. Na een paar seconden staat er "Tunnel werkt" met een groen bolletje.
5. Zet bij **Streamserver** het adres op `10.8.0.1`. Icecast op de server moet op dat adres luisteren, of op alle adressen.

Lukt de foto niet: zorg dat de hele code scherp, recht en zonder schittering in beeld is. Een schermafbeelding werkt het best. Je kunt de velden ook met de hand invullen; het script drukt de waarden onder de QR-code af:

- tunneladres van deze Pi: `10.8.0.2/24`
- publieke sleutel van de server
- server: `<publiek adres van de VPS>:51820`
- adressen door de tunnel: `10.8.0.1/32` (alleen de server; de rest gaat gewoon via internet)

**Over de geheime sleutel.** Met `--pi-key` blijft de geheime sleutel van de Pi op de Pi (`/etc/wireguard`); de QR-code bevat dan niets geheims. Laat de beheerder `--pi-key` weg, dan maakt het script zelf een sleutelpaar en staat de geheime sleutel in de QR-code. De Pi neemt die over bij **Tunnel opslaan**. Laat zo'n code dan aan niemand anders zien. De webapp stuurt een geheime sleutel nooit terug naar een telefoon. De foto gaat via het eigen netwerk naar de Pi en wordt direct na het lezen gewist.

## Op zondag

| Knop | Wat luisteraars horen |
|---|---|
| **Buffer** | Stilte. De Pi is al verbonden; op de meters zie je of het geluid binnenkomt. Voor de controle vóór de dienst. |
| **Aan** | Het geluid. De preektitel gaat mee. |
| **Bidden** | Even niets, bijvoorbeeld tijdens een persoonlijk gebed. De uitzending loopt door. Tik op **Bidden stoppen** om verder te gaan. |
| **Uit** | De uitzending stopt. Tik twee keer, zodat het niet per ongeluk gebeurt. |

- Staat de Pi een minuut op Buffer terwijl er geluid is, dan verschijnt er een oranje melding.
- Automatisch stoppen bij stilte telt niet tijdens Buffer en Bidden.
- Automatisch starten gaat standaard direct naar **Aan**. Wil je dat de Pi eerst op Buffer komt, kies dat bij Instellingen → Automatisch. Dan moet wel iemand op Aan tikken.
- Na een storing verbindt de Pi opnieuw, in dezelfde stand. Ook Bidden blijft dan aan.

## Monitor

Onder de meters op de bedieningspagina staat een regel met de datastroom, de temperatuur van de Pi en de ping naar de server. Tik erop voor de **monitorpagina**, met grafieken van de laatste 5 minuten:

- **Datastroom naar de server**: hoeveel kbit/s er nu naar de server gaat, vergeleken met de ingestelde bitrate. Daarbij: hoe lang de verbinding al staat, hoe vaak hij is weggevallen, de verzendbuffer (loopt die vol, dan houdt het netwerk het niet bij) en de ping naar de server. Ook tijdens Buffer en Bidden gaat er data naar de server: dan is het stilte.
- **Geluid**: het niveau links en rechts.
- **Netwerk**: wat er in en uit gaat via de kabel, de wifi en de WireGuard-tunnel.
- **Raspberry Pi**: temperatuur, belasting, geheugen, vrije ruimte op de SD-kaart, hoe lang de Pi en BUTT aan staan, en of de voeding sterk genoeg is.

Gaat er iets mis, dan wordt de regel oranje of rood met uitleg in gewone taal. Bijvoorbeeld: er gaat minder data naar de server dan ingesteld, de verbinding is weggevallen, de Pi wordt te warm of de voeding is te zwak.

Krijgt de ping geen antwoord, dan staat er "–". Via de WireGuard-tunnel antwoordt de server normaal wel. Zonder tunnel blokkeert Azure ping vaak.

## Als het misgaat

- **"Geluidskaart niet gevonden"**: staat het mengpaneel aan en zit de USB-kabel erin? De Pi zoekt elke minuut opnieuw.
- **"Geen verbinding met de Pi"**: zit de telefoon op het juiste wifi-netwerk? Gastnetwerken kunnen vaak niet bij apparaten op de kabel.
- **Pincode vergeten**: log in op de Pi, verwijder `/var/lib/butt-giij/giij-web.json` en herstart met `sudo systemctl restart butt-giij`. De eerste die de webapp opent, kiest dan een nieuwe pincode.
- **Logboek**: onderaan de bedieningspagina, of op de Pi met `journalctl -u butt-giij -f`.

## Beveiliging

- De webapp werkt alleen binnen het netwerk, zonder https. Iedereen op hetzelfde netwerk kan de pagina openen, maar zonder pincode niets bedienen.
- Na 5 foute pincodes volgt een minuut wachten.
- Je blijft 90 dagen ingelogd op een telefoon. Een nieuwe pincode logt iedereen uit.
- BUTT draait als gewone gebruiker `butt`. Voor de tunnel mag die alleen het hulpprogramma `giij-wg` met vier vaste opdrachten als root starten.
