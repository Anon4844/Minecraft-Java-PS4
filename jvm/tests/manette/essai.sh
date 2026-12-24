#!/usr/bin/env bash
# Manette et clavier à l'écran dans l'émulateur (1.8.9). Images : build/ps4_run/NOM/shot*.png
# Usage : essai.sh SCENARIO.pad [SECONDES] ; NOM (mnt), JAR (notre lwjgl-ps4.jar), DEUX=scenario2.pad : écran partagé
set -eu; cd "$(dirname "$0")/../.."; P=$1; T=${2:-90}; N=${NOM:-mnt}; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; R=build/lanceur_pc; M="${MOTEUR:-hotspot_mnt}"
D="$W/mcps4/launcher"; mkdir -p "$D/essais/$N" "$D/ps4" "$W/cj" $R/verif; for x in assets libraries meta; do ln -s "$PWD/$R/data/$x" "$D/$x"; done
for x in assets libraries meta ps4 instances; do ln -sfn ../data/$x $R/verif/$x; done
cp build/lanceur_jars/*.jar "$D/ps4/"; cp "${JAR:-build/lwjgl-ps4.jar}" "$D/ps4/lwjgl-ps4.jar"
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W/cj" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java 2> "$W/javac.txt" || { cat "$W/javac.txt"; exit 1; }
tools/jdk8/bin/jar cf "$D/ps4/ps4.jar" -C "$W/cj" ps4
$R/lanceur $R/verif preparer "Sans mods" | tail -1; cp "$R/data/instances/Sans mods/.minecraft/options.txt" "$D/essais/$N/" 2>/dev/null || true
cp "$P" "$W/mcps4/un.pad"; OPT="-Dps4.manette=/data/mcps4/un.pad${ESSAI:+\\n-Dps4.clavier.essai=$ESSAI}"; DEPART='^ps4.Depart'
if [ -n "${DEUX:-}" ]; then cp "$DEUX" "$W/mcps4/deux.pad"; OPT="$OPT\n-Dps4.manette2=/data/mcps4/deux.pad"; fi
sed "s|$R/verif/instances/Sans mods/.minecraft|/data/mcps4/launcher/essais/$N|g; s|$R/verif|/data/mcps4/launcher|g; ${DEUX:+s|$DEPART|ps4.Duo|;} s|^-Xms64m|$OPT\n&|" $R/verif/lancement.args > "$W/essai.args"
RESEAU=1 MOTEUR=$M DATA="$W" TIMEOUT=$T SHOT="${SHOT:-$((T-3))}" bash ps4/run_shadps4.sh "$N" "$W/essai.args" > "$W/run.txt" 2>&1 || true
grep -a 'duo:\|manette\|PLANTAGE\|gfx: \|joined the game\|a rejoint\|Exception\|\[CHAT\]' build/ps4_run/$N/tty.txt | cut -c1-180 | tail -30
