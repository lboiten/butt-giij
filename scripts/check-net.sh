#!/usr/bin/env bash
# GIIJ: bouwt de netwerkcontrole en draait die tegen de nepserver (normal, broken, slow).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/giij-net"
mkdir -p "$OUT"
FLTK_CFG="${FLTK_CONFIG:-fltk-config}"
"${CXX:-c++}" -std=c++17 -I"$ROOT/src" $("$FLTK_CFG" --cxxflags) \
    "$ROOT/tests/net_check.cpp" "$ROOT/src/preek_net.cpp" "$ROOT/src/preek_core.cpp" \
    -o "$OUT/net_check" $("$FLTK_CFG" --ldflags) -lcurl
PORT=8099
for mode in normal broken slow; do
    python3 "$ROOT/tests/fake-server/fake_server.py" --port $PORT --mode "$mode" >/dev/null 2>&1 &
    pid=$!
    sleep 1
    echo "--- modus $mode"
    "$OUT/net_check" "http://127.0.0.1:$PORT" || true
    kill $pid 2>/dev/null || true
    wait $pid 2>/dev/null || true
done
