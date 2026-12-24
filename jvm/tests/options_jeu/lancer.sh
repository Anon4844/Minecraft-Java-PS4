#!/bin/sh
# Essai de ps4/lanceur/options_jeu.c sur des copies de vrais options.txt de build/ (lus seulement).
set -e
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
gcc -g -Wall -Wextra -fsanitize=address,undefined -Ips4/lanceur -o "$T/essai" tests/options_jeu/essai.c ps4/lanceur/options_jeu.c
ARGS=""
ajouter() {      # nom version fichier
    mkdir -p "$T/r/instances/$1/.minecraft"
    if [ -n "$3" ]; then
        if [ ! -f "$3" ]; then echo "absent, sauté : $3"; rm -rf "$T/r/instances/$1"; return 0; fi
        cp "$3" "$T/r/instances/$1/.minecraft/options.txt"
    fi
    ARGS="$ARGS $1 $2"
}
P=build/compat_packs
ajouter v1710 1.7.10 "build/ps4_run/v_V_1.7.10/home/shadPS4/data/mcps4/launcher/instances/V 1.7.10/.minecraft/options.txt"
ajouter v189 1.8.9 "build/ps4_run/v_Forge_1.8.9/home/shadPS4/data/mcps4/launcher/instances/Forge 1.8.9/.minecraft/options.txt"
ajouter v1122 1.12.2 $P/r_winter-zombies/instances/winter-zombies/.minecraft/options.txt
ajouter v1192 1.19.2 $P/data/instances/create_plus/.minecraft/configureddefaults/options.txt
ajouter v1201 1.20.1 $P/r_better-mc-forge-bmc4/instances/better-mc-forge-bmc4/.minecraft/options.txt
ajouter v1211 1.21.1 $P/r_slimes-adventure/instances/slimes-adventure/.minecraft/options.txt
ajouter v12111 1.21.11 $P/r_vp/instances/vp/.minecraft/options.txt
# jamais lancées : sans fichier, ou seulement la langue
for v in 1.7.10 1.8.9 1.12.2 1.16.5 1.20.1 1.21.11; do ajouter "neuve$v" "$v" ""; done
printf 'lang:fr_fr\n' > "$T/r/instances/neuve1.16.5/.minecraft/options.txt"
"$T/essai" "$T/r" $ARGS
