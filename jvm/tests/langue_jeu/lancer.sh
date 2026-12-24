#!/usr/bin/env bash
# Langue du jeu et choix global de l'écran partagé, sur PC (bibliothèque de ps4/lanceur/pc.sh).
set -eu; cd "$(dirname "$0")/../.."; O=build/langue_jeu; rm -rf "$O"; mkdir -p "$O/r/instances/A/.minecraft"
[ -e build/lanceur_pc/wolf.a ] || bash ps4/lanceur/pc.sh
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib
gcc -I"$Z" -g -D_GNU_SOURCE -DWOLFSSL_USER_SETTINGS -Ips4/ssh -Itools/wolfssl -Ips4/lanceur -Ibuild/lanceur_pc -w tests/langue_jeu/essai.c \
    ps4/lanceur/{json,https,compte,texte,langues,partage,greffon,reglages}.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil}.c build/lanceur_pc/wolf.a -lpthread -lm -o "$O/essai"
exec "$O/essai" "$O/r"
