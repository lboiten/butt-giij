# Wat de WordPress-plugin moet bieden

De BUTT-aanpassing (venster Preekgegevens) praat met de website via drie adressen. Het basisadres is `https://luisteren.geloofinijsselstein.nl` en is instelbaar in `preek.ini`. Alle antwoorden zijn JSON met UTF-8. BUTT wacht hoogstens **5 seconden** op een antwoord.

## 1. Lijst met series

`GET /wp-json/wp/v2/serie?per_page=100&_fields=name`

```json
[{"name": "Advent"}, {"name": "Vastentijd"}, {"name": "Kerst"}]
```

## 2. Lijst met sprekers

`GET /wp-json/wp/v2/spreker?per_page=100&_fields=name`

```json
[{"name": "Ewoud Holsappel"}, {"name": "Desirée Onvlee"}]
```

Ewoud Holsappel is de voorganger; BUTT zet hem zelf bovenaan de keuzelijst.

## 3. Dienst uit de agenda

`GET /wp-json/giij/v1/dienst?datum=2026-12-13`

Met een dienst (HTTP 200):

```json
{
  "titel": "Ik ben bij je!",
  "spreker": "Ewoud Holsappel",
  "serie": "Advent",
  "aanvang": "2026-12-13T10:00:00"
}
```

- `serie` mag `null` of `""` zijn als er geen serie is.
- `titel` is verplicht. Zonder titel telt het antwoord als kapot.
- Zonder dienst op die datum: HTTP **404**, bijvoorbeeld `{"code": "geen_dienst"}`.
- Andere fouten (500, geen JSON, verkeerd formaat): BUTT toont "Agenda niet bereikbaar, vul zelf in" en gaat door.

## Wat BUTT met de gegevens doet

BUTT stuurt de songtitel via de Icecast-metadata. De server bewaart de laatste titel van een dienst en gebruikt die bij het archiveren eerst. Onderdelen die leeg zijn, vult de server aan uit de agenda. Het titelformaat is:

    Titel | Spreker | Serie | JJJJ-MM-DD

Zonder serie blijft dat deel leeg: `Vrede | Desiree Onvlee |  | 2026-10-25`. Een `|` die iemand zelf typt, wordt `/`.

## Testen zonder de echte plugin

`tests/fake-server/fake_server.py` geeft precies deze antwoorden, met de modes `normal`, `slow` (8 seconden wachten) en `broken` (kapotte antwoorden). Starten met:

    python3 tests/fake-server/fake_server.py --port 8099 --mode normal
