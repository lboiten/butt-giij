#!/usr/bin/env bash
# GIIJ: controleert de nepserver tegen het contract (alle drie de modes).
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PORT=8099
fails=0

check() { # naam, verwachte code, url, grep-patroon
    local name="$1" want="$2" url="$3" pat="$4"
    local body code
    body=$(curl -s -m 5 -o - -w '\n%{http_code}' "$url")
    code=$(printf '%s' "$body" | tail -n1)
    body=$(printf '%s' "$body" | sed '$d')
    if [[ "$code" == "$want" ]] && printf '%s' "$body" | grep -q -- "$pat"; then
        echo "ok    $name ($code)"
    else
        echo "FAIL  $name: code=$code verwacht=$want"; fails=$((fails+1))
    fi
}

for mode in normal broken; do
    python3 "$ROOT/tests/fake-server/fake_server.py" --port $PORT --mode "$mode" >/dev/null 2>&1 &
    pid=$!
    sleep 1
    B="http://127.0.0.1:$PORT"
    echo "--- modus $mode"
    if [[ "$mode" == "normal" ]]; then
        check "series"   200 "$B/wp-json/wp/v2/serie?per_page=100&_fields=name" 'Advent'
        check "sprekers" 200 "$B/wp-json/wp/v2/spreker?per_page=100&_fields=name" 'Ewoud Holsappel'
        check "dienst"   200 "$B/wp-json/giij/v1/dienst?datum=2026-12-13" 'Ik ben bij je'
        check "geen dienst" 404 "$B/wp-json/giij/v1/dienst?datum=2026-12-14" 'geen_dienst'
    else
        check "series kapot" 200 "$B/wp-json/wp/v2/serie?per_page=100&_fields=name" 'Onderhoud'
    fi
    kill $pid 2>/dev/null; wait $pid 2>/dev/null
done

# Trage variant: de aanvraag van BUTT (5 s) moet afbreken
python3 "$ROOT/tests/fake-server/fake_server.py" --port $PORT --mode slow >/dev/null 2>&1 &
pid=$!
sleep 1
start=$(date +%s)
curl -s -m 5 -o /dev/null "http://127.0.0.1:$PORT/wp-json/wp/v2/serie" ; rc=$?
took=$(( $(date +%s) - start ))
if [[ $rc -eq 28 && $took -le 6 ]]; then echo "ok    trage server breekt af na 5 s (rc=28, $took s)"; else echo "FAIL  trage server: rc=$rc duur=$took s"; fails=$((fails+1)); fi
kill $pid 2>/dev/null; wait $pid 2>/dev/null

echo "fouten: $fails"
exit $fails
