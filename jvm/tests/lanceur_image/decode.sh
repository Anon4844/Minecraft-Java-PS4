#!/usr/bin/env bash
# Décodeurs d'images et texte.c sous ASan et UBSan, sur les vraies images de build/lanceur_essais/fixtures (voir fixtures.sh).
set -eu; cd "$(dirname "$0")/../.."; O=build/lanceur_essais; mkdir -p "$O/fixtures"
bash tests/lanceur_image/fixtures.sh "$O/fixtures"
W=tools/libwebp
# des PNG, JPEG et GIF animé faits sur place, les icônes de Modrinth étant surtout en WebP
for f in essai.jpg essai.gif; do [ -s "$O/fixtures/$f" ] || ffmpeg -loglevel error -f lavfi -i testsrc=s=300x200:d=0.2:r=10 $([ $f = essai.jpg ] && echo "-frames:v 1") "$O/fixtures/$f" < /dev/null; done
cc -O1 -g -w -D_GNU_SOURCE -DPS4_IMAGES -fsanitize=address,undefined -fno-sanitize-recover=all -Ips4/lanceur -I"$W/src" -I"$W" -Itools/stb \
    tests/lanceur_image/decode.c ps4/lanceur/decode.c ps4/lanceur/texte.c "$W"/src/{dec,demux,dsp,utils}/*.c -lm -lpthread -o "$O/decode"
"$O/decode" "$O"/fixtures/*
