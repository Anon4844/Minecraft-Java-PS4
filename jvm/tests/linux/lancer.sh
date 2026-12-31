#!/usr/bin/env bash
# Chargeur de bibliothèques Linux, sur PC : lancer.sh [BIBLIOTHEQUE.so…] (celles des mods, en plus de l'essai)
set -eu; cd "$(dirname "$0")/../.."; O=build/linux; mkdir -p $O
g++ -O2 -mtls-dialect=gnu -fPIC -shared tests/linux/essai.cpp -o $O/essai.so
gcc -g -Wall -O1 tests/linux/charger_pc.c ps4/linux/charger.c -ldl -lpthread -lm -o $O/charger_pc
LINUX_LIBS="$PWD/$O/libs" timeout 60 $O/charger_pc "$PWD/$O/essai.so" "$@"
