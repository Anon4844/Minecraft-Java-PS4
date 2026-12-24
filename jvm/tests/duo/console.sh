#!/usr/bin/env bash
# Écran partagé sur une vraie console : HOTE=... console.sh [SECONDES] [ATTENTE_MENU_MS]. Images et journal : build/duo_console/
set -eu; cd "$(dirname "$0")/../.."; T=${1:-170}; A=${2:-40000}; R=build/lanceur_pc; O=build/duo_console; L=/data/mcps4/launcher; mkdir -p $O; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
a() { timeout 60 bash ps4/atelier.sh "$@"; }
D=$R/verif_duo; mkdir -p $D "$W/cj" "$W/essais/duo_$$" "$W/ps4"; for x in assets libraries meta ps4 instances; do ln -sfn ../data/$x $D/$x; done
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W/cj" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java 2> "$W/javac.txt" || { cat "$W/javac.txt"; exit 1; }
tools/jdk8/bin/jar cf "$W/ps4/ps4.jar" -C "$W/cj" ps4; cp build/lwjgl-ps4.jar "$W/ps4/"
$R/lanceur $D preparer "Sans mods" | tail -1; cp "$R/data/instances/Sans mods/.minecraft/options.txt" "$W/essais/duo_$$/"
sed "0,/^attendre [0-9]/s/^attendre [0-9].*/attendre $A/" tests/duo/un.pad > "$W/un.pad"; cp "tests/duo/deux${BOUCLE:+_boucle}.pad" "$W/deux.pad"
sed "s|$D/instances/Sans mods/.minecraft|$L/essais/duo_$$|g; s|$D|$L|g; s|^ps4.Depart|ps4.Duo|; s|^-Xmx.*|-Xmx${TAS:-1536}m|; s|^-Xms64m|-Dps4.manette=/data/mcps4/un.pad\n-Dps4.manette2=/data/mcps4/deux.pad\n-Dps4.compte.essai=1\n&|" $D/lancement.args > "$W/duo.args"
a relancer > /dev/null || true; sleep 8; a envoyer "$W/essais" "$W/ps4" $L; a envoyer "$W/duo.args" "$W/un.pad" "$W/deux.pad" /data/mcps4
for i in 1 2 3; do a java /data/mcps4/duo.args || true; sleep 2; a etat | grep -q "en cours" && break; done; d=$(date +%s); n=0
while [ $(($(date +%s) - d)) -lt $T ]; do sleep 4; a journal 900000 > $O/journal.txt 2>/dev/null || true; s=$(($(date +%s) - d))
    for m in 'le joueur 2 attend' 'manette: monde' 'joueur 2 est dans le monde' 'manette: fini' 'manette 2: marche' 'Joueur 2 a quitt'; do k="$W/$(echo "$m" | tr -c 'a-z0-9\n' _)"; [ -e "$k" ] || { grep -aq "$m" $O/journal.txt && : > "$k" && echo "$s s : $m" && n=$((n+1)) && a image $O/$n.png > /dev/null; } || true; done
    grep -aq 'manette 2: marche' $O/journal.txt && grep -aq 'manette: fini' $O/journal.txt && break; a etat 2>/dev/null | grep -q "en cours" || { echo "$s s : plus en cours"; a recevoir /data/mcps4/journal.1.txt $O/journal.1.txt || true; break; }; done
grep -a 'duo:\|PLANTAGE\|OutOf\|fatal' $O/journal.txt | head
