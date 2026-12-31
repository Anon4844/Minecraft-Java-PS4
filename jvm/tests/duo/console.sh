#!/usr/bin/env bash
# Écran partagé sur une vraie console : HOTE=... console.sh VERSION... (dossiers VERSION_seul de build/nuit). Moteurs : build/ps4_hotspot*_propre. Images : build/duo_console/
cd "$(dirname "$0")/../.."; : "${HOTE:?}"; W=build/duo_console; mkdir -p "$W/cj"; a() { timeout "${T:-15}" bash ps4/atelier.sh "$@" 2> /dev/null; }
tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W/cj" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java 2> /dev/null; tools/jdk8/bin/jar cf "$W/duo-ps4.jar" -C "$W/cj" ps4
sed "s/^attendre 12000/attendre 45000/" tests/duo/un.pad > "$W/duo_un.pad"; cp tests/duo/deux.pad "$W/duo_deux.pad"
for v in "$@"; do s=build/nuit/${v}_seul/essai.args; j=$(sed -n 's/^-Dps4.java=//p' $s); [ "$j" = 8 ] && { m=nouveau.elf; d=build/ps4_hotspot_propre; o=; } || { m=java$j.elf; d=build/ps4_hotspot${j}_propre; o='\n--add-opens=java.base/jdk.internal.loader=ALL-UNNAMED'; }
  sed -e "s|/launcher/nuit/ps4/ps4.jar|/duo-ps4.jar|; s|^-Dps4.manette=.*|-Dps4.manette=/data/mcps4/duo_un.pad\n-Dps4.manette2=/data/mcps4/duo_deux.pad\n-Dps4.duo.mc=$v$o|; s|^-Xmx.*|-Xmx1536m|; s|^net.minecraft.client.main.Main$|ps4.Duo3\n&|; /^Essai$/d; /^--quickPlaySingleplayer$/d" $s > "$W/duo.args"
  T=40 a relancer > /dev/null; sleep 8
  if [ "${POSE:-}" != "$m" ]; then tools/llvm/bin/llvm-strip --strip-all -o build/debug/$m $d/nouveau.elf; bash tests/suivi/poser_un.sh $m || continue; fi
  o="build/lanceur_pc/data/instances/N_${v}_seul/.minecraft/options.txt"; [ ! -f "$o" ] || a envoyer "$o" "/data/mcps4/launcher/nuit/${v}_seul/options.txt" > /dev/null      # les réglages que l'Atelier pose, sinon la vue est à 12
  T=30 a envoyer "$W"/{duo-ps4.jar,duo.args,duo_un.pad,duo_deux.pad} /data/mcps4 > /dev/null; a java /data/mcps4/duo.args > /dev/null; n=0
  for i in $(seq 60); do sleep 6; a journal 500000 | grep -avE 'gfx: image|GC\(' > "$W/$v.txt"; grep -aq 'PLANTAGE\|Crash Report\|manette: marche' "$W/$v.txt" && break; [ $i -lt 5 ] || a etat | grep -q '^java en cours' || break; done
  sleep 6; timeout 40 python3 tests/joueur/photo.py "$W/$v.jpg"; echo "== $v : $(a journal 40000 | grep -a 'gfx: image' | tail -n 12 | awk '{s+=$3;n++} END{if(n) printf "%.0f images/s", 1000*n/s}'), $(a etat | sed -n 's/plus grand bloc direct libre \([0-9]* Mo\).*/\1 libres/p')"
  for t in 20 20; do sleep $t; echo "   plus tard : $(a journal 40000 | grep -a 'gfx: image' | tail -n 6 | awk '{s+=$3;n++;g+=$8} END{if(n) printf "%.0f images/s (%.1f ms, dont carte %.1f)", 1000*n/s, s/n, g/n}')"; done; a journal 60000 | grep -aE 'gfx: image|GC\(|keep up|duo:' | tail -n 40 > "$W/$v.fin.txt"
  grep -aE 'duo:|PLANT|lost conn|OutOf' "$W/$v.txt" | cut -c1-130 | tail -n 5; done
