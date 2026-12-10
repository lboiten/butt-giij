# Upstream: BUTT van Daniel Nöthen

Deze repository bevat de broncode van BUTT met de aanpassingen voor Geloof in IJsselstein.

## Branches

- `upstream`: één commit met de ongewijzigde broncode van een BUTT-release
  (`butt-<versie>.tar.gz` van https://danielnoethen.de/butt). Hier staat niets anders op.
- `main`: de aanpassingen (kleine commits) bovenop `upstream`.

Huidige basis: **BUTT 1.47.0** (commit `0b94fd1` op `upstream`).

## Een nieuwe BUTT-release binnenhalen

1. Download de nieuwe bron, bijvoorbeeld `butt-1.48.0.tar.gz`, en pak die uit in een lege map buiten deze repository.
2. Zet de upstream-branch om naar de nieuwe broncode:

   ```bash
   git checkout upstream
   git rm -r -q .
   cp -R /pad/naar/butt-1.48.0/. .
   git add -A
   git commit -m "Import BUTT 1.48.0 upstream source"
   ```

3. Zet de aanpassingen van `main` er bovenop. Eerst de oude basis vinden (de upstream-commit waar `main` op stond) en dan verplaatsen:

   ```bash
   git checkout main
   git rebase --onto upstream 0b94fd1 main   # 0b94fd1 = vorige upstream-commit
   ```

4. Conflicten oplossen. Let op de markeringen `// GIIJ:` en de bestanden `src/preek*.{h,cpp}`: die blijven van ons.
5. Daarna de tests en de Windows-build draaien (zie README-GIIJ.md) en de nieuwe basis in dit bestand bijwerken.

## Waar de aanpassingen in bestaande code zitten

Alle wijzigingen in bestaande bestanden zijn gemarkeerd met `GIIJ:` en staan ook in CHANGES-GIIJ.md.
Bij een nieuwe release zoek je op `GIIJ:` om ze terug te vinden:

```bash
git grep -n "GIIJ:"
```
