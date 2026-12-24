#!/usr/bin/env bash
# Banc PC de l'écran : une image par situation, dans build/lanceur_essais/ecrans/. Rien ne s'affiche.
# Usage : lancer.sh [DOSSIER_SOURCE]   (par défaut ps4/lanceur)
# TOURNEE=toutes bash lancer.sh : en plus, les pages principales dans chaque langue, dans build/lanceur_essais/langues/.
# Les images d'essai (vraies icônes et galerie de Modrinth) sont prises une fois dans build/lanceur_essais/fixtures.
set -eu; cd "$(dirname "$0")/../.."
bash tests/lanceur_image/langues.sh
RM="$(mktemp -d)"; trap 'rm -rf "$RM"' EXIT      # chemin absolu et sans espace, comme sur la console
O=build/lanceur_essais; S="${1:-ps4/lanceur}"; mkdir -p "$O/ecrans" "$O/fixtures"; rm -rf "$O"/ecrans/* "$O/racine" "$O/racine_maj"; mkdir -p "$O/racine"
bash tests/lanceur_image/fixtures.sh "$O/fixtures"
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib
W=tools/libwebp
cc -O2 -g -Wall -Wno-format-truncation -D_GNU_SOURCE "-DCOMPTE_ATTENDRE(s)=usleep(20000)" -DPS4_IMAGES -DLANCEUR="\"$O/racine\"" -DMAJ_RACINE="\"$RM\"" -I"$S" -Ips4/gfx -I"$Z" -I"$W/src" -I"$W" -Itools/stb \
    tests/lanceur_image/banc.c "$S"/{ecran,images,decode,texte,greffon,langues,compte,rapport,stockage,qr,json}.c "$W"/src/{dec,demux,dsp,utils}/*.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil,uncompr}.c -lm -lpthread -o "$O/banc"
rc=0; "$O/banc" "$O/ecrans" || rc=$?
[ -z "${TOURNEE:-}" ] || { mkdir -p "$O/langues"; rm -rf "$O"/langues/*; "$O/banc" "$O/langues" langues ${TOURNEE#toutes} || rc=1; for f in "$O"/langues/*.ppm; do ffmpeg -loglevel error -y -i "$f" "${f%.ppm}.png" < /dev/null && rm "$f"; done; }      # TOURNEE=toutes, ou des numéros de langue : les pages dans chaque langue
for f in "$O"/ecrans/*.ppm; do ffmpeg -loglevel error -y -i "$f" "${f%.ppm}.png" < /dev/null && rm "$f"; done
exit $rc
