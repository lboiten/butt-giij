#!/usr/bin/env bash
# GIIJ: draait de unittests voor de pure logica van het venster Preekgegevens.
# Gebruik: scripts/run-tests.sh   (vereist g++ of clang++ met C++17)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CXX="${CXX:-g++}"
OUT="${TMPDIR:-/tmp}/giij-tests"
mkdir -p "$OUT"
"$CXX" -std=c++17 -Wall -Wextra -Werror -I"$ROOT/src" \
    "$ROOT/tests/test_preek_core.cpp" "$ROOT/src/preek_core.cpp" \
    -o "$OUT/test_preek_core"
"$OUT/test_preek_core"
