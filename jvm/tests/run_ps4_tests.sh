#!/usr/bin/env bash
# Essais Java dans ShadPS4, en parallèle et hors écran (~75 s).
# Prérequis : ps4/build_ps4.sh, ps4/build_lwjgl.sh, tools/mc189, build/mc189/classes.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; cd "$ROOT"
W=build/ps4_java; T=tests/ps4_java
mkdir -p "$W/classes" "$W/mc/lib" "$W/out"
tools/jdk8/bin/javac -d "$W/classes" ps4/java/ps4/*.java $T/*.java || exit 1
cp --reflink=auto tools/mc189/client.jar "$W/mc/"
cp --reflink=auto tools/mc189/lib/*.jar "$W/mc/lib/"
cp -r build/mc189/classes "$W/mc/"
run() { # nom, délai, dossier, lignes attendues...
    local n=$1 t=$2 d=$3 ok=PASS l; shift 3
    TIMEOUT=$t bash ps4/run_shadps4.sh "$n" "$T/$n.args" "$d" > "$W/out/$n.txt" 2>&1
    for l in "$@" "lanceur: fin normale"; do grep -qxF -- "$l" "$W/out/$n.txt" || ok="FAIL (absent : $l)"; done
    echo "$n : $ok"
}
bash tests/preparer_jeu.sh || exit 1
run bonjour 30 "$W/classes" "Bonjour depuis Java 1.8.0_514 sur Linux" &
run fichiers 30 "$W/classes" "[liste ok]" "/app0/classes/Bonjour.class existe=true dossier=false fichier=true taille=$(stat -c %s "$W/classes/Bonjour.class") canonique=/app0/classes/Bonjour.class" &
run gccalcul 30 "$W/classes" "20 gc pendant un calcul : ok" &
run reseau 30 "$W/classes" "reveils finis" "client recoit bonjour" "serveur recoit 7" &
run threads 30 "$W/classes" "somme 243200640000 erreurs 0" "sleep 200 ms correct : true" &
run erreurs 30 "$W/classes" "erreurs : ok" &
run dessin 30 "$W/classes" "dessin : ok" &
run nio 30 "$W/classes" "nio : ok" &
SHOT=+init run image 40 "$W/classes" "init 0" "images 600" &
# Ramasse-miettes sans arrêt pendant que huit threads créent des objets
run memoire 60 "$W/classes" "memoire : fautes 0" &
run pression 45 "$W/classes" &
bash tests/test_atelier.sh > "$W/out/atelier_ssh.txt" 2>&1 &
run minecraft 60 "$W/mc" "blocs 198" "objets 337" &
# Le jeu ne s'arrête pas tout seul : il est coupé, puis jugé sur son menu
SHOT=48 TIMEOUT=60 bash ps4/run_shadps4.sh jeu "$T/jeu.args" "$W/game" > "$W/out/jeu.txt" 2>&1 &
# Manette (scénario monde.pad) : crée un monde plat, marche, ouvre l'inventaire puis la pause
SHOT=@pause TIMEOUT=95 bash ps4/run_shadps4.sh monde "$T/monde.args" "$W/game" "$T/monde.pad" > "$W/out/monde.txt" 2>&1 &
# Forge avec JEI et Biomes O' Plenty (HotSpot seulement : JamVM est trop lent)
if [ "${MOTEUR:-}" = hotspot ]; then
    bash tests/preparer_forge.sh > "$W/out/preparer_forge.txt" 2>&1 || exit 1
    M="$W/forge/data_mods"; mkdir -p "$M"; cp -r "$W/forge/data/." "$M/"; bash ps4/build_forge.sh > /dev/null; cp --reflink=auto tools/mods189/*.jar build/ps4-allegement.jar "$M/forge/mods/"
    ( for essai in 1 2; do
        DATA="$M" SHOT=@pause TIMEOUT=110 bash ps4/run_shadps4.sh forge_monde "$W/forge/forge_monde.args" "$W/game" "$T/monde.pad" > "$W/out/forge_monde.txt" 2>&1
        # panne interne de ShadPS4 avant Java, quand beaucoup d'émulateurs démarrent ensemble : un second essai, signalé
        grep -aq 'Uffd.*Unreachable code' build/ps4_run/forge_monde/log.txt && ! grep -aq 'log_flush' build/ps4_run/forge_monde/log.txt || break
        echo "forge : ShadPS4 s'est arrete avant Java, essai $essai"
    done ) &
fi
wait
n=$(sed -n "s/^== threads a 35 s, \([0-9]*\) images.*/\1/p" "$W/out/jeu.txt")
[ "${n:-0}" -ge 200 ] && echo "jeu : PASS ($n images en 35 s)" || echo "jeu : FAIL (${n:-0} images)"

# Pixels de la capture : x y puis rouge vert bleu attendus (à 3 près)
pixel() { ffmpeg -loglevel error -i "build/ps4_run/${3:-image}/shot.png" -vf "format=rgb24,crop=1:1:$1:$2" -f rawvideo - < /dev/null | od -An -tu1; }
verif() { # nom x y r v b
    set -- "$@" $(pixel "$2" "$3" "${ESSAI:-image}")
    local i ok=PASS; [ $# = 9 ] || ok=FAIL
    for i in 4 5 6; do local a=${!i} j=$((i+3)); local b=${!j:-999}; [ $((a>b?a-b:b-a)) -le 3 ] || ok="FAIL (lu ${*:7})"; done
    echo "${ESSAI:-image}, $1 : $ok"
}
verif "fond" 1200 50 16 32 64
verif "triangle rouge" 72 537 250 3 2
verif "transparence" 300 640 136 144 160
set -- $(pixel 830 400); [ "${2:-0}" -gt "$((${1:-0}+20))" ] && [ "$2" -gt "$(($3+20))" ] && echo "image, cube : PASS" || echo "image, cube : FAIL (lu $*)"
ESSAI=jeu verif "bord du bouton" 341 350 0 0 0
ESSAI=jeu verif "texte de la version" 6 694 255 255 255
ESSAI=jeu verif "logo" 290 140 165 156 153
# Partie transparente du logo : l'erreur d'abandon des pixels y mettait du vert vif
set -- $(pixel 1070 100 jeu); [ $# = 3 ] && ! { [ "$2" -gt 150 ] && [ "$1" -lt 60 ]; } && echo "jeu, transparence du logo : PASS" || echo "jeu, transparence du logo : FAIL (lu $*)"
ok=PASS; for l in "Joueur joined the game" "Taking Inventory" "manette: pause,"; do grep -qF "$l" "$W/out/monde.txt" || ok="FAIL (absent : $l)"; done
grep -qE 'Crash Report|FATAL' "$W/out/monde.txt" && ok="FAIL (plantage du jeu)"
echo "monde : $ok"
if [ "${MOTEUR:-}" = hotspot ]; then
    ok=PASS; for l in "successfully loaded 5 mods" "Joueur joined the game" "Taking Inventory" "manette: pause,"; do grep -qF "$l" "$W/out/forge_monde.txt" || ok="FAIL (absent : $l)"; done
    grep -qE 'Minecraft Crash Report|FATAL' "$W/out/forge_monde.txt" && ok="FAIL (plantage du jeu)"
    echo "forge : $ok"
fi
grep -q "erreurs 0," "$W/out/pression.txt" && echo "pression, objets intacts : PASS" || echo "pression, objets intacts : FAIL"
grep "^atelier," "$W/out/atelier_ssh.txt" || echo "atelier : FAIL"
ESSAI=monde verif "menu de pause" 341 235 0 0 0
