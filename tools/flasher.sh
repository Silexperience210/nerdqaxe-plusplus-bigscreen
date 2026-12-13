#!/usr/bin/env bash
# Flashe le firmware Big Screen sur un NerdQAxe++ (ESP32-S3, écran 480x320).
#
# La zone nvs (0x9000) n'est volontairement pas écrite : le wifi, la pool et l'adresse de
# paiement sont conservés, il n'y a rien à reconfigurer après le flash.
set -euo pipefail

ICI="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
FIRMWARE="$ICI/../firmware"
BAUD=460800

# esptool : on accepte les deux noms, et on prévient s'il manque
if command -v esptool.py >/dev/null 2>&1; then
    ESPTOOL=esptool.py
elif command -v esptool >/dev/null 2>&1; then
    ESPTOOL=esptool
else
    echo "esptool introuvable. Installez-le avec :  pip install esptool"
    exit 1
fi

FICHIERS=(
    "$FIRMWARE/depart-0x0-bootloader.bin"
    "$FIRMWARE/depart-0x8000-partitions.bin"
    "$FIRMWARE/depart-0x10000-application.bin"
    "$FIRMWARE/depart-0x610000-interface-web.bin"
    "$FIRMWARE/depart-0x1510000-ota.bin"
)
for f in "${FICHIERS[@]}"; do
    [ -f "$f" ] || { echo "fichier manquant : $f"; exit 1; }
done

# --- choix du port
PORTS=()
while IFS= read -r p; do PORTS+=("$p"); done < <(ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null || true)

if [ "${#PORTS[@]}" -eq 0 ]; then
    cat <<'FIN'
Aucun port série trouvé.

  - Branchez le NerdQAxe++ en USB-C.
  - Si rien n'apparaît : maintenez le bouton BOOT au moment de brancher.
  - Sous Linux, votre utilisateur doit être dans le groupe dialout :
        sudo usermod -aG dialout $USER      (puis déconnexion / reconnexion)
FIN
    exit 1
fi

PORT="${PORT:-}"
if [ -z "$PORT" ]; then
    if [ "${#PORTS[@]}" -eq 1 ]; then
        PORT="${PORTS[0]}"
    else
        echo "Plusieurs ports présents :"
        for i in "${!PORTS[@]}"; do echo "  $((i+1)). ${PORTS[$i]}"; done
        read -rp "Numéro du port du NerdQAxe++ : " choix
        PORT="${PORTS[$((choix-1))]}"
    fi
fi

echo "Port : $PORT"
echo
echo "--- identification de la puce ---"
IDENT=$("$ESPTOOL" --chip esp32s3 --port "$PORT" chip-id 2>&1 || true)
echo "$IDENT" | grep -iE "chip type|MAC|Chip is" || echo "$IDENT" | tail -3

if ! echo "$IDENT" | grep -qi "esp32-s3"; then
    echo
    echo "ATTENTION : ce port ne semble pas être un ESP32-S3."
    echo "Le NerdQAxe++ en utilise un ; une autre carte (CH340, etc.) peut occuper ce port."
    read -rp "Continuer quand même ? [o/N] " reponse
    case "$reponse" in [oOyY]*) ;; *) echo "annulé"; exit 1 ;; esac
fi

echo
echo "--- écriture ---"
echo "La configuration (wifi, pool, adresse) est préservée : la zone nvs n'est pas touchée."
echo
"$ESPTOOL" --chip esp32s3 --baud "$BAUD" --port "$PORT" \
    write-flash \
    0x0       "$FIRMWARE/depart-0x0-bootloader.bin" \
    0x8000    "$FIRMWARE/depart-0x8000-partitions.bin" \
    0x10000   "$FIRMWARE/depart-0x10000-application.bin" \
    0x610000  "$FIRMWARE/depart-0x610000-interface-web.bin" \
    0x1510000 "$FIRMWARE/depart-0x1510000-ota.bin"

echo
echo "Flash terminé. Le mineur redémarre : l'écran doit afficher le logo des Chauffagistes"
echo "avec le ventilateur qui tourne."
