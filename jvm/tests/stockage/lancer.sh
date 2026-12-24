#!/usr/bin/env bash
# Essais PC de la mesure du disque et du ménage, sous ASan et UBSan.
set -eu; cd "$(dirname "$0")/../.."
O=build/essai_stockage; mkdir -p "$O"; rm -rf "$O/racine"; mkdir -p "$O/racine"
cc -O1 -g -Wall -Wno-format-truncation -fsanitize=address,undefined -fno-sanitize-recover=all -D_GNU_SOURCE \
    -Ips4/lanceur tests/stockage/essai.c ps4/lanceur/stockage.c -o "$O/essai"
UBSAN_OPTIONS=print_stacktrace=1 timeout 60 "$O/essai" "$PWD/$O/racine"
