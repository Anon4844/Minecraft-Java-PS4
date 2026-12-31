#!/usr/bin/env bash
# Reprise des téléchargements coupés : faux serveur, puis un vrai fichier de Mojang commencé à moitié (SANS_RESEAU=1 : sauté)
set -u; cd "$(dirname "$0")/../.."; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib
gcc -g -w -fsanitize=address,undefined -D_GNU_SOURCE -DWOLFSSL_USER_SETTINGS -Ips4/ssh -Itools/wolfssl -Ips4/lanceur -Ibuild/lanceur_jars -I"$Z" tests/reprise/essai.c ps4/lanceur/{json,texte,langues,compte,github,partage,greffon,reglages,fils_java}.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil}.c build/lanceur_pc/wolf.a -lpthread -lm -o "$W/essai" || exit 1
mkdir "$W/x"; "$W/essai" "$W" || exit 1
[ -n "${SANS_RESEAU:-}" ] && exit 0
D="$W/vrai"; mkdir "$D"; R="$PWD/build/lanceur_pc/data"; for x in assets meta ps4 instances; do ln -s "$R/$x" "$D/$x"; done; cp -r --reflink=auto "$R/libraries" "$D/libraries"
J="$D/libraries/com/mojang/minecraft/1.16.5/minecraft-1.16.5-client.jar"; S="$(sha1sum < "$J")"; T="$(stat -c %s "$J")"; head -c $((T - 300000)) "$J" > "$J.tmp"; rm "$J"
build/lanceur_pc/lanceur "$D" preparer "V 1.16.5" | tail -1; [ "$(sha1sum < "$J")" = "$S" ] && [ ! -e "$J.tmp" ] && echo "ok    vrai serveur : suite demandée et recollée" || { echo "FAUTE vrai serveur"; exit 1; }
