#!/usr/bin/env bash
# fixtures.sh DOSSIER : de vraies icônes et images de galerie de Modrinth, et des fichiers abîmés ou énormes. Rien n'est refait s'il est là.
set -eu; D="$1"; mkdir -p "$D"; UA=lanceur-ps4/0.1
champ() { curl -sfS -A "$UA" "https://api.modrinth.com/v2/project/$1" | grep -o "\"$2\":\"[^\"]*\"" | sed -n "${3:-1}p" | cut -d'"' -f4; }
pris() { [ -s "$D/$1" ] || curl -sfS -A "$UA" "$2" -o "$D/$1"; }
for p in sodium:sodium.webp jei:jei.webp journeymap:journeymap.webp create:create.webp fabric-api:fabric-api.png xaeros-minimap:xaero.webp appleskin:appleskin.png; do
    [ -s "$D/${p#*:}" ] || pris "${p#*:}" "$(champ "${p%:*}" icon_url)"
done
# les vignettes de la galerie (_350) et leurs originaux, pas l'adresse de la licence
liste() { curl -sfS -A "$UA" https://api.modrinth.com/v2/project/sodium | grep -o "\"$1\":\"https://cdn.modrinth.com/data/[^\"]*/images/[^\"]*\"" | sed -n "$2p" | cut -d'"' -f4; }
for i in 1 2 3 4; do
    [ -s "$D/galerie$i.webp" ] || pris "galerie$i.webp" "$(liste url $i)"
    [ -s "$D/grande$i.webp" ] || pris "grande$i.webp" "$(liste raw_url $i)"
done
[ -s "$D/tronquee.webp" ] || head -c 900 "$D/sodium.webp" > "$D/tronquee.webp"
[ -s "$D/enorme.png" ] || ffmpeg -loglevel error -f lavfi -i color=c=red:s=8000x8000 -frames:v 1 "$D/enorme.png" < /dev/null
