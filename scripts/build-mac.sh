#!/usr/bin/env bash
# GIIJ: bouwt BUTT (Geloof in IJsselstein) voor macOS en maakt er een app van.
#
# Vereist Homebrew met:
#   brew install autoconf automake libtool pkgconf gettext fltk lame libvorbis libogg \
#                opus flac portaudio portmidi libsamplerate dylibbundler
# Gebruik (vanuit de repository):
#   bash scripts/build-mac.sh
# Resultaat:
#   dist/BUTT GIIJ.app                       de app, met alle bibliotheken erin
#   dist/butt-giij-<versie>-macos-<arch>.zip dezelfde app als zip
#
# De build gebeurt in een tijdelijke kopie zonder spaties in het pad (autotools kan daar
# niet tegen), zodat de repository schoon blijft.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BREW="$(brew --prefix)"
GETTEXT="$(brew --prefix gettext)"
export PATH="$GETTEXT/bin:$BREW/bin:$PATH"

BUILD="$(mktemp -d "${TMPDIR:-/tmp}/butt-giij-mac.XXXXXX")"
rm -rf "$BUILD"
mkdir -p "$BUILD"
# Alle bestanden van de repository, ook nieuwe die nog niet gecommit zijn (maar niet dist/)
(cd "$ROOT" && git ls-files -z --cached --others --exclude-standard | xargs -0 tar -cf -) | tar -xf - -C "$BUILD"

cd "$BUILD"
autoreconf -fi >/dev/null

# ac_cv_prog_cc_c23/c11=no: de Mac-build van BUTT compileert als Objective-C++, en daar past
# de -std=gnu23 die nieuwe autoconf-versies voor C toevoegen niet bij.
./configure --disable-aac \
    ac_cv_prog_cc_c23=no ac_cv_prog_cc_c11=no \
    CPPFLAGS="-I$BREW/include -I$GETTEXT/include -I$BUILD/macos/sb" \
    LDFLAGS="-L$BREW/lib -L$GETTEXT/lib -framework CoreText"
make -j"$(sysctl -n hw.ncpu)"

VERSION="$(sed -n 's/^PACKAGE_VERSION = //p' Makefile)"
ARCH="$(uname -m)"
DIST="$ROOT/dist"
APP="$DIST/BUTT GIIJ.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources/fonts"

cp src/butt "$APP/Contents/MacOS/butt"
cp "$ROOT/icons/giij/giij.icns" "$APP/Contents/Resources/giij.icns"
cp "$ROOT"/res/fonts/*.ttf "$ROOT/res/fonts/OFL-Archivo.txt" "$APP/Contents/Resources/fonts/"
cp "$ROOT/COPYING" "$ROOT/README-GIIJ.md" "$APP/Contents/Resources/"
sed "s/@VERSION@/$VERSION/g" "$ROOT/macos/Info.plist.in" > "$APP/Contents/Info.plist"

# Bibliotheken van Homebrew in de app zetten, zodat hij ook zonder Homebrew werkt
dylibbundler -od -b -x "$APP/Contents/MacOS/butt" -d "$APP/Contents/libs" -p @executable_path/../libs/ >/dev/null

# Na het aanpassen van de bibliotheken opnieuw (ad hoc) ondertekenen; nodig op Apple Silicon
codesign --force --deep --sign - "$APP"

rm -f "$DIST/butt-giij-$VERSION-macos-$ARCH.zip"
(cd "$DIST" && ditto -c -k --keepParent "BUTT GIIJ.app" "butt-giij-$VERSION-macos-$ARCH.zip")
echo "Klaar: $APP"
