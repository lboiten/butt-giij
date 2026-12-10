#!/usr/bin/env bash
# GIIJ: installeert de bouwafhankelijkheden voor Windows (MSYS2 MINGW64) in /mingw64.
# FLTK en PortMidi staan niet (meer) als pakket in de MSYS2-repository en worden
# daarom uit de bron gebouwd. Draaien vanuit de repository:
#   bash scripts/install-deps-windows.sh
set -euo pipefail

if [[ "${MSYSTEM:-}" != "MINGW64" ]]; then
    echo "Start dit script in de MSYS2 MINGW64-omgeving." >&2
    exit 1
fi

pacman -S --needed --noconfirm \
    git base-devel autoconf automake libtool zip gettext-devel \
    mingw-w64-x86_64-gcc mingw-w64-x86_64-pkgconf mingw-w64-x86_64-cmake \
    mingw-w64-x86_64-curl mingw-w64-x86_64-libogg mingw-w64-x86_64-libvorbis \
    mingw-w64-x86_64-lame mingw-w64-x86_64-flac mingw-w64-x86_64-opus \
    mingw-w64-x86_64-portaudio mingw-w64-x86_64-libsamplerate \
    mingw-w64-x86_64-gettext-runtime

WORK="${TMPDIR:-/tmp}/giij-deps"
rm -rf "$WORK" && mkdir -p "$WORK"
cd "$WORK"

# FLTK 1.3 (BUTT is geschreven voor FLTK 1.3)
curl -fsSL -o fltk.tar.gz https://www.fltk.org/pub/fltk/1.3.9/fltk-1.3.9-source.tar.gz
tar -xzf fltk.tar.gz
cd fltk-1.3.9
./configure --prefix=/mingw64 --enable-shared --disable-gl --enable-threads
make -j"$(nproc)"
make install
cd "$WORK"

# PortMidi
git clone --depth 1 https://github.com/PortMidi/portmidi.git
cmake -S portmidi -B portmidi/build -G "MSYS Makefiles" -DCMAKE_INSTALL_PREFIX=/mingw64 -DBUILD_SHARED_LIBS=ON -DBUILD_TESTS=OFF -DBUILD_PORTMIDI_TESTS=OFF
cmake --build portmidi/build -j"$(nproc)"
cmake --install portmidi/build

# fdk-aac: alleen de headers. BUTT laadt AAC op Windows pas tijdens het draaien uit een
# DLL (src/aac_dll.cpp) en heeft de headers ook nodig als AAC uit staat. De bibliotheek
# zelf wordt niet gebouwd en niet meegeleverd.
git clone --depth 1 --branch v2.0.3 https://github.com/mstorsjo/fdk-aac.git
mkdir -p /mingw64/include/fdk-aac
cp fdk-aac/libAACenc/include/aacenc_lib.h fdk-aac/libAACdec/include/aacdecoder_lib.h \
   fdk-aac/libSYS/include/FDK_audio.h fdk-aac/libSYS/include/genericStds.h \
   fdk-aac/libSYS/include/machine_type.h fdk-aac/libSYS/include/syslib_channelMapDescr.h \
   /mingw64/include/fdk-aac/

echo "Afhankelijkheden geïnstalleerd."
