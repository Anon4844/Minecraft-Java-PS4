#!/usr/bin/env bash
# Module Forge 1.8.9 propre à la PS4 -> build/ps4-allegement.jar (à mettre dans mods/)
set -eu; cd "$(dirname "$0")/.."; J=tools/jdk8/bin; F=build/ps4_java/game/forge
W="$(mktemp -d build/forge.XXXX)"; trap 'rm -rf "$W"' EXIT
$J/javac -encoding UTF-8 -nowarn -cp "$F/forge.jar:$F/launchwrapper-1.12.jar:$F/asm-all-5.0.3.jar" -d "$W" $(find ps4/java_forge -name '*.java')
printf 'FMLCorePlugin: ps4.forge.Allegement\n' > "$W/m.txt"
$J/jar cfm build/ps4-allegement.jar "$W/m.txt" -C "$W" ps4; echo "OK : build/ps4-allegement.jar"
