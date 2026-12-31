#!/usr/bin/env bash
# Écran partagé dans l'émulateur : un monde, deux joueurs. Images : build/ps4_run/duo/shot*.png. Usage : essai.sh [SECONDES]
set -eu; cd "$(dirname "$0")/../.."; T=${1:-75}; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT; R="${RACINE:-build/lanceur_pc}"; M="${MOTEUR:-hotspot_duo}"; I="${INSTANCE:-Sans mods}"; N="duo${NOM:-}"; V="verif${NOM:-}"      # NOM : plusieurs essais à la fois
D="$W/mcps4/launcher"; mkdir -p "$D/essais/duo" "$D/ps4" "$W/cj" $R/$V; for x in assets libraries meta; do ln -s "$PWD/$R/data/$x" "$D/$x"; done
for x in assets libraries meta ps4 instances; do ln -sfn ../data/$x $R/$V/$x; done
cp build/lanceur_jars/*.jar "$D/ps4/"; cp build/lwjgl-ps4.jar "$D/ps4/"
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W/cj" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java 2> "$W/javac.txt" || { cat "$W/javac.txt"; exit 1; }
tools/jdk8/bin/jar cf "$D/ps4/ps4.jar" -C "$W/cj" ps4
echo "1" > "$R/data/instances/$I/deux"; $R/lanceur $R/$V preparer "$I" | tail -1; for x in options.txt mods config; do cp -r "$R/data/instances/$I/.minecraft/$x" "$D/essais/duo/"; done 2>/dev/null || true
cp tests/duo/*.pad "$W/mcps4/"; [ -z "${BOUCLE:-}" ] || cp tests/duo/deux_boucle.pad "$W/mcps4/deux.pad"
[ -z "${MENU:-}" ] || sed -i "3s/.*/attendre ${MENU}000/; 4s/354/${SOLO:-354}/" "$W/mcps4/un.pad"
sed "s|$R/$V/instances/$I/.minecraft|/data/mcps4/launcher/essais/duo|g; s|$R/$V|/data/mcps4/launcher|g; /^ps4\.D/d; s|^-Xmx.*|-Xmx1536m|; s|^-Xms64m|-Dps4.manette=/data/mcps4/un.pad\n-Dps4.manette2=/data/mcps4/deux.pad\n&|" $R/$V/lancement.args | sed -E "s/^net\.minecraft\.(client\.main\.Main|launchwrapper\.Launch)$/ps4.Duo\n&/" > "$W/duo.args"; grep -A1 "^ps4.Duo" "$W/duo.args" || true
if grep -q "lwjgl3-glfw.jar" "$W/duo.args"; then      # 1.13 et plus : le second jeu ne part qu'à la demande
  V3="$(grep -A1 '^--version$' "$W/duo.args" | tail -n 1)"; [ -n "${MC:-}" ] && V3=$MC
  sed -i "/^ps4\.Duo$/d; s|^-Xms64m|-Dps4.duo.mc=$V3\n&|" "$W/duo.args"; grep -q '^-Dps4.java=8' "$W/duo.args" || sed -i "s|^-Xms64m|--add-opens=java.base/jdk.internal.loader=ALL-UNNAMED\n&|" "$W/duo.args"
  sed -i -E "s/^(net\.minecraft\.client\.main\.Main|net\.fabricmc\.loader\..*KnotClient|org\.quiltmc\.loader\..*KnotClient|io\.github\.zekerzhayard\.forgewrapper\.installer\.Main)\$/ps4.Duo3\n&/" "$W/duo.args"; grep -E 'duo.mc|ps4.Duo3|ps4.java' "$W/duo.args"; fi
if [ -n "${TRACE:-}" ]; then      # le journal détaillé du réseau du jeu
  echo '<Configuration><Appenders><Console name="C"><PatternLayout pattern="[%d{HH:mm:ss.SSS}] [%t/%level] %logger: %msg%n%xEx"/></Console></Appenders><Loggers><Root level="debug"><AppenderRef ref="C"/></Root></Loggers></Configuration>' > "$W/mcps4/trace.xml"
  sed -i 's|^-Xms64m|-Dlog4j.configurationFile=/data/mcps4/trace.xml\n-Dlog4j2.configurationFile=/data/mcps4/trace.xml\n&|' "$W/duo.args"; fi
RESEAU=1 MOTEUR=$M DATA="$W" TIMEOUT=$T SHOT="${SHOT:-$((T-20)) $((T-3))}" bash ps4/run_shadps4.sh "$N" "$W/duo.args" > "$W/run.txt" 2>&1 || true
grep -a 'duo:\|manette\|PLANTAGE\|gfx: \|joined the game\|a rejoint\|Exception' "build/ps4_run/$N/tty.txt" | cut -c1-180 | tail -30
