// GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
//
// De webapp (één pagina, zonder externe bestanden) voor de bediening op de Raspberry Pi.
// Huisstijl van geloofinijsselstein.nl: donkere kopbalk #212121, oranje #FFA000, Archivo,
// pilknoppen, velden met ronde hoeken van 4 pixels. Alle tekst gaat via textContent (geen HTML
// uit BUTT of de website in de pagina).

#ifndef PREEK_WEB_PAGE_H
#define PREEK_WEB_PAGE_H

namespace preek {

static const char *const WEB_MANIFEST = R"GIIJ({
  "name": "Uitzending Geloof in IJsselstein",
  "short_name": "Uitzending",
  "start_url": "/",
  "display": "standalone",
  "background_color": "#212121",
  "theme_color": "#212121",
  "icons": [{"src": "/icon.png", "sizes": "192x192", "type": "image/png"}]
})GIIJ";

static const char *const WEB_PAGE = R"GIIJ(<!DOCTYPE html>
<html lang="nl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#212121">
<meta name="apple-mobile-web-app-capable" content="yes">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon.png">
<title>Uitzending</title>
<style>
@font-face { font-family: Archivo; src: url(/fonts/Archivo-Regular.ttf); }
@font-face { font-family: ArchivoBlack; src: url(/fonts/ArchivoBlack-Regular.ttf); }
:root { --accent:#FFA000; --hot:#EF810B; --dark:#212121; --bg:#F7F7F7; --line:#E0E0E0; --line2:#BDBDBD;
        --muted:#5E6368; --pale:#FFD999; --ok:#2E7D32; --bad:#C62828; }
* { box-sizing: border-box; }
html, body { margin:0; background:var(--bg); color:var(--dark); font: 17px/1.4 Archivo, "Segoe UI", Helvetica, Arial, sans-serif; }
header { position:sticky; top:0; z-index:5; background:var(--dark); color:#fff; display:flex; align-items:center;
         gap:12px; padding:10px 14px; padding-top:max(10px, env(safe-area-inset-top)); }
header h1 { font: 22px ArchivoBlack, Archivo, sans-serif; margin:0; flex:1; }
header button { background:none; border:1px solid #555; color:#fff; border-radius:999px; padding:6px 14px; font:inherit; }
main { max-width:560px; margin:0 auto; padding:14px; padding-bottom:40px; }
.card { background:#fff; border:1px solid var(--line); border-radius:4px; padding:14px; margin-bottom:14px; }
.card h2 { font: 18px ArchivoBlack, Archivo, sans-serif; margin:0 0 10px; }
.state { border-radius:4px; padding:18px 14px; text-align:center; margin-bottom:14px; background:#9E9E9E; color:#fff; transition: background .2s; }
.state .big { font: 34px ArchivoBlack, Archivo, sans-serif; letter-spacing:.02em; }
.state .sub { margin-top:4px; }
.state.live { background:var(--accent); color:var(--dark); }
.state.standby { background:var(--pale); color:var(--dark); }
.state.prayer { background:var(--dark); color:var(--accent); }
.state.connecting, .state.reconnecting { background:#616161; }
.banner { border-radius:4px; padding:12px 14px; margin-bottom:14px; font-weight:bold; display:none; }
.banner.on { display:block; }
.banner.warn { background:var(--accent); color:var(--dark); }
.banner.bad { background:var(--bad); color:#fff; }
.meter { display:grid; grid-template-columns: 22px 1fr 64px; gap:6px 8px; align-items:center; }
.bar { height:18px; background:#EEE; border-radius:4px; overflow:hidden; position:relative; }
.bar i { position:absolute; left:0; top:0; bottom:0; width:0; background:linear-gradient(90deg,#43A047 0 70%,#FDD835 70% 88%,#E53935 88%); }
.bar i { background-size: var(--w, 100%) 100%; }
.db { text-align:right; font-variant-numeric: tabular-nums; color:var(--muted); }
.buttons { display:grid; grid-template-columns:1fr 1fr; gap:10px; }
.btn { border:1px solid var(--line2); background:var(--bg); color:var(--dark); border-radius:999px; padding:16px 10px;
       font: 19px Archivo, sans-serif; cursor:pointer; touch-action:manipulation; }
.btn:active { background:var(--line); }
.btn.primary { background:var(--accent); border-color:var(--accent); }
.btn.primary:active { background:var(--hot); }
.btn.selected { background:var(--dark); border-color:var(--dark); color:#fff; }
.btn.selected::before { content:"\25CF  "; color:var(--accent); }
.btn.danger { background:var(--bad); border-color:var(--bad); color:#fff; }
.btn[disabled] { opacity:.45; }
.btn.small { padding:10px 16px; font-size:17px; }
label { display:block; margin:10px 0 4px; color:var(--muted); font-size:15px; }
input, select { width:100%; font:inherit; padding:10px; border:1px solid var(--line2); border-radius:4px; background:#fff; color:var(--dark); }
input:focus, select:focus { outline:none; border-color:var(--hot); }
input[type=checkbox] { width:auto; margin-right:8px; transform:scale(1.3); }
.check { display:flex; align-items:center; margin:12px 0 4px; color:var(--dark); font-size:17px; }
.row { display:flex; gap:10px; }
.row > * { flex:1; }
.status { color:var(--muted); margin-top:8px; min-height:1.4em; }
.mono { font-family: ui-monospace, Menlo, Consolas, monospace; font-size:13px; white-space:pre-wrap; word-break:break-all; }
.log { max-height:260px; overflow:auto; background:#FAFAFA; border:1px solid var(--line); border-radius:4px; padding:8px; }
.hint { color:var(--muted); font-size:14px; margin-top:4px; }
.opt { font-size:13px; }
.qrbox { margin:12px 0 4px; padding:12px; border:1px dashed var(--line2); border-radius:4px; }
.qrbox .btn { display:block; width:100%; text-align:center; margin:0 0 6px; color:var(--dark); }
#wgScanStatus.ok { color:var(--dark); font-weight:bold; }
.link { display:inline; margin:0; color:var(--dark); font-size:inherit; text-decoration:underline; cursor:pointer; }
.combo { display:flex; gap:6px; }
.combo input { flex:1; }
.pickbtn { flex:0 0 48px; font-size:20px; border:1px solid var(--line2); border-radius:4px; background:#fff; color:var(--dark); cursor:pointer; }
.pickbtn[aria-expanded=true] { background:var(--dark); color:#fff; }
.picks { display:flex; flex-wrap:wrap; gap:6px; margin-top:6px; }
.picks button { font:inherit; font-size:15px; padding:8px 12px; min-height:40px; border:1px solid var(--line2); border-radius:999px; background:#fff; color:var(--dark); cursor:pointer; }
.picks .empty { color:var(--muted); font-size:14px; }
.preview { margin:14px 0 12px; padding:10px; background:#f3f3f3; border-radius:4px; }
#sPreview { font-weight:bold; overflow-wrap:anywhere; }
#sPreview.empty { font-weight:normal; color:var(--muted); }
.key { background:#FAFAFA; border:1px dashed var(--line2); border-radius:4px; padding:8px; margin-top:6px; }
.hidden { display:none !important; }
#login { max-width:360px; margin:60px auto; text-align:center; }
#login input { text-align:center; font-size:28px; letter-spacing:.3em; }
.dot { display:inline-block; width:10px; height:10px; border-radius:50%; background:#9E9E9E; margin-right:6px; }
.dot.on { background:var(--ok); }
.chip { font-size:14px; border-radius:999px; padding:4px 10px; background:#424242; }
details summary { cursor:pointer; font: 18px ArchivoBlack, Archivo, sans-serif; }
/* monitor */
.monstrip { display:flex; align-items:center; gap:4px; width:100%; margin:0 0 14px; padding:12px 14px; background:#fff; border:1px solid var(--line);
            border-radius:4px; font:inherit; font-size:15px; color:var(--dark); text-align:left; cursor:pointer; }
.monstrip span:nth-child(2) { flex:1; font-variant-numeric: tabular-nums; }
.monstrip .chev { font-size:22px; color:var(--muted); }
.dot.warn { background:var(--accent); }
.dot.bad { background:var(--bad); }
.mstatus { border-radius:4px; padding:12px 14px; margin-bottom:14px; font-weight:bold; background:#E8F5E9; color:var(--ok); }
.mstatus.warn { background:var(--accent); color:var(--dark); }
.mstatus.bad { background:var(--bad); color:#fff; }
.mstatus ul { margin:4px 0 0; padding-left:20px; }
.bignum { font: 40px ArchivoBlack, Archivo, sans-serif; line-height:1.1; font-variant-numeric: tabular-nums; }
.bignum small { font: 16px Archivo, sans-serif; color:var(--muted); }
.chart { display:block; width:100%; height:130px; margin:10px 0 4px; }
.chart text { font: 11px Archivo, sans-serif; fill:var(--muted); }
.legend { display:flex; flex-wrap:wrap; gap:4px 14px; font-size:13px; color:var(--muted); }
.legend i { display:inline-block; width:14px; height:3px; vertical-align:middle; margin-right:5px; }
.tiles { display:grid; grid-template-columns: repeat(2, minmax(0,1fr)); gap:8px; margin-top:12px; }
.tile { background:#FAFAFA; border:1px solid var(--line); border-radius:4px; padding:8px 10px; }
.tile b { display:block; font-size:19px; font-variant-numeric: tabular-nums; overflow-wrap:anywhere; }
.tile span { font-size:13px; color:var(--muted); }
.tile.warn { border-color:var(--accent); background:#FFF3E0; }
.tile.bad { border-color:var(--bad); background:#FFEBEE; }
.iftable { width:100%; border-collapse:collapse; font-size:14px; margin-top:10px; font-variant-numeric: tabular-nums; }
.iftable th, .iftable td { padding:4px 2px; text-align:right; border-bottom:1px solid var(--line); }
.iftable th:first-child, .iftable td:first-child { text-align:left; }
.qrlist { display:flex; flex-wrap:wrap; gap:12px; margin:12px 0; }
.qritem { flex:1 1 120px; min-width:0; text-align:center; }
.qritem img { width:100%; max-width:170px; aspect-ratio:1; image-rendering:pixelated; background:#fff; }
.qritem b { display:block; font-size:15px; }
.qritem span { font-size:14px; color:var(--muted); overflow-wrap:anywhere; }
.printonly { display:none; }
@media print {
  body * { visibility:hidden; }
  #qrCard, #qrCard * { visibility:visible; }
  #qrCard { position:absolute; left:0; top:0; width:100%; border:0; }
  .noprint { display:none !important; }
  .printonly { display:block; }
  .qrtitle { font: 32px ArchivoBlack, Archivo, sans-serif; text-align:center; margin-bottom:8px; }
  #qrCard h2 { display:none; }
  .qritem img { max-width:300px; }
}
</style>
</head>
<body>
<header>
  <img src="/icon.png" alt="" width="32" height="32" onerror="this.remove()">
  <h1 id="hdr">Uitzending</h1>
  <button id="btnSettings" class="hidden" type="button">Instellingen</button>
  <button id="btnBack" class="hidden" type="button">Terug</button>
</header>

<main>
<!-- ============ inloggen ============ -->
<section id="login" class="hidden">
  <h2 id="loginTitle">Pincode</h2>
  <p id="loginText" class="hint">Vul de pincode in om de uitzending te bedienen.</p>
  <form id="loginForm">
    <input id="pin" type="password" inputmode="numeric" autocomplete="current-password" maxlength="8" pattern="[0-9]*">
    <div style="height:12px"></div>
    <button class="btn primary" style="width:100%" type="submit" id="loginBtn">Inloggen</button>
  </form>
  <div class="status" id="loginStatus"></div>
</section>

<!-- ============ bediening ============ -->
<section id="control" class="hidden">
  <div id="state" class="state"><div class="big" id="stateBig">UIT</div><div class="sub" id="stateSub">Niet verbonden</div></div>
  <div id="bWarn" class="banner warn">Er is al een minuut geluid, maar je staat op buffer. Luisteraars horen niets. Tik op Aan.</div>
  <div id="bDevice" class="banner bad"></div>
  <div id="bConn" class="banner bad">Geen verbinding met de Pi. Zit je op het juiste wifi-netwerk?</div>

  <div class="card">
    <div class="meter">
      <b>L</b><div class="bar"><i id="mL"></i></div><span class="db" id="dL">-90 dB</span>
      <b>R</b><div class="bar"><i id="mR"></i></div><span class="db" id="dR">-90 dB</span>
    </div>
  </div>
  <button class="monstrip" id="monStrip" type="button" aria-label="Monitor openen"><span class="dot" id="monDot"></span><span id="monText">Monitor</span><span class="chev">&#8250;</span></button>

  <div class="buttons">
    <button class="btn" id="aBuffer" type="button">Buffer</button>
    <button class="btn" id="aLive" type="button">Aan</button>
    <button class="btn" id="aPrayer" type="button">Bidden</button>
    <button class="btn" id="aOff" type="button">Uit</button>
  </div>
  <div class="status" id="actionStatus"></div>

  <div class="card" style="margin-top:14px">
    <h2>Preekgegevens</h2>
    <div class="row">
      <div><label for="sDatum">Datum</label><input id="sDatum" placeholder="dd-mm-jjjj"></div>
      <div style="flex:0 0 auto; align-self:flex-end"><button class="btn small" id="sFetch" type="button">Ophalen uit agenda</button></div>
    </div>
    <label for="sSerie">Serie <span class="opt">(mag leeg)</span></label>
    <div class="combo"><input id="sSerie" autocomplete="off" placeholder="Bijv. Advent">
      <button class="pickbtn" id="pSerie" type="button" aria-label="Kies een eerdere serie" aria-expanded="false">&#9662;</button></div>
    <div class="picks hidden" id="lSerie"></div>
    <label for="sTitel">Titel van de preek</label>
    <input id="sTitel" autocomplete="off" placeholder="Bijv. Licht in het donker">
    <label for="sSpreker">Spreker</label>
    <div class="combo"><input id="sSpreker" autocomplete="off" placeholder="Naam van de spreker">
      <button class="pickbtn" id="pSpreker" type="button" aria-label="Kies een eerdere spreker" aria-expanded="false">&#9662;</button></div>
    <div class="picks hidden" id="lSpreker"></div>
    <div class="preview"><div class="hint">Zo zien luisteraars het:</div><div id="sPreview"></div></div>
    <button class="btn primary" id="sSend" type="button">Versturen</button>
    <div class="status" id="sStatus"></div>
  </div>

  <div class="card">
    <details><summary>Logboek</summary><div class="log mono" id="log"></div></details>
  </div>
</section>

<!-- ============ instellingen ============ -->
<!-- ============ monitor ============ -->
<section id="monitor" class="hidden">
  <div id="mStatus" class="mstatus">Bezig met meten…</div>

  <div class="card"><h2>Datastroom naar de server</h2>
    <div class="bignum"><span id="mKbps">–</span> <small>kbit/s</small></div>
    <div class="hint" id="mKbpsSub"></div>
    <svg class="chart" id="cKbps" role="img" aria-label="Datastroom, laatste 5 minuten"></svg>
    <div class="legend"><span><i style="background:#EF810B"></i>verzonden</span><span><i style="background:#212121"></i>ingesteld</span></div>
    <div class="tiles" id="tStream"></div>
  </div>

  <div class="card"><h2>Geluid</h2>
    <svg class="chart" id="cLevel" role="img" aria-label="Geluidsniveau, laatste 5 minuten"></svg>
    <div class="legend"><span><i style="background:#212121"></i>links</span><span><i style="background:#EF810B"></i>rechts</span></div>
  </div>

  <div class="card"><h2>Netwerk</h2>
    <svg class="chart" id="cNet" role="img" aria-label="Netwerkverkeer, laatste 5 minuten"></svg>
    <div class="legend"><span><i style="background:#EF810B"></i>uit (kabel/wifi)</span><span><i style="background:#212121"></i>in (kabel/wifi)</span><span><i style="background:#9E9E9E"></i>uit via tunnel</span></div>
    <table class="iftable" id="ifTable"></table>
  </div>

  <div class="card"><h2>Raspberry Pi</h2>
    <div class="tiles" id="tPi"></div>
  </div>
  <div class="hint">De laatste 5 minuten, elke seconde bijgewerkt.</div>
</section>

<section id="settings" class="hidden">
  <div id="setBusy" class="banner warn">Zet de uitzending eerst uit. Opslaan start het programma opnieuw.</div>

  <div class="card" id="qrCard"><h2>Telefoon toevoegen</h2>
    <div class="printonly qrtitle">Uitzending bedienen</div>
    <div class="hint">Laat een andere vrijwilliger deze QR-code scannen met de camera van de telefoon. Die moet op hetzelfde wifi-netwerk zitten en heeft de pincode nodig.</div>
    <div id="qrList" class="qrlist"><div class="hint">QR-code maken…</div></div>
    <div class="hint noprint">Werkt de eerste code niet (sommige Android-telefoons), gebruik dan de code met het IP-adres.</div>
    <button class="btn small noprint" id="qrPrint" type="button">Afdrukken</button>
  </div>

  <div class="card"><h2>Streamserver</h2>
    <label for="cType">Soort</label>
    <select id="cType"><option value="icecast">Icecast</option><option value="shoutcast">Shoutcast</option></select>
    <div class="row">
      <div><label for="cAddr">Adres</label><input id="cAddr" autocomplete="off" placeholder="bijv. 10.8.0.1"></div>
      <div style="flex:0 0 110px"><label for="cPort">Poort</label><input id="cPort" type="number" min="1" max="65535"></div>
    </div>
    <div class="hint">Via de WireGuard-tunnel: het tunneladres van de server (bijv. 10.8.0.1).</div>
    <label for="cMount">Mountpoint</label><input id="cMount" autocomplete="off">
    <label for="cUser">Gebruiker</label><input id="cUser" autocomplete="off">
    <label for="cPwd">Wachtwoord</label><input id="cPwd" type="password" autocomplete="new-password">
    <div class="hint" id="cPwdHint"></div>
    <div class="check" id="cTlsRow"><input type="checkbox" id="cTls"><label for="cTls" style="margin:0;color:inherit">Versleuteld (TLS)</label></div>
  </div>

  <div class="card"><h2>Stream-info</h2>
    <label for="iDesc">Beschrijving</label><input id="iDesc">
    <label for="iGenre">Genre</label><input id="iGenre">
    <label for="iUrl">Website</label><input id="iUrl">
    <div class="check"><input type="checkbox" id="iPub"><label for="iPub" style="margin:0;color:inherit">Openbaar in stationslijsten</label></div>
  </div>

  <div class="card"><h2>Geluid</h2>
    <label for="aDev">Geluidskaart</label><select id="aDev"></select>
    <div class="row">
      <div><label for="aLeft">Kanaal links</label><select id="aLeft"></select></div>
      <div><label for="aRight">Kanaal rechts</label><select id="aRight"></select></div>
    </div>
    <div class="row">
      <div><label for="aCh">Uitzenden in</label><select id="aCh"><option value="2">Stereo</option><option value="1">Mono</option></select></div>
      <div><label for="aRate">Samplerate</label><select id="aRate"></select></div>
    </div>
    <div class="row">
      <div><label for="aCodec">Codec</label><select id="aCodec"></select></div>
      <div><label for="aBitrate">Bitrate (kbit/s)</label><select id="aBitrate"></select></div>
    </div>
  </div>

  <div class="card"><h2>Automatisch</h2>
    <div class="check"><input type="checkbox" id="uStartup"><label for="uStartup" style="margin:0;color:inherit">Verbinden zodra de Pi opstart</label></div>
    <div class="check"><input type="checkbox" id="uSignal"><label for="uSignal" style="margin:0;color:inherit">Starten bij geluid</label></div>
    <div class="row">
      <div><label for="uSigS">Na seconden geluid</label><input id="uSigS" type="number" min="0" step="1"></div>
      <div><label for="uSigL">Geluid vanaf (dB)</label><input id="uSigL" type="number" min="-90" max="-1" step="1"></div>
    </div>
    <div class="check"><input type="checkbox" id="uSilence"><label for="uSilence" style="margin:0;color:inherit">Stoppen bij stilte</label></div>
    <div class="row">
      <div><label for="uSilS">Na seconden stilte</label><input id="uSilS" type="number" min="0" step="1"></div>
      <div><label for="uSilL">Stilte onder (dB)</label><input id="uSilL" type="number" min="-90" max="-1" step="1"></div>
    </div>
    <label for="uMode">Automatisch verbinden in</label>
    <select id="uMode"><option value="live">Aan (live)</option><option value="buffer">Buffer (eerst controleren)</option></select>
    <div class="hint">Buffer: iemand moet daarna op Aan tikken, anders horen luisteraars niets.</div>
    <label for="uReconn">Opnieuw verbinden na storing (seconden)</label><input id="uReconn" type="number" min="1" max="600">
  </div>

  <div class="card"><h2>Agenda</h2>
    <label for="pUrl">Adres van de website</label><input id="pUrl">
    <div class="check"><input type="checkbox" id="pAuto"><label for="pAuto" style="margin:0;color:inherit">Dienst van vandaag ophalen bij het opstarten</label></div>
  </div>

  <button class="btn primary" style="width:100%" id="setSave" type="button">Opslaan en opnieuw starten</button>
  <div class="status" id="setStatus"></div>

  <div class="card" style="margin-top:14px" id="wgCard"><h2>WireGuard-tunnel naar de server</h2>
    <div id="wgNone" class="hint hidden">WireGuard is op dit apparaat niet beschikbaar.</div>
    <div id="wgForm">
      <div><span class="dot" id="wgDot"></span><span id="wgState">Onbekend</span></div>
      <label>Publieke sleutel van deze Pi (geef deze aan de beheerder van de server)</label>
      <div class="key mono" id="wgPub"></div>
      <div class="qrbox">
        <label class="btn" id="wgScanBtn" for="wgScan">QR-code scannen met de camera</label>
        <input type="file" id="wgScan" accept="image/*" capture="environment" class="hidden">
        <input type="file" id="wgPick" accept="image/*" class="hidden">
        <div class="hint">De camera gaat open: richt op de QR-code van de serverbeheerder en maak een foto. De Pi leest de code en vult de velden hieronder in.
          Heb je een schermafbeelding van de code? <label for="wgPick" class="link">Kies een afbeelding</label>.</div>
        <div class="status" id="wgScanStatus"></div>
      </div>
      <div class="check"><input type="checkbox" id="wgOn"><label for="wgOn" style="margin:0;color:inherit">Tunnel gebruiken</label></div>
      <label for="wgAddr">Tunneladres van deze Pi</label><input id="wgAddr" placeholder="10.8.0.2/24" autocomplete="off">
      <label for="wgPeer">Publieke sleutel van de server</label><input id="wgPeer" autocomplete="off">
      <label for="wgEnd">Server (adres:poort)</label><input id="wgEnd" placeholder="vps.voorbeeld.nl:51820" autocomplete="off">
      <label for="wgAllowed">Adressen door de tunnel</label><input id="wgAllowed" placeholder="10.8.0.1/32" autocomplete="off">
      <div class="hint">Alleen het tunneladres van de server, zodat ander verkeer (zoals de agenda) gewoon via internet gaat.</div>
      <label for="wgKeep">Keepalive (seconden)</label><input id="wgKeep" type="number" min="0" max="300">
      <label for="wgPsk">Preshared key (optioneel)</label><input id="wgPsk" type="password" autocomplete="off">
      <div class="hint" id="wgPskHint"></div>
      <div style="height:12px"></div>
      <button class="btn primary small" id="wgSave" type="button">Tunnel opslaan</button>
      <div class="status" id="wgStatus"></div>
    </div>
  </div>

  <div class="card"><h2>Pincode wijzigen</h2>
    <label for="pinOld">Huidige pincode</label><input id="pinOld" type="password" inputmode="numeric" maxlength="8">
    <label for="pinNew">Nieuwe pincode (4 tot 8 cijfers)</label><input id="pinNew" type="password" inputmode="numeric" maxlength="8">
    <div style="height:12px"></div>
    <button class="btn small" id="pinSave" type="button">Pincode wijzigen</button>
    <button class="btn small" id="logout" type="button">Uitloggen</button>
    <div class="status" id="pinStatus"></div>
  </div>
  <div class="hint" id="version"></div>
</section>
</main>

<script>
"use strict";
const $ = id => document.getElementById(id);
let view = "", pollRunning = false, st = null, sermonDirty = false, offArmed = 0, failCount = 0, restarting = false;

async function api(path, body) {
  const opt = body === undefined ? {} : { method: "POST", headers: { "Content-Type": "application/json", "X-GIIJ": "1" }, body: JSON.stringify(body) };
  const r = await fetch(path, Object.assign({ cache: "no-store", credentials: "same-origin" }, opt));
  let j = {};
  try { j = await r.json(); } catch (e) {}
  if (r.status === 401 && path !== "/api/login") { show("login"); throw new Error(j.error || "Log in"); }
  if (!r.ok) throw new Error(j.error || ("Fout " + r.status));
  return j;
}

function show(v) {
  view = v;
  for (const s of ["login", "control", "settings", "monitor"]) $(s).classList.toggle("hidden", s !== v);
  $("btnSettings").classList.toggle("hidden", v !== "control");
  $("btnBack").classList.toggle("hidden", v !== "settings" && v !== "monitor");
  $("hdr").textContent = v === "settings" ? "Instellingen" : v === "monitor" ? "Monitor" : "Uitzending";
  if (v === "monitor") { window.scrollTo(0, 0); loadMonitor(); }
  if (v === "login") initLogin();
  if (v === "settings") loadSettings();
}

// ---------- inloggen ----------
let pinSet = true;
async function initLogin() {
  try { pinSet = (await api("/api/auth")).pin_set; } catch (e) {}
  $("loginTitle").textContent = pinSet ? "Pincode" : "Pincode instellen";
  $("loginText").textContent = pinSet ? "Vul de pincode in om de uitzending te bedienen."
                                      : "Kies een pincode van 4 tot 8 cijfers. Daarmee logt iedereen voortaan in.";
  $("loginBtn").textContent = pinSet ? "Inloggen" : "Pincode opslaan";
  $("pin").value = ""; $("pin").focus();
}
$("loginForm").addEventListener("submit", async ev => {
  ev.preventDefault();
  $("loginStatus").textContent = "";
  try {
    await api(pinSet ? "/api/login" : "/api/pin/setup", { pin: $("pin").value });
    show("control"); startPoll();
  } catch (e) { $("loginStatus").textContent = e.message; $("pin").value = ""; }
});

// ---------- bediening ----------
const STATES = {
  off: ["UIT", "Niet verbonden met de server"],
  connecting: ["VERBINDEN…", "Bezig met verbinden"],
  reconnecting: ["OPNIEUW VERBINDEN…", "Verbinding verbroken, de Pi probeert het opnieuw"],
  standby: ["BUFFER", "Verbonden. Luisteraars horen stilte"],
  live: ["LIVE", "Luisteraars horen het geluid"],
  prayer: ["BIDDEN", "Luisteraars horen even niets"],
};
function clock(s) {
  s = Math.max(0, Math.floor(s)); const h = Math.floor(s / 3600), m = Math.floor(s / 60) % 60, x = s % 60;
  return (h ? h + ":" + String(m).padStart(2, "0") : m) + ":" + String(x).padStart(2, "0");
}
function meter(bar, label, db) {
  const pct = Math.max(0, Math.min(100, (db + 60) / 60 * 100));
  bar.style.width = pct + "%";
  bar.style.setProperty("--w", (pct > 0 ? 100 / pct * 100 : 100) + "%");
  label.textContent = (db <= -90 ? "-∞" : db.toFixed(0)) + " dB";
}
function render() {
  if (!st) return;
  const a = st.air, s = STATES[a] || STATES.off;
  $("state").className = "state " + a;
  $("stateBig").textContent = s[0];
  let sub = s[1];
  if (a === "prayer") sub += " · " + clock(st.prayer_seconds);
  if (st.stream_seconds > 0) sub += " · " + clock(st.stream_seconds);
  if (st.listeners >= 0 && (a === "live" || a === "prayer" || a === "standby")) sub += " · " + st.listeners + " luisteraars";
  $("stateSub").textContent = sub;
  $("bWarn").classList.toggle("on", !!st.warning);
  $("bDevice").classList.toggle("on", !!st.device_missing);
  $("bDevice").textContent = "Geluidskaart niet gevonden: " + st.device + ". Staat het mengpaneel aan en zit de USB-kabel erin? De Pi zoekt elke minuut opnieuw.";
  meter($("mL"), $("dL"), st.left_db); meter($("mR"), $("dR"), st.right_db);
  renderStrip(st.mon);

  const connected = a === "standby" || a === "live" || a === "prayer";
  $("aBuffer").className = "btn" + (a === "standby" ? " selected" : "");
  $("aLive").className = "btn" + (a === "live" ? " selected" : a === "standby" ? " primary" : "");
  $("aPrayer").className = "btn" + (a === "prayer" ? " selected" : "");
  $("aPrayer").textContent = a === "prayer" ? "Bidden stoppen" : "Bidden";
  $("aPrayer").disabled = !(a === "live" || a === "prayer");
  if (Date.now() > offArmed) { $("aOff").className = "btn"; $("aOff").textContent = "Uit"; }
  $("aOff").disabled = a === "off";

  const sm = st.sermon;
  if (!sermonDirty && document.activeElement && !document.activeElement.id.startsWith("s")) {
    $("sDatum").value = sm.datum; $("sSerie").value = sm.serie; $("sTitel").value = sm.titel; $("sSpreker").value = sm.spreker;
  }
  $("sStatus").textContent = sm.status || "";
  $("sFetch").disabled = !!sm.busy;
  fillList($("lSerie"), sm.series, "sSerie", "Nog geen eerdere series."); fillList($("lSpreker"), sm.speakers, "sSpreker", "Nog geen eerdere sprekers.");
  preview();
  const log = $("log"), atEnd = log.scrollTop + log.clientHeight >= log.scrollHeight - 20;
  if (log.textContent !== st.log) { log.textContent = st.log; if (atEnd) log.scrollTop = log.scrollHeight; }
}
function fillList(box, items, inputId, none) {
  const key = JSON.stringify(items || []);
  if (box.dataset.key === key) return;
  box.dataset.key = key; box.textContent = "";
  for (const t of items || []) {
    const b = document.createElement("button"); b.type = "button"; b.textContent = t;
    b.onclick = () => { $(inputId).value = t; sermonDirty = true; togglePick(box.id, false); preview(); };
    box.appendChild(b);
  }
  if (!(items || []).length) { const e = document.createElement("span"); e.className = "empty"; e.textContent = none; box.appendChild(e); }
}
function togglePick(id, open) {
  const box = $(id), btn = $(id === "lSerie" ? "pSerie" : "pSpreker");
  if (open === undefined) open = box.classList.contains("hidden");
  box.classList.toggle("hidden", !open); btn.setAttribute("aria-expanded", open ? "true" : "false");
}
function preview() {
  const d = $("sDatum").value.trim().match(/^(\d{2})-(\d{2})-(\d{4})$/);
  const t = $("sTitel").value.trim(), p = $("sPreview");
  if (!t) { p.className = "empty"; p.textContent = "Vul eerst de titel in."; return; }
  p.className = "";
  p.textContent = [t, $("sSpreker").value.trim(), $("sSerie").value.trim(), d ? d[3] + "-" + d[2] + "-" + d[1] : ""].join(" | ");
}
function startPoll() { if (!pollRunning) { pollRunning = true; poll(); } }
async function poll() {
  if (view !== "control" && view !== "settings" && view !== "monitor") { pollRunning = false; return; }
  if (view === "monitor") { await loadMonitor(); setTimeout(poll, document.hidden ? 3000 : 1000); return; }
  try {
    st = await api("/api/state");
    failCount = 0; $("bConn").classList.remove("on");
    if (restarting) { restarting = false; show("control"); }
    render();
  } catch (e) {
    if (view === "login") return;
    if (++failCount > 3 && !restarting) $("bConn").classList.add("on");
  }
  setTimeout(poll, document.hidden ? 3000 : 500);
}
async function act(name) {
  $("actionStatus").textContent = "";
  try { await api("/api/action", { name }); } catch (e) { $("actionStatus").textContent = e.message; }
}
$("aBuffer").onclick = () => act("standby");
$("aLive").onclick = () => act("live");
$("aPrayer").onclick = () => act(st && st.air === "prayer" ? "prayer_off" : "prayer_on");
$("aOff").onclick = () => {
  if (Date.now() < offArmed) { offArmed = 0; act("off"); return; }
  offArmed = Date.now() + 4000;
  $("aOff").className = "btn danger"; $("aOff").textContent = "Tik nog eens: stoppen";
  setTimeout(render, 4100);
};
for (const id of ["sDatum", "sSerie", "sTitel", "sSpreker"]) $(id).addEventListener("input", () => { sermonDirty = true; preview(); });
$("pSerie").onclick = () => { togglePick("lSpreker", false); togglePick("lSerie"); };
$("pSpreker").onclick = () => { togglePick("lSerie", false); togglePick("lSpreker"); };
$("sSend").onclick = async () => {
  try {
    await api("/api/sermon", { datum: $("sDatum").value, serie: $("sSerie").value, titel: $("sTitel").value, spreker: $("sSpreker").value });
    sermonDirty = false; document.activeElement.blur();
  } catch (e) { $("sStatus").textContent = e.message; }
};
$("sFetch").onclick = async () => {
  try { await api("/api/sermon/fetch", { datum: $("sDatum").value }); sermonDirty = false; document.activeElement.blur(); }
  catch (e) { $("sStatus").textContent = e.message; }
};

// ---------- instellingen ----------
let cfg = null;
function opts(sel, list, value, label) {
  sel.textContent = "";
  for (const v of list) { const o = document.createElement("option"); o.value = v; o.textContent = label ? label(v) : v; sel.appendChild(o); }
  sel.value = String(value);
}
function deviceChanged(keep) {
  const d = (cfg.audio.devices.find(x => x.name === $("aDev").value)) || { channels: 2, samplerates: [44100, 48000] };
  const ch = Array.from({ length: Math.max(1, d.channels) }, (_, i) => i + 1);
  opts($("aLeft"), ch, keep ? cfg.audio.left_ch : 1, v => "Kanaal " + v);
  opts($("aRight"), ch, keep ? cfg.audio.right_ch : Math.min(2, d.channels), v => "Kanaal " + v);
  opts($("aRate"), d.samplerates.length ? d.samplerates : [44100, 48000], keep ? cfg.audio.samplerate : (d.samplerates.includes(48000) ? 48000 : d.samplerates[0]), v => v + " Hz");
}
async function loadQr() {
  const box = $("qrList");
  let q;
  try { q = await api("/api/qr"); } catch (e) { box.textContent = e.message; return; }
  box.textContent = "";
  for (const a of q.addresses) {
    const d = document.createElement("div"); d.className = "qritem";
    if (a.svg) {
      // Als afbeelding: een SVG in een <img> kan geen code uitvoeren
      const img = document.createElement("img"); img.alt = "QR-code voor " + a.url;
      img.src = "data:image/svg+xml;charset=utf-8," + encodeURIComponent(a.svg);
      d.appendChild(img);
    }
    const b = document.createElement("b"); b.textContent = a.label;
    const sp = document.createElement("span"); sp.textContent = a.url;
    d.appendChild(b); d.appendChild(sp); box.appendChild(d);
  }
  if (!q.addresses.length) box.textContent = "Geen netwerkadres gevonden.";
  else if (!q.addresses.some(a => a.svg)) box.appendChild(Object.assign(document.createElement("div"), { className: "hint", textContent: "QR-codes maken lukt niet (installeer qrencode op de Pi). Typ het adres hierboven over." }));
}
$("qrPrint").onclick = () => window.print();
async function loadSettings() {
  loadQr();
  $("setStatus").textContent = "";
  try { cfg = await api("/api/settings"); } catch (e) { $("setStatus").textContent = e.message; return; }
  const c = cfg;
  $("setBusy").classList.toggle("on", c.connected); $("setSave").disabled = c.connected;
  $("cType").value = c.server.type; $("cAddr").value = c.server.address; $("cPort").value = c.server.port;
  $("cMount").value = c.server.mount; $("cUser").value = c.server.user; $("cPwd").value = "";
  $("cPwdHint").textContent = c.server.has_password ? "Er is een wachtwoord ingesteld. Laat leeg om het te houden." : "Nog geen wachtwoord ingesteld.";
  $("cTls").checked = c.server.tls; $("cTlsRow").classList.toggle("hidden", !c.server.tls_available);
  $("iDesc").value = c.info.description; $("iGenre").value = c.info.genre; $("iUrl").value = c.info.url; $("iPub").checked = c.info.public;
  const names = c.audio.devices.map(d => d.name);
  if (!names.includes(c.audio.device)) names.unshift(c.audio.device);
  opts($("aDev"), names, c.audio.device, n => { const d = c.audio.devices.find(x => x.name === n); return d ? n + " (" + d.channels + " kanalen)" : n + " (niet gevonden)"; });
  deviceChanged(true);
  $("aCh").value = c.audio.channels;
  opts($("aCodec"), c.stream.codecs, c.stream.codec, v => v.toUpperCase());
  opts($("aBitrate"), c.stream.bitrates, c.stream.bitrate);
  $("uStartup").checked = c.auto.connect_at_startup; $("uSignal").checked = c.auto.signal_detection;
  $("uSigS").value = c.auto.signal_seconds; $("uSigL").value = -c.auto.signal_level;
  $("uSilence").checked = c.auto.silence_detection; $("uSilS").value = c.auto.silence_seconds; $("uSilL").value = -c.auto.silence_level;
  $("uMode").value = c.auto.autostart; $("uReconn").value = c.auto.reconnect_delay;
  $("pUrl").value = c.preek.base_url; $("pAuto").checked = c.preek.auto_agenda;
  $("version").textContent = "Versie " + c.version;
  loadWg();
}
$("aDev").onchange = () => deviceChanged(false);
$("setSave").onclick = async () => {
  const n = id => Number($(id).value);
  const body = {
    server: { type: $("cType").value, address: $("cAddr").value.trim(), port: n("cPort"), mount: $("cMount").value.trim(),
              user: $("cUser").value.trim(), password: $("cPwd").value, tls: $("cTls").checked },
    info: { description: $("iDesc").value, genre: $("iGenre").value, url: $("iUrl").value, public: $("iPub").checked },
    audio: { device: $("aDev").value, left_ch: n("aLeft"), right_ch: n("aRight"), channels: n("aCh"), samplerate: n("aRate") },
    stream: { codec: $("aCodec").value, bitrate: n("aBitrate") },
    auto: { connect_at_startup: $("uStartup").checked, signal_detection: $("uSignal").checked, signal_seconds: n("uSigS"),
            signal_level: -n("uSigL"), silence_detection: $("uSilence").checked, silence_seconds: n("uSilS"),
            silence_level: -n("uSilL"), reconnect_delay: n("uReconn"), autostart: $("uMode").value },
    preek: { base_url: $("pUrl").value.trim(), auto_agenda: $("pAuto").checked },
  };
  try {
    await api("/api/settings", body);
    $("setStatus").textContent = "Opgeslagen. Het programma start opnieuw…";
    restarting = true; $("cPwd").value = "";
  } catch (e) { $("setStatus").textContent = e.message; }
};

async function loadWg() {
  let w;
  try { w = await api("/api/wg"); } catch (e) { $("wgStatus").textContent = e.message; return; }
  $("wgNone").classList.toggle("hidden", w.available); $("wgForm").classList.toggle("hidden", !w.available);
  if (!w.available) return;
  $("wgPub").textContent = w.public_key || "(nog niet gemaakt)";
  $("wgOn").checked = w.enabled; $("wgAddr").value = w.address; $("wgPeer").value = w.peer_public_key;
  $("wgEnd").value = w.endpoint; $("wgAllowed").value = w.allowed_ips; $("wgKeep").value = w.keepalive || 25; $("wgPsk").value = "";
  $("wgPskHint").textContent = w.has_psk ? "Er is een preshared key ingesteld. Laat leeg om hem te houden, of typ - om hem te wissen." : "";
  const fresh = w.handshake_age >= 0 && w.handshake_age < 180;
  $("wgDot").className = "dot" + (fresh ? " on" : "");
  $("wgState").textContent = !w.enabled ? "Tunnel staat uit" : !w.active ? "Tunnel is niet actief"
    : fresh ? "Tunnel werkt (laatste contact " + w.handshake_age + " s geleden)" : "Tunnel actief, maar geen contact met de server";
}
let qrPending = false;
// Foto verkleinen (QR-code blijft leesbaar) zodat hij snel naar de Pi gaat.
function shrinkPhoto(file) {
  return new Promise((ok, fail) => {
    const img = new Image(), url = URL.createObjectURL(file);
    img.onload = () => {
      const k = Math.min(1, 1600 / Math.max(img.naturalWidth, img.naturalHeight));
      const c = document.createElement("canvas");
      c.width = Math.round(img.naturalWidth * k); c.height = Math.round(img.naturalHeight * k);
      c.getContext("2d").drawImage(img, 0, 0, c.width, c.height);
      URL.revokeObjectURL(url); ok(c.toDataURL("image/jpeg", 0.92));
    };
    img.onerror = () => { URL.revokeObjectURL(url); fail(new Error("Deze foto kan de telefoon niet openen. Probeer een gewone foto of schermafbeelding.")); };
    img.src = url;
  });
}
async function scanPhoto(input) {
  const f = input.files[0], out = $("wgScanStatus");
  input.value = "";
  if (!f) return;
  out.className = "status"; out.textContent = "QR-code lezen…";
  try {
    const q = await api("/api/wg/qr", { image: await shrinkPhoto(f) });
    if (q.address) $("wgAddr").value = q.address;
    if (q.peer_public_key) $("wgPeer").value = q.peer_public_key;
    if (q.endpoint) $("wgEnd").value = q.endpoint;
    if (q.allowed_ips) $("wgAllowed").value = q.allowed_ips;
    if (q.keepalive) $("wgKeep").value = q.keepalive;
    $("wgOn").checked = true; qrPending = true;
    out.className = "status ok";
    out.textContent = "Ingevuld uit de QR-code. Controleer de velden en tik op Tunnel opslaan."
      + (q.has_private_key ? " De Pi neemt ook de geheime sleutel uit de QR-code over; de publieke sleutel hierboven verandert dan." : "")
      + (q.has_psk ? " De preshared key komt ook uit de QR-code." : "");
    $("wgSave").scrollIntoView({ block: "center", behavior: "smooth" });
  } catch (e) { out.className = "status"; out.textContent = e.message; }
}
$("wgScan").onchange = () => scanPhoto($("wgScan"));
$("wgPick").onchange = () => scanPhoto($("wgPick"));
$("wgSave").onclick = async () => {
  $("wgStatus").textContent = "Bezig…";
  try {
    await api("/api/wg", { enabled: $("wgOn").checked, address: $("wgAddr").value.trim(), peer_public_key: $("wgPeer").value.trim(),
                           endpoint: $("wgEnd").value.trim(), allowed_ips: $("wgAllowed").value.trim(),
                           keepalive: Number($("wgKeep").value || 25), psk: $("wgPsk").value.trim(), use_qr: qrPending });
    qrPending = false; $("wgScanStatus").textContent = "";
    $("wgStatus").textContent = "Opgeslagen.";
    setTimeout(loadWg, 3000);
  } catch (e) { $("wgStatus").textContent = e.message; }
  loadWg();
};

$("pinSave").onclick = async () => {
  try { await api("/api/pin/change", { old: $("pinOld").value, new: $("pinNew").value }); $("pinStatus").textContent = "Pincode gewijzigd. Op andere telefoons opnieuw inloggen."; }
  catch (e) { $("pinStatus").textContent = e.message; }
  $("pinOld").value = ""; $("pinNew").value = "";
};
$("logout").onclick = async () => { try { await api("/api/logout", {}); } catch (e) {} show("login"); };
// ---------- monitor ----------
const LV = ["", "warn", "bad"];
function fmtDur(s) {
  s = Math.max(0, Math.round(s || 0));
  const d = Math.floor(s / 86400), h = Math.floor(s % 86400 / 3600), m = Math.floor(s % 3600 / 60);
  if (d) return d + " d " + h + " u";
  if (h) return h + " u " + String(m).padStart(2, "0") + " min";
  if (m) return m + " min " + String(s % 60).padStart(2, "0") + " s";
  return s + " s";
}
const fmt = (v, unit, dash) => v === null || v === undefined ? (dash || "–") : v + (unit ? " " + unit : "");
function fmtRate(k) { return k === null || k === undefined ? "–" : k >= 1000 ? (k / 1000).toFixed(1) + " Mbit/s" : Math.round(k) + " kbit/s"; }
function renderStrip(m) {
  const el = $("monStrip");
  if (!m) { el.classList.add("hidden"); return; }
  el.classList.remove("hidden");
  $("monDot").className = "dot " + (m.level ? LV[m.level] : "on");
  const parts = [fmt(m.kbps, "kbit/s")];
  if (m.temp_c !== null) parts.push("Pi " + m.temp_c + " °C");
  if (m.ping_ms !== null) parts.push("ping " + m.ping_ms + " ms");
  $("monText").textContent = m.warnings && m.warnings.length ? m.warnings[0] : "Monitor · " + parts.join(" · ");
}
function tiles(box, list) {
  box.textContent = "";
  for (const [label, value, level] of list) {
    const d = document.createElement("div"); d.className = "tile" + (level ? " " + LV[level] : "");
    const b = document.createElement("b"); b.textContent = value;
    const sp = document.createElement("span"); sp.textContent = label;
    d.appendChild(b); d.appendChild(sp); box.appendChild(d);
  }
}
const SVGNS = "http://www.w3.org/2000/svg";
function svgEl(tag, attrs, parent) {
  const e = document.createElementNS(SVGNS, tag);
  for (const k in attrs) e.setAttribute(k, attrs[k]);
  if (parent) parent.appendChild(e);
  return e;
}
// Lijngrafiek van de laatste 5 minuten. series: [{v:[...], color, dash}]
function chart(svg, t, series, o) {
  const W = svg.clientWidth || 300, H = svg.clientHeight || 130, L = 40, R = 6, T = 8, B = 18;
  svg.setAttribute("viewBox", "0 0 " + W + " " + H);
  svg.textContent = "";
  let lo = o.min, hi = o.max;
  if (hi === undefined) {
    hi = 0;
    for (const s of series) for (const v of s.v) if (v !== null && v > hi) hi = v;
    if (o.floor) hi = Math.max(hi, o.floor);
    const step = Math.pow(10, Math.floor(Math.log10(hi || 1)));
    hi = Math.ceil((hi * 1.1) / step) * step || 1;
  }
  const n = 300, now = t.length ? t[t.length - 1] : 0;
  const X = ti => L + (W - L - R) * (1 - (now - ti) / n);
  const Y = v => T + (H - T - B) * (1 - (Math.min(hi, Math.max(lo, v)) - lo) / (hi - lo));
  for (const v of [lo, (lo + hi) / 2, hi]) {
    svgEl("line", { x1: L, x2: W - R, y1: Y(v), y2: Y(v), stroke: "#E0E0E0" }, svg);
    const tx = svgEl("text", { x: L - 4, y: Y(v) + 4, "text-anchor": "end" }, svg);
    tx.textContent = o.label ? o.label(v) : Math.round(v);
  }
  const t0 = svgEl("text", { x: L, y: H - 4 }, svg); t0.textContent = "−5 min";
  const t1 = svgEl("text", { x: W - R, y: H - 4, "text-anchor": "end" }, svg); t1.textContent = "nu";
  for (const s of series) {
    let d = "", pen = false;
    s.v.forEach((v, i) => {
      if (v === null || now - t[i] > n) { pen = false; return; }
      d += (pen ? "L" : "M") + X(t[i]).toFixed(1) + " " + Y(v).toFixed(1);
      pen = true;
    });
    if (s.flat !== undefined && t.length) d = "M" + L + " " + Y(s.flat) + "L" + (W - R) + " " + Y(s.flat);
    if (d) svgEl("path", { d, fill: "none", stroke: s.color, "stroke-width": s.width || 2, "stroke-dasharray": s.dash || "", "stroke-linejoin": "round" }, svg);
  }
}
let monBusy = false;
async function loadMonitor() {
  if (monBusy) return;
  monBusy = true;
  let m;
  try { m = await api("/api/monitor"); } catch (e) { monBusy = false; return; }
  monBusy = false;
  const ms = $("mStatus");
  ms.className = "mstatus " + LV[m.level];
  ms.textContent = "";
  if (!m.warnings.length) ms.textContent = m.stream.connected ? "Alles in orde" : "Niet verbonden met de server";
  else {
    ms.appendChild(document.createTextNode(m.level === 2 ? "Probleem" : "Let op"));
    const ul = document.createElement("ul");
    for (const w of m.warnings) { const li = document.createElement("li"); li.textContent = w; ul.appendChild(li); }
    ms.appendChild(ul);
  }
  const s = m.stream, h = m.history;
  $("mKbps").textContent = s.connected ? fmt(s.kbps_5s) : "0";
  $("mKbpsSub").textContent = (s.connected ? "Ingesteld: " + s.target_kbps + " kbit/s " + String(s.codec).toUpperCase() + " · gemiddeld laatste minuut: " + fmt(s.kbps_60s, "kbit/s")
    : "Niet verbonden") + (s.server ? " · server " + s.server + ":" + s.port : "");
  chart($("cKbps"), h.t, [{ v: h.kbps, color: "#EF810B" }, { v: [], flat: s.target_kbps, color: "#212121", dash: "4 4", width: 1.5 }],
        { min: 0, floor: s.target_kbps });
  const pingLv = s.ping_ms === null ? 0 : s.ping_ms > 250 ? 1 : 0;
  tiles($("tStream"), [
    ["Verbonden sinds", s.connected ? fmtDur(s.connected_seconds) : "niet verbonden", s.connected ? 0 : 1],
    ["Totaal verzonden", fmt(s.sent_mb, "MB")],
    ["Weggevallen", s.drops + "×" + (s.last_drop_ago >= 0 ? " (" + fmtDur(s.last_drop_ago) + " geleden)" : ""), s.drops && s.last_drop_ago < 600 ? 1 : 0],
    ["Verzendbuffer", fmt(s.buffer_pct, "%"), s.buffer_pct > 50 ? 1 : 0],
    ["Ping naar server", s.ping_ms === null ? "–" : s.ping_ms + " ms", pingLv],
    ["Verbindingen sinds start", String(s.connects)],
  ]);
  chart($("cLevel"), h.t, [{ v: h.l, color: "#212121", width: 1.5 }, { v: h.r, color: "#EF810B", width: 1.5 }],
        { min: -60, max: 0, label: v => Math.round(v) + "" });
  chart($("cNet"), h.t, [{ v: h.lan_tx, color: "#EF810B" }, { v: h.lan_rx, color: "#212121", width: 1.5 }, { v: h.wg_tx, color: "#9E9E9E", dash: "5 3" }],
        { min: 0, floor: 200, label: v => v >= 1000 ? (v / 1000).toFixed(1) + "M" : Math.round(v) + "" });
  const tb = $("ifTable"); tb.textContent = "";
  if (m.interfaces.length) {
    const hr = tb.insertRow();
    for (const c of ["Aansluiting", "In", "Uit"]) { const th = document.createElement("th"); th.textContent = c; hr.appendChild(th); }
    for (const i of m.interfaces) {
      const r = tb.insertRow();
      r.insertCell().textContent = i.kind + " (" + i.name + ")";
      r.insertCell().textContent = fmtRate(i.rx_kbps);
      r.insertCell().textContent = fmtRate(i.tx_kbps);
    }
  }
  const p = m.pi;
  const tempLv = p.temp_c === null ? 0 : p.temp_c >= 80 ? 2 : p.temp_c >= 70 ? 1 : 0;
  const pw = !p.power_known ? ["Voeding", "onbekend"] : p.power_flags.length ? ["Voeding", p.power_flags.join(", "), p.power_flags.some(f => f.includes("nu")) ? 2 : 1] : ["Voeding", "in orde"];
  tiles($("tPi"), [
    ["Temperatuur", fmt(p.temp_c, "°C"), tempLv],
    ["Belasting (" + p.cpus + " kernen)", fmt(p.load1), p.load1 !== null && p.load1 > p.cpus ? 1 : 0],
    ["Geheugen in gebruik", fmt(p.mem_used_pct, "%")],
    ["Vrij op de SD-kaart", p.disk_free_mb === null ? "–" : p.disk_free_mb >= 1024 ? (p.disk_free_mb / 1024).toFixed(1) + " GB" : p.disk_free_mb + " MB", p.disk_free_mb !== null && p.disk_free_mb < 500 ? 1 : 0],
    pw,
    ["Pi aan / BUTT aan", (p.uptime_s === null ? "–" : fmtDur(p.uptime_s)) + " / " + fmtDur(p.butt_uptime_s)],
  ]);
}
$("monStrip").onclick = () => show("monitor");
$("btnSettings").onclick = () => show("settings");
$("btnBack").onclick = () => show("control");

(async () => {
  try { await api("/api/state"); show("control"); startPoll(); } catch (e) { if (view !== "login") show("login"); }
})();
</script>
</body>
</html>
)GIIJ";

} // namespace preek

#endif
