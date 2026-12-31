#!/usr/bin/env bash
# Rapporte de la console HOTE le monde créé par un essai sans mods, pour y jouer les modpacks : monde.sh VERSION... -> build/nuit/mondes/VERSION/
cd "$(dirname "$0")/../.."; S="$(mktemp -d)"; trap 'rm -rf "$S"' EXIT
lister() { curl -s -m 10 "ftp://$HOTE:2121$1/" | tr -d '\r' | awk '{t=substr($1,1,1); $1=$2=$3=$4=$5=$6=$7=$8=""; sub(/^ +/,""); print t, $0}'; }
for v in "$@"; do R="/data/mcps4/launcher/nuit/${v}_seul/saves/Nouveau%20monde"; d=build/nuit/mondes/$v; rm -rf "$d.nv"; mkdir -p "$d.nv"
    tour() { lister "$R$1" | while read -r t n; do case "$n" in .|..|session.lock|*.dat_old) continue ;; esac; if [ "$t" = d ]; then mkdir -p "$d.nv$1/$n"; tour "$1/$n"; else printf 'url = "ftp://%s:2121%s%s/%s"\noutput = "%s%s/%s"\n' "$HOTE" "$R" "$1" "$n" "$d.nv" "$1" "$n" >> "$S/$v.k"; fi; done; }
    tour ""; curl -s -m 100 -K "$S/$v.k"; for f in level.dat; do timeout 30 bash ps4/atelier.sh recevoir "/data/mcps4/launcher/nuit/${v}_seul/saves/Nouveau monde/$f" "$d.nv/$f"; done; if [ -s "$d.nv/level.dat" ]; then rm -rf "$d"; mv "$d.nv" "$d"; echo "$v : $(find "$d" -type f | wc -l) fichiers, $(du -sh "$d" | cut -f1)"; else echo "$v : pas de monde"; fi
done
