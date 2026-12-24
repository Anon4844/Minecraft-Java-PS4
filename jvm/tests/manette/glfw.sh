#!/usr/bin/env bash
# Couche GLFW (1.17+) sans Minecraft, avec le moteur Java 8 (il contient aussi fenetre.c ; Java 17 arrête ShadPS4). Images : build/ps4_run/mntg/shot*.png
set -eu; cd "$(dirname "$0")/../.."; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; R=build/lanceur_pc
D="$W/mcps4/launcher"; mkdir -p "$D/essais" "$W/mcps4/classes"; ln -s "$PWD/$R/data/libraries" "$D/libraries"; mkdir -p "$D/ps4"; cp build/lanceur_jars/*.jar "$D/ps4/"
CP="$(grep '^-Djava.class.path' $R/V_1.17.1.args | cut -d= -f2)"
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -cp "$(echo "$CP" | sed "s|/data/mcps4/launcher|$D|g")" -d "$W/mcps4/classes" tests/manette/Glfw.java
cp tests/manette/glfw.pad "$W/mcps4/un.pad"
{ echo -Xmx512m; echo -Dorg.lwjgl.system.allocator=system; echo "-Dps4.manette=/data/mcps4/un.pad"; echo "-Djava.class.path=/data/mcps4/classes:$CP"; echo Glfw; } > "$W/essai.args"
MOTEUR=hotspot_mnt DATA="$W" TIMEOUT=120 SHOT="${SHOT:-@clavier @sprint @discussion}" bash ps4/run_shadps4.sh mntg "$W/essai.args" > "$W/run.txt" 2>&1 || true
grep -a 'manette\|PLANTAGE\|Exception\|Error\|lwjgl3' build/ps4_run/mntg/tty.txt | cut -c1-180
