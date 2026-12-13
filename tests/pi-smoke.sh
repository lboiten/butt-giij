#!/bin/bash
# GIIJ: rooktest voor de Pi-versie (draait in CI in een ARM64-container met Debian).
# Start BUTT schermloos met de webapp en controleert inloggen, stand en instellingen.
set -euo pipefail
BIN="${1:-src/butt}"
T="$(mktemp -d)"; cp pi/butt-pi.cfg "$T/butt.cfg"
cp pi/asoundrc "$T/.asoundrc"   # zoals op de Pi: stille reserve-ingang (CI heeft geen geluidskaart)
mkdir -p "$(dirname "$BIN")/fonts"; cp res/fonts/*.ttf "$(dirname "$BIN")/fonts/"
X=""; command -v xvfb-run >/dev/null && X="xvfb-run -a"
HOME="$T" GIIJ_HEADLESS=1 GIIJ_WEB_PORT=${PORT:-8080} GIIJ_WG_HELPER=true $X "$BIN" -c "$T/butt.cfg" > "$T/log" 2>&1 & P=$!
U=http://127.0.0.1:${PORT:-8080}; J="$T/cj"
# In CI draait ARM64 nagebootst (QEMU): opstarten kan dan minuten duren.
for i in $(seq 1 ${WAIT:-300}); do curl -s -o /dev/null "$U/" && break; kill -0 $P 2>/dev/null || break; sleep 1; done
echo "webapp bereikbaar na $i s"
fail() { echo "FOUT: $*"; cat "$T/log"; kill $P || true; exit 1; }
if ! curl -s "$U/" | grep -q "Uitzending"; then
    echo "proces draait: $(kill -0 $P 2>/dev/null && echo ja || echo nee)"
    curl -sv -m 5 "$U/" 2>&1 | head -15
    fail "pagina"
fi
[ "$(curl -s -o /dev/null -w '%{http_code}' "$U/api/state")" = 401 ] || fail "state zonder pincode"
curl -s -c "$J" -H 'X-GIIJ: 1' -d '{"pin":"2468"}' "$U/api/pin/setup" | grep -q '"ok":true' || fail "pincode"
curl -s -b "$J" "$U/api/state" | grep -q '"air":"off"' || fail "state"
curl -s -b "$J" "$U/api/settings" | grep -q '"signal_seconds":10' || fail "instellingen"
sleep 3
curl -s -b "$J" "$U/api/monitor" | python3 -c "
import sys, json
j = json.load(sys.stdin)
assert len(j['history']['t']) >= 2, 'geen geschiedenis'
assert j['stream']['connected'] is False
assert 'pi' in j and 'interfaces' in j
" || fail "monitor"
curl -s -b "$J" "$U/api/state" | grep -q '"mon":' || fail "monitor in state"
if command -v qrencode >/dev/null; then
    curl -s -b "$J" "$U/api/qr" | grep -q '<svg' || fail "QR-code van het adres"
fi
curl -s -b "$J" "$U/api/wg" | grep -q '"available":true' || fail "wireguard"
if command -v qrencode >/dev/null && command -v zbarimg >/dev/null; then
    printf '[Interface]\nAddress = 10.8.0.2/24\n\n[Peer]\nPublicKey = 14T7QuTesoCtB17xjvRdhnu00TtpRDtThwcvcix0u1w=\nEndpoint = stream.voorbeeld.nl:51820\nAllowedIPs = 10.8.0.1/32\nPersistentKeepalive = 25\n' \
        | qrencode -s 8 -o "$T/qr.png"
    printf '{"image":"data:image/png;base64,%s"}' "$(base64 -w0 "$T/qr.png")" > "$T/qr.json"
    curl -s -b "$J" -H 'X-GIIJ: 1' --data-binary @"$T/qr.json" "$U/api/wg/qr" > "$T/qr.out"
    grep -q '"endpoint":"stream.voorbeeld.nl:51820"' "$T/qr.out" || fail "QR-code lezen: $(cat "$T/qr.out")"
    grep -q '"has_private_key":false' "$T/qr.out" || fail "QR-code sleutel"
fi
curl -s -b "$J" -H 'X-GIIJ: 1' -d '{"name":"prayer_on"}' "$U/api/action" | grep -q "alleen tijdens live" || fail "bidden"
kill $P; wait $P 2>/dev/null || true
echo "Rooktest Pi: alles goed"
