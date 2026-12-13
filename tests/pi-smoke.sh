#!/bin/bash
# GIIJ: rooktest voor de Pi-versie (draait in CI in een ARM64-container met Debian).
# Start BUTT schermloos met de webapp en controleert inloggen, stand en instellingen.
set -euo pipefail
BIN="${1:-src/butt}"
T="$(mktemp -d)"; cp pi/butt-pi.cfg "$T/butt.cfg"
mkdir -p "$(dirname "$BIN")/fonts"; cp res/fonts/*.ttf "$(dirname "$BIN")/fonts/"
X=""; command -v xvfb-run >/dev/null && X="xvfb-run -a"
GIIJ_HEADLESS=1 GIIJ_WEB_PORT=${PORT:-8080} $X "$BIN" -c "$T/butt.cfg" > "$T/log" 2>&1 & P=$!
U=http://127.0.0.1:${PORT:-8080}; J="$T/cj"
for i in $(seq 1 60); do curl -s -o /dev/null "$U/" && break; sleep 1; done
fail() { echo "FOUT: $*"; cat "$T/log"; kill $P || true; exit 1; }
curl -s "$U/" | grep -q "Uitzending" || fail "pagina"
[ "$(curl -s -o /dev/null -w '%{http_code}' "$U/api/state")" = 401 ] || fail "state zonder pincode"
curl -s -c "$J" -H 'X-GIIJ: 1' -d '{"pin":"2468"}' "$U/api/pin/setup" | grep -q '"ok":true' || fail "pincode"
curl -s -b "$J" "$U/api/state" | grep -q '"air":"off"' || fail "state"
curl -s -b "$J" "$U/api/settings" | grep -q '"signal_seconds":10' || fail "instellingen"
curl -s -b "$J" "$U/api/wg" | grep -q '"available":false' || fail "wireguard"
curl -s -b "$J" -H 'X-GIIJ: 1' -d '{"name":"prayer_on"}' "$U/api/action" | grep -q "alleen tijdens live" || fail "bidden"
kill $P; wait $P 2>/dev/null || true
echo "Rooktest Pi: alles goed"
