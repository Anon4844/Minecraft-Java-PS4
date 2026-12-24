#!/usr/bin/env bash
# Dossier du vrai client 1.8.9 pour ShadPS4 : build/ps4_java/game
# Prérequis : tools/mc189 (client.jar, lib/), ps4/build_lwjgl.sh.
set -eu
cd "$(dirname "${BASH_SOURCE[0]}")/.."
G=build/ps4_java/game
mkdir -p "$G/lib" "$G/classes" "$G/assets/indexes"
cp --reflink=auto tools/mc189/client.jar "$G/"
for j in tools/mc189/lib/*.jar; do
    case "$(basename "$j")" in      # propres au PC, ou remplacées
        lwjgl-2*|lwjgl-platform*|twitch*|jinput*|oshi*|jna*|platform*|jutils*) ;;
        *) cp --reflink=auto "$j" "$G/lib/" ;;
    esac
done
cp --reflink=auto build/lwjgl-ps4.jar "$G/lib/"
# Sons et langues : pas encore fournis
[ -s "$G/assets/indexes/1.8.json" ] || echo '{"objects":{}}' > "$G/assets/indexes/1.8.json"
tools/jdk8/bin/javac -d "$G/classes" ps4/java/ps4/*.java
# Toutes les entrées du classpath doivent exister
sed -n 's/^-Djava.class.path=//p' tests/ps4_java/jeu.args | tr : '\n' | sed "s|^/app0/game|$G|" | while read -r f; do
    [ -e "$f" ] || { echo "MANQUE : $f"; exit 1; }
done
echo "OK : $G"
