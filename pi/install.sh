#!/bin/bash
# GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
#
# Installeert BUTT (Geloof in IJsselstein) op een Raspberry Pi 3 of 4 met Raspberry Pi OS Lite
# (64-bit aangeraden; 32-bit werkt ook).
# BUTT draait daarna zonder scherm als systeemdienst en is te bedienen met de webapp op
# http://<naam>.local (standaard http://uitzending.local).
#
# Gebruik, vanuit de uitgepakte broncode op de Pi:
#   sudo bash pi/install.sh [--pin 1234] [--config /pad/naar/butt.cfg] [--hostname uitzending]
#
#   --pin       pincode voor de webapp (4 tot 8 cijfers). Zonder: de eerste die de webapp opent,
#               kiest de pincode.
#   --config    bestaand BUTT-instellingenbestand overnemen (bijv. van de oude kerkcomputer).
#               Opnemen wordt uitgezet; de geluidskaart kies je daarna in de webapp.
#   --hostname  naam van de Pi in het netwerk.
#
# Opnieuw uitvoeren is veilig: bestaande instellingen, pincode en tunnel blijven staan.
set -euo pipefail

PIN="" CONFIG="" HOST="uitzending"
while [ $# -gt 0 ]; do
    case "$1" in
    --pin) PIN="$2"; shift 2 ;;
    --config) CONFIG="$2"; shift 2 ;;
    --hostname) HOST="$2"; shift 2 ;;
    *) echo "Onbekende optie: $1" >&2; exit 2 ;;
    esac
done

[ "$(id -u)" = 0 ] || { echo "Start met sudo." >&2; exit 1; }
SRC="$(cd "$(dirname "$0")/.." && pwd)"
APP=/opt/butt-giij
DATA=/var/lib/butt-giij
USER_NAME=butt

if [ -n "$PIN" ] && ! [[ "$PIN" =~ ^[0-9]{4,8}$ ]]; then
    echo "De pincode is 4 tot 8 cijfers." >&2; exit 1
fi
if ! [[ "$HOST" =~ ^[a-z0-9-]{1,63}$ ]]; then
    echo "Gebruik voor --hostname alleen kleine letters, cijfers en -." >&2; exit 1
fi

echo "== 1/6 Pakketten installeren"
export DEBIAN_FRONTEND=noninteractive
apt-get update -q
apt-get install -y -q --no-install-recommends \
    build-essential autoconf automake libtool pkg-config gettext autopoint \
    libfltk1.3-dev libportaudio2 portaudio19-dev libportmidi-dev libmp3lame-dev libvorbis-dev libogg-dev \
    libopus-dev libflac-dev libsamplerate0-dev libcurl4-openssl-dev libssl-dev libdbus-1-dev libx11-dev \
    xvfb xauth fonts-dejavu-core alsa-utils wireguard-tools zbar-tools qrencode avahi-daemon sudo

# Weinig geheugen (Pi 3: 1 GB): bouwen met minder taken tegelijk, anders raakt het geheugen op.
MEM_MB=$(awk '/^MemTotal:/ {print int($2/1024)}' /proc/meminfo)
JOBS=$(nproc)
if [ "$MEM_MB" -lt 1500 ]; then JOBS=1; elif [ "$MEM_MB" -lt 3000 ]; then JOBS=2; fi
if [ "$MEM_MB" -lt 700 ]; then
    echo "Let op: deze Pi heeft maar $MEM_MB MB geheugen. Gebruik minstens een Pi 3 met 1 GB." >&2
fi
if [ "$JOBS" -eq 1 ]; then
    echo "== 2/6 BUTT bouwen (op deze Pi met $MEM_MB MB geheugen duurt dat 20 tot 30 minuten)"
else
    echo "== 2/6 BUTT bouwen (duurt een paar minuten)"
fi
BUILD="$(mktemp -d /tmp/butt-giij-build.XXXXXX)"
cp -a "$SRC"/. "$BUILD"/
cd "$BUILD"
autoreconf -fi >/dev/null
./configure --disable-aac >/dev/null
make -j"$JOBS" >/dev/null
cd /

