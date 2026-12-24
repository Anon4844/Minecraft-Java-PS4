#!/usr/bin/env bash
# Banc PC de l'écran : une image par situation, dans build/lanceur_essais/ecrans/. Rien ne s'affiche.
# Usage : lancer.sh [DOSSIER_SOURCE]   (par défaut ps4/lanceur)
# TOURNEE=toutes, ou TOURNEE="3 7" : en plus, les pages principales dans ces langues, dans build/lanceur_essais/langues/.
# Les images d'essai (vraies icônes et galerie de Modrinth) sont prises une fois dans build/lanceur_essais/fixtures.
set -eu; cd "$(dirname "$0")/../.."
bash tests/lanceur_image/langues.sh
RM="$(mktemp -d)"; trap 'rm -rf "$RM"' EXIT      # chemin absolu et sans espace, comme sur la console
O=build/lanceur_essais; S="${1:-ps4/lanceur}"; mkdir -p "$O/ecrans" "$O/fixtures"; rm -rf "$O"/ecrans/* "$O/racine" "$O/racine_maj"; mkdir -p "$O/racine"
bash tests/lanceur_image/fixtures.sh "$O/fixtures"
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib
W=tools/libwebp
C=(-O2 -g -Wall -Wno-format-truncation -D_GNU_SOURCE "-DCOMPTE_ATTENDRE(s)=usleep(20000)" -DPS4_IMAGES -DLANCEUR="\"$O/racine\"" -I"$S" -Ips4/gfx -I"$Z" -I"$W/src" -I"$W" -Itools/stb)
# les bibliothèques et les tables, compilées une seule fois
n=0; for f in "$S"/{images,decode,texte,qr,json}.c "$W"/src/{dec,demux,dsp,utils}/*.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil,uncompr}.c; do n=$((n + 1)); printf '%s\0%s\0' "$f" "$RM/$n.o"; done |
    xargs -0 -P8 -n2 sh -c 'n=$#; for a; do f="$o"; o="$a"; done; i=0; while [ $i -lt $((n - 2)) ]; do set -- "$@" "$1"; shift; i=$((i + 1)); done; shift 2; exec cc "$@" -c "$f" -o "$o"' sh "${C[@]}"
# construire NUMERO : un banc avec son propre dossier de mises à jour, pour que plusieurs tournent ensemble
construire() { mkdir -p "$RM/m$1"; cc "${C[@]}" -DMAJ_RACINE="\"$RM/m$1\"" tests/lanceur_image/banc.c "$S"/{ecran,greffon,langues,compte,rapport,stockage,partage,options_jeu,reglages}.c "$RM"/*.o -lm -lpthread -o "$RM/banc$1"; }
# tourner NUMERO LANGUE... : ces langues l'une après l'autre, dans un dossier à part
tourner() { local d="$RM/d$1" b="$RM/banc$1" i="$1" x; shift; mkdir -p "$d/$O/racine" "$d/$O/langues"; for x in ps4 tests tools; do ln -s "$PWD/$x" "$d/$x"; done; ln -s "$PWD/$O/fixtures" "$d/$O/fixtures"
    (cd "$d" && "$b" "$O/langues" langues "$@") > "$d/sortie.txt" 2>&1 || { grep FAUTE "$d/sortie.txt" || echo "FAUTE langues $* : arrêt"; : > "$RM/faute"; }; mv "$d/$O/langues/"*.ppm "$O/langues/"; }
construire 0; cp "$RM/banc0" "$O/banc"
if [ -n "${TOURNEE:-}" ]; then
    mkdir -p "$O/langues"; rm -rf "$O"/langues/*; L=($TOURNEE); [ "$TOURNEE" != toutes ] || L=($(seq 0 24)); V=8      # le banc attend surtout : huit copies chargent peu
    for i in $(seq 1 $V); do l=(); for k in "${!L[@]}"; do [ $((k % V + 1)) -ne "$i" ] || l+=("${L[$k]}"); done; [ ${#l[@]} -eq 0 ] || { construire "$i" && tourner "$i" "${l[@]}"; } & done
fi
rc=0; "$O/banc" "$O/ecrans" || rc=$?
wait; [ ! -e "$RM/faute" ] || rc=1
find "$O/ecrans" "$O/langues" -name '*.ppm' -print0 2>/dev/null | xargs -0 -P8 -n1 sh -c 'ffmpeg -loglevel error -y -i "$1" "${1%.ppm}.png" < /dev/null && rm "$1"' _
exit $rc
