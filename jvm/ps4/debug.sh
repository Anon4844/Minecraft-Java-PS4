#!/usr/bin/env bash
# Pose la version Debug (moteurs construits sans PUBLIC=1, avec l'accès SSH) à côté de la version normale, dans
# /data/mcps4/debug. Le launcher montre alors le réglage « Version Debug » dans ses paramètres.
# Usage : HOTE=adresse debug.sh [demarrer]      « demarrer » : elle sera lancée au prochain démarrage de l'application
# Sans SSH sur la console : copier build/debug/ dans /data/mcps4/ par FTP.
set -eu; cd "$(dirname "$0")/.."; D=build/debug; rm -rf "$D"; mkdir -p "$D"
s() { [ -f "$1" ] || { echo "absent : $1" >&2; exit 1; }; tools/llvm/bin/llvm-strip --strip-all -o "$D/$2" "$1"; }
s "build/ps4_hotspot${SUFFIXE:-_j}/nouveau.elf" nouveau.elf
for v in 17 21 25; do s "build/ps4_hotspot$v${SUFFIXE:-}/nouveau.elf" java$v.elf; s "build/ps4_hotspot$v${SUFFIXE:-}/nouveau_mesa.elf" java${v}m.elf; done
grep -aqF "Atelier pret : " "$D/nouveau.elf" || { echo "ce programme n'a pas l'accès SSH" >&2; exit 1; }
[ -n "${HOTE:-}" ] || { echo "OK : $D (HOTE absent, rien n'est envoyé)"; exit 0; }
bash ps4/atelier.sh envoyer "$D" /data/mcps4
if [ "${1:-}" = demarrer ]; then T="$(mktemp -d)"; : > "$T/debug.actif"; bash ps4/atelier.sh envoyer "$T/debug.actif" /data/mcps4; rm -r "$T"; fi
bash ps4/atelier.sh ls /data/mcps4/debug
