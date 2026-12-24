#!/usr/bin/env bash
# Connexion Microsoft par code, hors réseau : faux serveurs
set -u; cd "$(dirname "$0")/../.."; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
gcc -g -Wall -fsanitize=address,undefined -D_GNU_SOURCE -Ips4/lanceur tests/compte/essai.c ps4/lanceur/{json,langues}.c -lpthread -o "$W/essai" && "$W/essai" "$W"
