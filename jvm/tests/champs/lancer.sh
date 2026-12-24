#!/usr/bin/env bash
# Champs de texte : ce que Champs.java reconnaît dans chaque version de Minecraft présente (build/lanceur_pc). lancer.sh [VERSIONS...]
set -eu; cd "$(dirname "$0")/../.."; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; L=build/lanceur_pc/data/libraries
mkdir "$W/s" "$W/c"; sed 's/PAQUET/opengl/' ps4/java_texte/Champs.java > "$W/s/Champs.java"
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -d "$W/c" "$W/s/Champs.java" tests/champs/Formes.java
CP="build/lwjgl-ps4.jar:$(find $L -name '*.jar' ! -path '*/minecraft/*' ! -path '*forge*' ! -path '*fabric*' ! -path '*quilt*' | paste -sd:)"
for v in ${*:-$(ls $L/com/mojang/minecraft)}; do echo "$v"; case $v in 1.7*|1.8*|1.12*|1.14*|1.15*|1.16*) J=jdk8 ;; 26*) J=jdk25 ;; *) J=jdk21 ;; esac; cp "$L/com/mojang/minecraft/$v/minecraft-$v-client.jar" "$W/j.jar"; zip -qd "$W/j.jar" "META-INF/*" > /dev/null || true; tools/$J/bin/java -Xmx600m -cp "$W/c" org.lwjgl.opengl.Formes "$W/j.jar" "$CP"; done
