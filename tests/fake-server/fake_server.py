#!/usr/bin/env python3
"""GIIJ: nepserver voor de drie adressen van de website (zie plugin-spec.md).

Gebruik:
    python3 tests/fake-server/fake_server.py [--port 8099] [--mode normal|slow|broken]

Modes:
    normal  antwoordt direct met het contract
    slow    wacht 8 seconden (langer dan de 5 seconden die BUTT wacht)
    broken  antwoordt met 200 maar met kapotte JSON / het verkeerde formaat
Dienstdata (vast):
    2026-12-13  dienst met serie, spreker en titel met een |
    2026-12-06  dienst zonder serie (serie = null)
    alle andere datums: 404 (geen dienst)
"""

import argparse
import json
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

SERIES = [{"name": "Advent"}, {"name": "Vastentijd"}, {"name": "Kerst"}]
SPEAKERS = [{"name": "Ewoud Holsappel"}, {"name": "Desirée Onvlee"}]
DIENSTEN = {
    "2026-12-13": {
        "titel": "Ik ben bij je!",
        "spreker": "Ewoud Holsappel",
        "serie": "Advent",
        "aanvang": "2026-12-13T10:00:00",
    },
    "2026-12-06": {
        "titel": "Vrede | Gerechtigheid",
        "spreker": "Desirée Onvlee",
        "serie": None,
        "aanvang": "2026-12-06T10:00:00",
    },
}


class Handler(BaseHTTPRequestHandler):
    mode = "normal"

    def log_message(self, fmt, *args):  # stil, de test leest de uitvoer zelf
        return

    def _send(self, code, body, content_type="application/json; charset=UTF-8"):
        data = body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        url = urlparse(self.path)
        if self.mode == "slow":
            time.sleep(8)

        if self.mode == "broken":
            self._send(200, "<html>Onderhoud</html>", "text/html")
            return

        if url.path == "/wp-json/wp/v2/serie":
            self._send(200, json.dumps(SERIES, ensure_ascii=False))
            return
        if url.path == "/wp-json/wp/v2/spreker":
            self._send(200, json.dumps(SPEAKERS, ensure_ascii=False))
            return
        if url.path == "/wp-json/giij/v1/dienst":
            datum = parse_qs(url.query).get("datum", [""])[0]
            dienst = DIENSTEN.get(datum)
            if dienst is None:
                self._send(404, json.dumps({"code": "geen_dienst"}))
                return
            self._send(200, json.dumps(dienst, ensure_ascii=False))
            return

        self._send(404, json.dumps({"code": "onbekend"}))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8099)
    parser.add_argument("--mode", choices=["normal", "slow", "broken"], default="normal")
    args = parser.parse_args()

    Handler.mode = args.mode
    server = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    print(f"fake server op http://127.0.0.1:{args.port} (modus {args.mode})", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
