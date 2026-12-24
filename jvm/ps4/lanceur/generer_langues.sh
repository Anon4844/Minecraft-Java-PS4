#!/usr/bin/env bash
# Sur PC, après une phrase ajoutée ou retouchée : refait langues_table.h et police.h. Polices du système : Source Sans Pro,
# Noto Sans Arabic et Noto Sans CJK. nix-shell fournit Pango.
set -eu; cd "$(dirname "$0")"; O=../../build/police; mkdir -p "$O"
exec nix-shell -p pkg-config pango cairo zlib gcc --run "cc -O2 -Wall generer_langues.c \$(pkg-config --cflags --libs pangocairo zlib) -lm -o $O/generer && $O/generer"
