#!/usr/bin/env python3
# GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
#
# Maakt een losse demo van de webapp (dist/webapp-demo.html) om te laten zien. Het is precies de
# pagina uit src/preek_web_page.h, met lettertypen en icoon erin, en een nagebootste Pi in plaats
# van de echte: er wordt niets verbonden of uitgezonden. Pincode in de demo: 1234.
#   python3 demo/make-demo.py
import base64
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
src = (ROOT / "src/preek_web_page.h").read_text(encoding="utf-8")
page = re.search(r'WEB_PAGE = R"GIIJ\((.*?)\)GIIJ";', src, re.S).group(1)


def data_uri(path, mime):
    return "data:%s;base64,%s" % (mime, base64.b64encode((ROOT / path).read_bytes()).decode())


page = page.replace("url(/fonts/Archivo-Regular.ttf)", "url(%s)" % data_uri("res/fonts/Archivo-Regular.ttf", "font/ttf"))
page = page.replace("url(/fonts/ArchivoBlack-Regular.ttf)", "url(%s)" % data_uri("res/fonts/ArchivoBlack-Regular.ttf", "font/ttf"))
page = page.replace('src="/icon.png"', 'src="%s"' % data_uri("icons/giij/icon-192.png", "image/png"))
page = page.replace('<link rel="manifest" href="/manifest.json">\n', "")
page = page.replace('<link rel="apple-touch-icon" href="/icon.png">\n', "")
page = page.replace("<title>Uitzending</title>", """<title>Uitzending – demo webapp</title>
<meta name="claude:search" content="Interactieve demo van een webapp om een kerkdienst-livestream te bedienen vanaf een telefoon. Knoppen voor buffer, aan, bidden en uit, geluidsmeters, preekgegevens en instellingen, in een donker-met-oranje huisstijl. Alles is nagebootst; er wordt niets uitgezonden.">""")

DEMO_CSS = """
.demo { background:#FFA000; color:#212121; text-align:center; padding:8px 12px; font-size:15px; }
.demo b { font-family: ArchivoBlack, Archivo, sans-serif; font-weight:normal; }
.demo button { font:inherit; margin-left:8px; border:1px solid #212121; background:transparent; border-radius:999px; padding:2px 10px; cursor:pointer; }
"""
page = page.replace("</style>", DEMO_CSS + "</style>", 1)
page = page.replace("<body>\n", """<body>
<div class="demo"><b>Demo</b> · alles is nagebootst, er wordt niets uitgezonden · pincode <b>1234</b>
<button type="button" id="demoSound">Geluid in de zaal: aan</button></div>
""", 1)

