#!/bin/bash
# GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
#
# Voor de beheerder van de streamserver (Azure-VPS met Ubuntu/Debian). Zet WireGuard op, voegt de
# Raspberry Pi toe als peer en toont een QR-code die je met de webapp van de Pi scant
# (Instellingen -> WireGuard-tunnel -> QR-code van de server scannen).
#
#   sudo bash vps-wireguard.sh --endpoint <publiek-adres-van-de-vps> [--pi-key <sleutel>] [--pi-ip 10.8.0.2]
#
#   --endpoint  publiek IP-adres of DNS-naam van de VPS (zoals de Pi hem bereikt), eventueel met :poort
#   --pi-key    publieke sleutel van de Pi (staat in de webapp). Aanrader: de geheime sleutel blijft
#               dan op de Pi en staat niet in de QR-code.
#               Zonder --pi-key maakt dit script een sleutelpaar voor de Pi; die geheime sleutel staat
#               dan in de QR-code. Laat die code aan niemand anders zien en sluit daarna het venster.
#   --pi-ip     tunneladres van de Pi (standaard 10.8.0.2)
#
# Daarna in Azure (netwerkbeveiligingsgroep van de VPS): inkomend UDP 51820 toestaan.
# In de webapp bij Streamserver: adres 10.8.0.1 en de poort van Icecast.
# Opnieuw draaien vervangt de peer met hetzelfde tunneladres.
set -euo pipefail
IF=wg0; PORT=51820; NET=10.8.0; CONF=/etc/wireguard/$IF.conf
ENDPOINT="" PI_KEY="" PI_IP="$NET.2"
while [ $# -gt 0 ]; do
    case "$1" in
    --endpoint) ENDPOINT="$2"; shift 2 ;;
    --pi-key) PI_KEY="$2"; shift 2 ;;
    --pi-ip) PI_IP="$2"; shift 2 ;;
    *) echo "Onbekende optie: $1" >&2; exit 2 ;;
    esac
done
B64='^[A-Za-z0-9+/]{42}[AEIMQUYcgkosw480]=$'
[ "$(id -u)" = 0 ] || { echo "Start met sudo." >&2; exit 1; }
[ -n "$ENDPOINT" ] || { echo "Geef met --endpoint het publieke adres van deze VPS." >&2; exit 1; }
[[ "$ENDPOINT" == *:* ]] || ENDPOINT="$ENDPOINT:$PORT"
[[ "$ENDPOINT" =~ ^[A-Za-z0-9.-]{1,253}:[0-9]{1,5}$ ]] || { echo "--endpoint klopt niet (bijv. stream.voorbeeld.nl)." >&2; exit 1; }
[ -z "$PI_KEY" ] || [[ "$PI_KEY" =~ $B64 ]] || { echo "--pi-key is geen geldige WireGuard-sleutel." >&2; exit 1; }
[[ "$PI_IP" =~ ^${NET//./\\.}\.([2-9]|[1-9][0-9]|1[0-9][0-9]|2[0-4][0-9]|25[0-4])$ ]] || { echo "--pi-ip moet in $NET.2 - $NET.254 liggen." >&2; exit 1; }

need=""
command -v wg >/dev/null || need="$need wireguard-tools"
command -v qrencode >/dev/null || need="$need qrencode"
[ -z "$need" ] || { apt-get update -q && apt-get install -y -q $need; }

umask 077
if [ ! -f "$CONF" ]; then
    printf '[Interface]\nAddress = %s.1/24\nListenPort = %s\nPrivateKey = %s\n' "$NET" "$PORT" "$(wg genkey)" > "$CONF"
    systemctl enable --now "wg-quick@$IF"
fi

PI_PRIV=""
if [ -z "$PI_KEY" ]; then
    PI_PRIV=$(wg genkey); PI_KEY=$(printf '%s' "$PI_PRIV" | wg pubkey)
fi
# Oude peer met hetzelfde tunneladres weghalen
for k in $(wg show "$IF" allowed-ips | awk -v ip="$PI_IP/32" '$2==ip {print $1}'); do wg set "$IF" peer "$k" remove; done
wg set "$IF" peer "$PI_KEY" allowed-ips "$PI_IP/32"
wg-quick save "$IF"

CLIENT="[Interface]
Address = $PI_IP/24"
[ -n "$PI_PRIV" ] && CLIENT="$CLIENT
PrivateKey = $PI_PRIV"
CLIENT="$CLIENT

[Peer]
PublicKey = $(wg show "$IF" public-key)
Endpoint = $ENDPOINT
AllowedIPs = $NET.1/32
PersistentKeepalive = 25"

echo
echo "Scan deze QR-code in de webapp van de Pi (Instellingen -> WireGuard-tunnel):"
echo
printf '%s\n' "$CLIENT" | qrencode -t ansiutf8
echo
if [ -n "$PI_PRIV" ]; then
    echo "Let op: deze code bevat de geheime sleutel van de Pi. Sluit dit venster na het scannen."
else
    printf '%s\n' "$CLIENT"
fi
echo
echo "Vergeet niet in Azure inkomend UDP ${ENDPOINT##*:} toe te staan."
echo "Icecast moet luisteren op $NET.1 (of 0.0.0.0) zodat de Pi via de tunnel kan verbinden."
