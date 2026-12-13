#!/bin/bash
# GIIJ: nieuw bestand (Geloof in IJsselstein) - zie CHANGES-GIIJ.md
#
# Voor de beheerder van de streamserver (Azure-VPS met Ubuntu/Debian). Zet WireGuard op en voegt
# de Raspberry Pi toe als peer. Draai op de VPS:
#   sudo bash vps-wireguard.sh <publieke-sleutel-van-de-pi> [tunneladres-pi, standaard 10.8.0.2]
# Daarna:
#   - In Azure (netwerkbeveiligingsgroep van de VPS): inkomend UDP 51820 toestaan.
#   - In de webapp van de Pi, bij WireGuard: de publieke sleutel van de server (staat hieronder),
#     server <publiek-adres-van-de-vps>:51820, tunneladres 10.8.0.2/24, adressen door de tunnel
#     10.8.0.1/32.
#   - In de webapp bij Streamserver: adres 10.8.0.1 en de poort van Icecast.
# Opnieuw draaien met een andere sleutel vervangt de peer met hetzelfde tunneladres.
set -euo pipefail
PI_KEY="${1:-}"; PI_IP="${2:-10.8.0.2}"
IF=wg0; PORT=51820; NET=10.8.0; CONF=/etc/wireguard/$IF.conf
[ "$(id -u)" = 0 ] || { echo "Start met sudo." >&2; exit 1; }
[[ "$PI_KEY" =~ ^[A-Za-z0-9+/]{42}[AEIMQUYcgkosw480]=$ ]] || { echo "Geef de publieke sleutel van de Pi (uit de webapp)." >&2; exit 1; }
[[ "$PI_IP" =~ ^$NET\.[0-9]{1,3}$ ]] || { echo "Tunneladres moet in $NET.0/24 liggen." >&2; exit 1; }

command -v wg >/dev/null || { apt-get update -q && apt-get install -y -q wireguard-tools; }
umask 077
if [ ! -f "$CONF" ]; then
    KEY=$(wg genkey)
    printf '[Interface]\nAddress = %s.1/24\nListenPort = %s\nPrivateKey = %s\n' "$NET" "$PORT" "$KEY" > "$CONF"
    systemctl enable --now "wg-quick@$IF"
fi
# Oude peer met hetzelfde tunneladres weghalen
for k in $(wg show "$IF" allowed-ips | awk -v ip="$PI_IP/32" '$2==ip {print $1}'); do wg set "$IF" peer "$k" remove; done
wg set "$IF" peer "$PI_KEY" allowed-ips "$PI_IP/32"
wg-quick save "$IF"

echo
echo "Klaar. Publieke sleutel van deze server (voor de webapp van de Pi):"
wg show "$IF" public-key
echo "Vergeet niet in Azure inkomend UDP $PORT toe te staan."
echo "Icecast moet luisteren op $NET.1 (of 0.0.0.0) zodat de Pi via de tunnel kan verbinden."
