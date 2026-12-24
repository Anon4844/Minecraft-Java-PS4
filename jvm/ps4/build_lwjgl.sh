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
# LWJGL lève une exception quand un mod appelle une fonction d'une extension non annoncée (shaders sans vérification,
# par exemple). Ici elle ne fait rien, comme toute fonction absente de notre OpenGL : le « throw » de
# BufferChecks.checkFunctionAddress est remplacé par des instructions vides.
perl -0777 -pi -e '$n = s/\xbb\x00.\x59\x12.\xb7\x00.\xbf(?=\xb1)/"\x00" x 10/se; die "BufferChecks : motif absent\n" unless $n == 1' "$W/x/org/lwjgl/BufferChecks.class"
JAR="${JAR:-$ROOT/build/lwjgl-ps4.jar}"      # JAR : autre fichier, pour un essai
"$JB/jar" cf "$JAR" -C "$W/x" .
echo "OK : $JAR"