echo "== 3/6 Installeren in $APP"
id "$USER_NAME" >/dev/null 2>&1 || useradd --system --home "$DATA" --shell /usr/sbin/nologin "$USER_NAME"
usermod -a -G audio,video "$USER_NAME"   # video: spanning van de Pi uitlezen (monitor)
install -d -m 755 -o root -g root "$APP" "$APP/fonts"
install -m 755 -o root -g root "$BUILD/src/butt" "$APP/butt"
install -m 755 -o root -g root "$SRC/pi/giij-wg" "$APP/giij-wg"
install -m 644 -o root -g root "$SRC"/res/fonts/*.ttf "$SRC/res/fonts/OFL-Archivo.txt" "$APP/fonts/"
install -m 644 -o root -g root "$SRC/icons/giij/icon-192.png" "$APP/icon.png"
install -m 644 -o root -g root "$SRC/COPYING" "$SRC/README-GIIJ.md" "$APP/"
rm -rf "$BUILD"

install -d -m 750 -o "$USER_NAME" -g "$USER_NAME" "$DATA"
if [ ! -f "$DATA/butt.cfg" ]; then
    if [ -n "$CONFIG" ]; then
        cp "$CONFIG" "$DATA/butt.cfg"
        # Opnemen doet de server; op de Pi uit. Andere instellingen blijven zoals ze waren.
        python3 - "$DATA/butt.cfg" <<'PY'
import re, sys
p = sys.argv[1]
s = open(p, encoding="utf-8", errors="replace").read().replace("\r\n", "\n")
def setkey(sec, key, val):
    global s
    pat = r"(\[%s\](?:(?!\n\[).)*?\n%s\s*=)[^\n]*" % (re.escape(sec), re.escape(key))
    s2, n = re.subn(pat, lambda m: m.group(1) + " " + val, s, count=1, flags=re.S)
    s = s2
for k, v in [("start_rec", "0"), ("rec_after_launch", "0"), ("signal_detection", "0"), ("silence_detection", "0"),
             ("folder", "/var/lib/butt-giij/")]:
    setkey("record", k, v)
setkey("main", "check_for_update", "0")
setkey("main", "log_file", "")
setkey("gui", "remember_pos", "0")
open(p, "w", encoding="utf-8").write(s)
PY
    else
        cp "$SRC/pi/butt-pi.cfg" "$DATA/butt.cfg"
    fi
fi
if [ -n "$PIN" ] && [ ! -f "$DATA/giij-web.json" ]; then
    printf '{ "pin_initial": "%s" }\n' "$PIN" > "$DATA/giij-web.json"
fi
install -m 644 "$SRC/pi/asoundrc" "$DATA/.asoundrc"   # stille reserve-ingang
chown -R "$USER_NAME:$USER_NAME" "$DATA"
chmod 600 "$DATA/butt.cfg"
[ -f "$DATA/giij-web.json" ] && chmod 600 "$DATA/giij-web.json"

echo "== 4/6 Rechten voor de WireGuard-tunnel"
cat > /etc/sudoers.d/butt-giij <<EOF
# GIIJ: BUTT mag alleen het tunnel-hulpprogramma als root starten, met deze vaste opdrachten.
$USER_NAME ALL=(root) NOPASSWD: $APP/giij-wg pubkey, $APP/giij-wg show, $APP/giij-wg status, $APP/giij-wg apply
EOF
chmod 440 /etc/sudoers.d/butt-giij
visudo -cf /etc/sudoers.d/butt-giij >/dev/null

echo "== 5/6 Systeemdienst"
cat > /etc/systemd/system/butt-giij.service <<EOF
# GIIJ: BUTT (Geloof in IJsselstein) zonder scherm, met webapp op poort 80.
[Unit]
Description=BUTT Geloof in IJsselstein (uitzending)
Wants=network-online.target sound.target
After=network-online.target sound.target

[Service]
User=$USER_NAME
Group=$USER_NAME
SupplementaryGroups=audio video
WorkingDirectory=$DATA
Environment=GIIJ_HEADLESS=1
Environment=GIIJ_WEB_PORT=80
Environment="GIIJ_WG_HELPER=sudo -n $APP/giij-wg"
Environment=HOME=$DATA
AmbientCapabilities=CAP_NET_BIND_SERVICE
ExecStart=/usr/bin/xvfb-run -a -s "-screen 0 1024x1024x24 -nolisten tcp" $APP/butt -c $DATA/butt.cfg
Restart=always
RestartSec=5
PrivateTmp=yes

[Install]
WantedBy=multi-user.target
EOF
systemctl daemon-reload
systemctl enable butt-giij.service >/dev/null
systemctl restart butt-giij.service

echo "== 6/6 Naam in het netwerk en tijdzone"
if [ "$(hostname)" != "$HOST" ]; then
    hostnamectl set-hostname "$HOST"
    sed -i "s/^127\.0\.1\.1.*/127.0.1.1\t$HOST/" /etc/hosts
    systemctl restart avahi-daemon || true
fi
timedatectl set-timezone Europe/Amsterdam || true

IP="$(hostname -I | awk '{print $1}')"
echo
echo "Klaar. Scan deze QR-code met een telefoon in hetzelfde netwerk:"
echo
qrencode -t ansiutf8 -m 2 "http://$IP/" || true
echo
echo "Of open:  http://$HOST.local   of   http://$IP"
echo "Meer telefoons toevoegen: in de webapp bij Instellingen -> Telefoon toevoegen (ook om af te drukken)."
echo "Logboek bekijken: journalctl -u butt-giij -f"
