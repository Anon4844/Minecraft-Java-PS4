#!/usr/bin/env bash
# Écran partagé dans l'émulateur : un monde, deux joueurs. Images : build/ps4_run/duo/shot*.png. Usage : essai.sh [SECONDES]
set -eu; cd "$(dirname "$0")/../.."; T=${1:-75}; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; R=build/lanceur_pc; M="${MOTEUR:-hotspot_j}"
D="$W/mcps4/launcher"; mkdir -p "$D/essais/duo" "$D/ps4" "$W/cj" $R/verif; for x in assets libraries meta; do ln -s "$PWD/$R/data/$x" "$D/$x"; done
for x in assets libraries meta ps4 instances; do ln -sfn ../data/$x $R/verif/$x; done
cp build/lanceur_jars/*.jar "$D/ps4/"; cp build/lwjgl-ps4.jar "$D/ps4/"
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W/cj" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java 2> "$W/javac.txt" || { cat "$W/javac.txt"; exit 1; }
tools/jdk8/bin/jar cf "$D/ps4/ps4.jar" -C "$W/cj" ps4
I="${INSTANCE:-Sans mods}"; $R/lanceur $R/verif preparer "$I" | tail -1; for x in options.txt mods config; do cp -r "$R/data/instances/$I/.minecraft/$x" "$D/essais/duo/"; done 2>/dev/null || true
cp tests/duo/*.pad "$W/mcps4/"; [ -z "${BOUCLE:-}" ] || cp tests/duo/deux_boucle.pad "$W/mcps4/deux.pad"
sed "s|$R/verif/instances/$I/.minecraft|/data/mcps4/launcher/essais/duo|g; s|$R/verif|/data/mcps4/launcher|g; /^ps4\.D/d; s|^-Xmx.*|-Xmx1536m|; s|^-Xms64m|-Dps4.manette=/data/mcps4/un.pad\n-Dps4.manette2=/data/mcps4/deux.pad\n&|" $R/verif/lancement.args | sed -E "s/^net\.minecraft\.(client\.main\.Main|launchwrapper\.Launch)$/ps4.Duo\n&/" > "$W/duo.args"; grep -A1 "^ps4.Duo" "$W/duo.args"
RESEAU=1 MOTEUR=$M DATA="$W" TIMEOUT=$T SHOT="${SHOT:-$((T-20)) $((T-3))}" bash ps4/run_shadps4.sh duo "$W/duo.args" > "$W/run.txt" 2>&1 || true
grep -a 'duo:\|manette\|PLANTAGE\|gfx: \|joined the game\|a rejoint\|Exception' build/ps4_run/duo/tty.txt | cut -c1-180 | tail -30