MOCK = r"""<script>
"use strict";
{
// ---------- nagebootste Pi ----------
const now = () => Date.now() / 1000;
const pad = n => String(n).padStart(2, "0");
const today = new Date();
const todayNl = pad(today.getDate()) + "-" + pad(today.getMonth() + 1) + "-" + today.getFullYear();
const hhmm = () => { const d = new Date(); return pad(d.getHours()) + ":" + pad(d.getMinutes()); };
const SAMPLE = { serie: "Advent", titel: "Licht in het donker", spreker: "ds. A. de Jong" };
const S = {
  logged: false, air: "off", since: 0, prayerSince: 0, connectAt: 0, target: "", sound: true,
  soundFor: 0, lastTick: now(), level: -20, listeners: 0, restartUntil: 0,
  sermon: { datum: todayNl, serie: "", titel: "", spreker: "", status: "Vul de gegevens in en klik op Versturen.", busy: false, sent_title: "", pending: false },
  log: "Starten van BUTT 1.47.0-giij.3 (demo)\nWebapp actief op poort 80",
  cfg: {
    server: { type: "icecast", address: "10.8.0.1", port: 8000, mount: "kerk", user: "source", tls: false, has_password: true, tls_available: true },
    info: { name: "Kerk", description: "Kerkdienst", genre: "Kerk", url: "", public: false },
    audio: { device: "USB-mengpaneel: Audio (hw:2,0)", left_ch: 17, right_ch: 18, channels: 2, samplerate: 48000,
             devices: [{ name: "USB-mengpaneel: Audio (hw:2,0)", channels: 18, samplerates: [44100, 48000] },
                       { name: "default", channels: 2, samplerates: [44100, 48000] }] },
    stream: { codec: "mp3", bitrate: 128, codecs: ["mp3", "ogg", "opus", "flac"], bitrates: [32, 48, 64, 80, 96, 112, 128, 160, 192, 256, 320] },
    auto: { connect_at_startup: false, signal_detection: true, signal_seconds: 10, signal_level: 50, silence_detection: true,
            silence_seconds: 600, silence_level: 50, reconnect_delay: 5, autostart: "live" },
    preek: { base_url: "https://luisteren.geloofinijsselstein.nl", auto_agenda: true },
    version: "1.47.0-giij.3",
  },
  wg: { available: true, public_key: "pV3b8q1xY6mZ0tK2wR9sL4nC7hD5eF1gJ8aB3cE6dQ0=", enabled: true, address: "10.8.0.2/24",
        peer_public_key: "Zr4u1Kx9vN2pQ8wE5tY7iO3aS6dF0gH4jL1zX9cV2bM=", endpoint: "stream.voorbeeld.nl:51820",
        allowed_ips: "10.8.0.1/32", keepalive: 25, has_psk: false, active: true, rx: 0, tx: 0 },
};
const log = t => { S.log += "\n" + hhmm() + ": " + t; };
const connected = () => S.air === "standby" || S.air === "live" || S.air === "prayer";
const onAir = () => S.air === "live" || S.air === "prayer";

function sendTitle() {
  if (!S.sermon.pending) return;
  if (!onAir()) { S.sermon.status = "Wordt verstuurd zodra BUTT live is"; return; }
  S.sermon.pending = false;
  S.sermon.status = "Verstuurd om " + hhmm();
  log("Songtitel bijgewerkt:\n" + S.sermon.sent_title);
}

function tick() {
  const t = now(), dt = t - S.lastTick; S.lastTick = t;
  if (S.connectAt && t >= S.connectAt) {
    S.connectAt = 0; S.air = S.target; S.since = t; S.listeners = 6 + Math.floor(Math.random() * 10);
    log("Verbonden met 10.8.0.1:8000 (via WireGuard)");
    if (S.air === "standby") log("Stand-by: verbonden, luisteraars horen stilte");
    if (S.sermon.sent_title) S.sermon.pending = true;
    sendTitle();
  }
  // geluid dat op spraak lijkt
  S.level = S.sound ? Math.max(-45, Math.min(-6, S.level + (Math.random() - 0.5) * 9 + (-18 - S.level) * 0.15)) : -90;
  if (S.air === "standby" && S.sound) S.soundFor += dt; else S.soundFor = 0;
  if (onAir() && Math.random() < 0.02) S.listeners = Math.max(0, S.listeners + (Math.random() < 0.6 ? 1 : -1));
  S.wg.rx += 900; S.wg.tx += onAir() || S.air === "standby" ? 16000 : 300;
}
setInterval(tick, 250);

// ---------- nagebootste monitor (elke seconde een meting, 5 minuten terug) ----------
const M = { h: { t: [], kbps: [], buf: [], l: [], r: [], lan_rx: [], lan_tx: [], wg_rx: [], wg_tx: [] },
            sent: 0, connects: 0, drops: 0, wasOn: false, connAt: 0, start: now(), temp: 47 };
function monTick(tt) {
  const on = connected(), k = on ? 128 + (Math.random() - 0.5) * 6 : 0;
  if (on && !M.wasOn) { M.connects++; M.connAt = tt; }
  M.wasOn = on; M.sent += k / 8 / 1024;
  const lan_tx = k * 1.04 + 2 + Math.random() * 4, lan_rx = 3 + Math.random() * 5 + (Math.random() < 0.03 ? 300 : 0);
  M.temp += (Math.random() - 0.5) * 0.3 + (on ? 0.02 : -0.02); M.temp = Math.min(58, Math.max(44, M.temp));
  const row = { t: Math.round(tt), kbps: Math.round(k), buf: on ? Math.round(Math.random() * 3) : 0,
                l: Math.round(S.level), r: Math.round(S.sound ? S.level - 1.5 : -90),
                lan_rx: Math.round(lan_rx), lan_tx: Math.round(lan_tx), wg_rx: Math.round(on ? 2 : 0.3), wg_tx: Math.round(on ? k * 1.04 : 0.2) };
  for (const key in M.h) { M.h[key].push(row[key]); if (M.h[key].length > 300) M.h[key].shift(); }
}
// vijf minuten geschiedenis vooraf, zodat de grafieken meteen gevuld zijn
for (let i = 300; i > 0; i--) monTick(now() - i);
setInterval(() => monTick(now()), 1000);
const avg = (a, n) => { const x = a.slice(-n); return x.length ? Math.round(x.reduce((p, c) => p + c, 0) / x.length) : 0; };
function monSummary() {
  return { kbps: avg(M.h.kbps, 5), buf: M.h.buf[M.h.buf.length - 1] || 0, temp_c: Math.round(M.temp), ping_ms: connected() ? 14 : 13, level: 0, warnings: [] };
}
function monitor() {
  const t = now(), on = connected();
  return {
    level: 0, warnings: [],
    stream: { connected: on, codec: S.cfg.stream.codec, target_kbps: S.cfg.stream.bitrate, kbps_5s: avg(M.h.kbps, 5), kbps_60s: avg(M.h.kbps, 60),
              sent_mb: Math.round(M.sent * 10) / 10, connected_seconds: on ? Math.round(t - M.connAt) : 0, connects: M.connects, drops: M.drops,
              last_drop_ago: -1, buffer_pct: M.h.buf[M.h.buf.length - 1] || 0, server: "10.8.0.1", port: 8000,
              ping_ms: 14 + Math.round(Math.random() * 4), ping_age: 3 },
    interfaces: [{ name: "eth0", kind: "kabel", rx_kbps: M.h.lan_rx.at(-1), tx_kbps: M.h.lan_tx.at(-1) },
                 { name: "giij", kind: "tunnel", rx_kbps: M.h.wg_rx.at(-1), tx_kbps: M.h.wg_tx.at(-1) },
                 { name: "wlan0", kind: "wifi", rx_kbps: 0, tx_kbps: 0 }],
    pi: { temp_c: Math.round(M.temp * 10) / 10, load1: on ? 0.31 : 0.12, cpus: 4, mem_used_pct: 21, disk_free_mb: 11870,
          uptime_s: Math.round(t - M.start + 86400 * 3 + 7200), butt_uptime_s: Math.round(t - M.start + 7200), power_known: true, power_flags: [] },
    history: M.h, now: Math.round(t),
  };
}

function state() {
  const t = now();
  return {
    air: S.connectAt ? "connecting" : S.air,
    stream_seconds: connected() ? t - S.since : 0,
    prayer_seconds: S.air === "prayer" ? t - S.prayerSince : 0,
    listeners: connected() ? S.listeners : -1,
    left_db: S.level, right_db: S.sound ? S.level - 1.5 : -90, signal: S.sound,
    warning: S.soundFor >= 20, // in de demo na 20 seconden; op de Pi na een minuut
    device_missing: false, device: S.cfg.audio.device, server: "Kerk",
    sermon: Object.assign({ series: ["Advent", "Kerst", "Bergrede"], speakers: ["ds. A. de Jong", "B. Jansen", "C. van Dijk"] }, S.sermon),
    log: S.log,
    mon: monSummary(),
  };
}

function action(name) {
  if (name === "standby") {
    if (S.air === "standby") return "";
    if (connected()) { S.air = "standby"; log("Stand-by: luisteraars horen stilte"); }
    else if (!S.connectAt) { S.target = "standby"; S.connectAt = now() + 1.5; log("Verbinden met 10.8.0.1:8000 …"); }
    else S.target = "standby";
  } else if (name === "live") {
    if (S.air === "prayer") { S.air = "live"; log("Bidden voorbij: luisteraars horen het geluid weer"); }
    else if (S.air === "standby") { S.air = "live"; log("Live: luisteraars horen het geluid"); if (S.sermon.sent_title) S.sermon.pending = true; sendTitle(); }
    else if (!connected() && !S.connectAt) { S.target = "live"; S.connectAt = now() + 1.5; log("Verbinden met 10.8.0.1:8000 …"); }
    else if (S.connectAt) S.target = "live";
  } else if (name === "prayer_on") {
    if (S.air !== "live") return "Bidden kan alleen tijdens live.";
    S.air = "prayer"; S.prayerSince = now(); log("Bidden: luisteraars horen even niets");
  } else if (name === "prayer_off") {
    if (S.air === "prayer") { S.air = "live"; log("Bidden voorbij: luisteraars horen het geluid weer"); }
  } else if (name === "off") {
    S.connectAt = 0; if (connected()) log("Verbinding verbroken"); S.air = "off";
  }
  return "";
}

const reply = (code, body) => new Response(JSON.stringify(body), { status: code, headers: { "Content-Type": "application/json" } });
const wait = ms => new Promise(r => setTimeout(r, ms));

window.fetch = async (path, opt) => {
  await wait(60);
  const post = !!(opt && opt.method === "POST"), body = post && opt.body ? JSON.parse(opt.body) : {};
  if (now() < S.restartUntil) throw new TypeError("demo: Pi start opnieuw");
  if (path === "/api/auth") return reply(200, { pin_set: true });
  if (path === "/api/login") {
    if (body.pin !== "1234") return reply(401, { error: "Pincode klopt niet. In de demo is het 1234." });
    S.logged = true; return reply(200, { ok: true });
  }
  if (!S.logged) return reply(401, { error: "Log in met de pincode." });
  if (path === "/api/logout") { S.logged = false; return reply(200, { ok: true }); }
  if (path === "/api/state") return reply(200, state());
  if (path === "/api/monitor") return reply(200, monitor());
  if (path === "/api/qr") {
    // In de demo een voorbeeldplaatje; de Pi maakt een echte QR-code (qrencode)
    const svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 29 29"><rect width="29" height="29" fill="#fff"/>'
      + [[2,2],[20,2],[2,20]].map(([x,y]) => '<rect x="'+x+'" y="'+y+'" width="7" height="7" fill="#212121"/><rect x="'+(x+1)+'" y="'+(y+1)+'" width="5" height="5" fill="#fff"/><rect x="'+(x+2)+'" y="'+(y+2)+'" width="3" height="3" fill="#212121"/>').join('')
      + '<text x="14.5" y="16" font-size="3.2" text-anchor="middle" font-family="sans-serif" fill="#EF810B">voorbeeld</text></svg>';
    return reply(200, { addresses: [{ label: "Op naam", url: "http://uitzending.local/", svg },
                                     { label: "Via IP-adres (192.168.1.50)", url: "http://192.168.1.50/", svg }] });
  }
  if (path === "/api/action") { const e = action(body.name); return e ? reply(409, { error: e }) : reply(200, { ok: true }); }
  if (path === "/api/sermon") {
    if (!/^\d{2}-\d{2}-\d{4}$/.test(body.datum)) { S.sermon.status = "Datum klopt niet. Gebruik dd-mm-jjjj."; return reply(200, { ok: true }); }
    if (!body.titel.trim()) { S.sermon.status = "Vul een titel in."; return reply(200, { ok: true }); }
    Object.assign(S.sermon, { datum: body.datum, serie: body.serie, titel: body.titel, spreker: body.spreker });
    const [d, m, y] = body.datum.split("-");
    S.sermon.sent_title = [body.titel, body.spreker, body.serie, y + "-" + m + "-" + d].join(" | ");
    S.sermon.pending = true; S.sermon.status = onAir() ? "Versturen…" : "Wordt verstuurd zodra BUTT live is";
    setTimeout(sendTitle, 600);
    return reply(200, { ok: true });
  }
  if (path === "/api/sermon/fetch") {
    S.sermon.busy = true; S.sermon.datum = body.datum; S.sermon.status = "Agenda ophalen…";
    setTimeout(() => { Object.assign(S.sermon, SAMPLE, { busy: false, status: "Uit de agenda ingevuld." }); }, 900);
    return reply(200, { ok: true });
  }
  if (path === "/api/settings" && !post) return reply(200, Object.assign({ connected: connected() || !!S.connectAt }, S.cfg));
  if (path === "/api/settings") {
    if (connected() || S.connectAt) return reply(409, { error: "Zet de uitzending eerst uit. Opslaan start het programma opnieuw." });
    if (!body.server.address) return reply(409, { error: "Vul het adres van de server in (zonder spaties)." });
    const keep = S.cfg.server.has_password || !!body.server.password;
    delete body.server.password;
    Object.assign(S.cfg, body); S.cfg.server = Object.assign({}, body.server, { has_password: keep, tls_available: true });
    log("Instellingen gewijzigd via de webapp. BUTT start opnieuw.");
    S.restartUntil = now() + 3;
    return reply(200, { ok: true });
  }
  if (path === "/api/wg" && !post) {
    const age = S.wg.enabled ? Math.floor(now()) % 30 + 2 : -1;
    return reply(200, Object.assign({}, S.wg, { handshake_age: age, active: S.wg.enabled }));
  }
  if (path === "/api/wg") {
    if (connected()) return reply(409, { error: "Zet de uitzending eerst uit. De tunnel wordt opnieuw opgebouwd." });
    const key = /^[A-Za-z0-9+/]{42}[AEIMQUYcgkosw480]=$/;
    if (body.enabled && !key.test(body.peer_public_key)) return reply(409, { error: "Publieke sleutel van de server klopt niet" });
    if (body.enabled && !/^[\d.]+\/\d+$/.test(body.address)) return reply(409, { error: "Tunneladres van de Pi klopt niet (bijv. 10.8.0.2/24)" });
    Object.assign(S.wg, { enabled: body.enabled, address: body.address, peer_public_key: body.peer_public_key,
                          endpoint: body.endpoint, allowed_ips: body.allowed_ips, keepalive: body.keepalive });
    if (body.psk === "-") S.wg.has_psk = false; else if (body.psk) S.wg.has_psk = true;
    return reply(200, { ok: true });
  }
  if (path === "/api/wg/qr") {
    await wait(900); // in de demo levert elke foto dezelfde voorbeeldcode op
    return reply(200, { address: "10.8.0.2/24", peer_public_key: "Zr4u1Kx9vN2pQ8wE5tY7iO3aS6dF0gH4jL1zX9cV2bM=",
                        endpoint: "stream.voorbeeld.nl:51820", allowed_ips: "10.8.0.1/32", keepalive: 25, has_private_key: false, has_psk: false });
  }
  if (path === "/api/pin/change") {
    if (body.old !== "1234") return reply(401, { error: "De huidige pincode klopt niet." });
    return reply(409, { error: "In de demo blijft de pincode 1234." });
  }
  return reply(404, { error: "Niet gevonden." });
};

document.getElementById("demoSound").addEventListener("click", ev => {
  S.sound = !S.sound;
  ev.target.textContent = "Geluid in de zaal: " + (S.sound ? "aan" : "uit");
});
}
</script>
"""
# De nagebootste Pi komt vóór het script van de pagina
idx = page.index("<script>")
page = page[:idx] + MOCK + page[idx:]

out = ROOT / "dist/webapp-demo.html"
out.parent.mkdir(exist_ok=True)
out.write_text(page, encoding="utf-8")
print(out, len(page) // 1024, "KB")
