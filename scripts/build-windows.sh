#!/usr/bin/env bash
# GIIJ: bouwt BUTT (Geloof in IJsselstein) voor Windows 64-bit en pakt alles in dist/.
#
# Draai dit in de MSYS2 MINGW64-omgeving, vanuit de map van de repository:
#   bash scripts/build-windows.sh
# De pakketten staan in README-GIIJ.md (sectie Bouwen). De GitHub Actions-workflow
# .github/workflows/windows.yml doet hetzelfde op een Windows-runner.
#
# Resultaat:
#   dist/butt-giij-<versie>-win64.zip     programma, DLL's, lettertypen en documentatie
#   dist/butt-giij-<versie>-source.tar.gz broncode van deze versie (GPL-2.0)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

if [[ "${MSYSTEM:-}" != "MINGW64" ]]; then
    echo "Start dit script in de MSYS2 MINGW64-omgeving (niet UCRT64 of MSYS)." >&2
    exit 1
fi

for tool in autoreconf make g++ ldd zip; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Ontbrekend gereedschap: $tool. Zie README-GIIJ.md (sectie Bouwen)." >&2
        exit 1
    fi
done

# 1. Unittests voor de pure logica
bash scripts/run-tests.sh

# 2. Bouwen zoals de handleiding van BUTT (autoreconf, configure, make). AAC is niet nodig:
#    de stream is MP3.
autoreconf -fi
./configure --disable-aac --without-jack --without-pulseaudio
make -j"$(nproc)"

if [[ ! -f src/butt.exe ]]; then
    echo "src/butt.exe is niet gebouwd." >&2
    exit 1
fi

# 3. Versie uit configure (bijv. 1.47.0-giij.2)
VERSION="$(sed -n 's/^PACKAGE_VERSION = //p' Makefile)"
NAME="butt-giij-${VERSION}-win64"
DIST="$ROOT/dist"
STAGE="$DIST/$NAME"

rm -rf "$STAGE"
mkdir -p "$STAGE/fonts"

# 4. Programma en de DLL's die het nodig heeft, naast butt.exe
cp src/butt.exe "$STAGE/"
ldd src/butt.exe | awk '/=> \/mingw64\// {print $3}' | sort -u | while read -r dll; do
    cp "$dll" "$STAGE/"
done

# 5. Lettertypen (Archivo en Archivo Black, SIL Open Font License) en documentatie
cp res/fonts/*.ttf "$STAGE/fonts/"
cp res/fonts/OFL-Archivo.txt "$STAGE/fonts/"
cp COPYING README-GIIJ.md CHANGES-GIIJ.md UPSTREAM.md "$STAGE/"

# 6. Zip voor de kerkcomputer
rm -f "$DIST/$NAME.zip"
(cd "$DIST" && zip -qr "$NAME.zip" "$NAME")

# 7. Broncode van deze versie (GPL-2.0: de exe mag niet buiten de kerk gedeeld worden zonder de bron)
if git -C "$ROOT" rev-parse --verify HEAD >/dev/null 2>&1; then
    git -C "$ROOT" archive --format=tar.gz --prefix="butt-giij-${VERSION}-source/" \
        -o "$DIST/butt-giij-${VERSION}-source.tar.gz" HEAD
fi

echo "Klaar: $DIST/$NAME.zip"
