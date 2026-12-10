#!/usr/bin/env bash
# GIIJ: bouwt en start een voorbeeldvenster van Preekgegevens (zonder BUTT), voor ontwerp-checks.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TMPDIR:-/tmp}/giij-preview"
mkdir -p "$OUT"
FLTK_CFG="${FLTK_CONFIG:-fltk-config}"
"${CXX:-c++}" -std=c++17 -I"$ROOT/src" $("$FLTK_CFG" --cxxflags) \
    "$ROOT/tests/preview_window.cpp" "$ROOT/src/preek_window.cpp" "$ROOT/src/preek_core.cpp" \
    -o "$OUT/preview-window" $("$FLTK_CFG" --ldflags)
"$OUT/preview-window"
