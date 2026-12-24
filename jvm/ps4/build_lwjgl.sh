#!/usr/bin/env bash
# LWJGL 2.9.4 pour PS4 : l'archive d'origine, avec nos trois classes « Linux ».
# Sortie : build/lwjgl-ps4.jar
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IN="$ROOT/tools/mc189/lib/lwjgl-2.9.4-nightly-20150209.jar"; JB="$ROOT/tools/jdk8/bin"
W="$(mktemp -d "$ROOT/build/lwjgl.XXXX")"; trap 'rm -rf "$W"' EXIT
mkdir "$W/x"; (cd "$W/x" && unzip -q "$IN" && rm -f org/lwjgl/LinuxSys* org/lwjgl/opengl/Linux*.class)
mkdir "$W/s"; sed "s/PAQUET/opengl/" "$ROOT/ps4/java_texte/Champs.java" > "$W/s/Champs.java"      # commun à LWJGL 2 et 3
find "$ROOT/ps4/java_lwjgl" "$W/s" -name '*.java' -print0 | xargs -0 "$JB/javac" -encoding UTF-8 -nowarn -cp "$IN" -d "$W/x"
"$JB/jar" cf "$ROOT/build/lwjgl-ps4.jar" -C "$W/x" .
echo "OK : build/lwjgl-ps4.jar"
