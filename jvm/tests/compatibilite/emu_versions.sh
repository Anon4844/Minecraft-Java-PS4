#!/usr/bin/env bash
# Versions de Minecraft sans mods dans ShadPS4 sans carte graphique (lavapipe) : trouve les plantages, ne mesure pas la vitesse.
# SUFFIXE=_propre : autres moteurs ; PAD=, CLICHES= : autre parcours et ses images. emu_versions.sh VERSION...   un seul à la fois (pointe de 13 Go au chargement). Résultats : build/nuit/emu_versions.tsv, journaux et images : build/nuit/emu/VERSION/
cd "$(dirname "$0")/../.."; export T=build/top100; . $T/emu_env.sh; mkdir -p build/nuit/emu
un() { v="$1"; P="$PWD/build/lanceur_pc/data"; i="N_${v}_seul"; o=build/nuit/emu/$v; n="ver_$v"; S=build/nuit/emu_tmp/$v; rm -rf "$S" "$o"; mkdir -p "$o" "$S/mcps4/launcher/instances"
  [ -d "$P/instances/$i" ] || build/lanceur_pc/lanceur "$P" creer "$i" "$v" > "$o/creer.txt" 2>&1
  # « preparer » écrit lancement.args dans un dossier commun : un à la fois
  exec 8> build/nuit/emu.verrou; flock 8; build/lanceur_pc/lanceur "$P" preparer "$i" > "$o/preparer.txt" 2>&1 || { flock -u 8; printf '%s\tprepare_refuse\t%s\t0\n' "$v" "$(tail -1 "$o/preparer.txt" | cut -c1-150)" >> build/nuit/emu_versions.tsv; return; }; cp "$P/lancement.args" "$o/pc.args"; flock -u 8
  case $v in 26.*) m=hotspot25_nuit pad=p18 ;; 1.21*|1.20.[56]) m=hotspot21_nuit pad=p18 ;; 1.1[89]*|1.20*) m=hotspot17_nuit pad=p18 ;; 1.17*) m=hotspot17_nuit pad=p16 ;; 1.16*) m=hotspot_nuit pad=p16 ;; 1.1[345]*) m=hotspot_nuit pad=p15 ;; *) m=hotspot_nuit pad=p8 ;; esac
  m=${m/_nuit/${SUFFIXE:-_nuit}}; pad=${PAD:-tests/compatibilite/$pad.pad}
  until [ "$(awk '/MemAvailable/{print int($2/1048576)}' /proc/meminfo)" -ge "${RAM_MIN:-20}" ]; do sleep 10; done
  ix="$(awk '/^--assetIndex$/{getline; print}' "$o/pc.args")"
  { tr ':' '\n' < "$o/pc.args" | grep -oP "(^|=|/)\K$P/(libraries|assets)/.*" | sed "s|^$P/||"; [ ! -f "$P/assets/indexes/$ix.json" ] || { echo "assets/indexes/$ix.json"; grep -oP '"hash": *"\K[0-9a-f]{40}' "$P/assets/indexes/$ix.json" | sed 's|^\(..\)|assets/objects/\1/\1|'; }; } | sort -u | (cd "$P"; while read -r f; do [ -f "$f" ] && echo "$f"; done | xargs -d'\n' cp --parents --reflink=auto -Lt "$OLDPWD/$S/mcps4/launcher/")
  cp -rL "$P/ps4" "$S/mcps4/launcher/"; cp -rL "$P/instances/$i" "$S/mcps4/launcher/instances/"
  sed "0,/^attendre [0-9]/s/^attendre [0-9].*/attendre 25000/" "$pad" > "$S/v.pad"
  sed -e "s|$P|/data/mcps4/launcher|g; s|^-Xms64m|-Dps4.manette=/app0/v.pad\n&|; s|^-Dps4.gl=mesa|-Dps4.gl=atelier|" "$o/pc.args" > "$S/v.args"
  t=$(date +%s); L=build/ps4_run/$n/log.txt; f="$o/journal.txt"
  ( sleep 15; for q in $(seq $((${DUREE:-420}-20))); do sleep 1; grep -aq 'manette: pause' $L "$f" 2>/dev/null && { sleep 6; break; }
      grep -aqE '#@!@# Game crashed|PLANTAGE|<Critical>|A fatal error has been detected|lanceur: exception Java' $L "$f" 2>/dev/null && { sleep 5; break; }; done; pkill -KILL -f "$PWD/build/ps4_run/$n/game/eboot.bin" ) & g=$!
  MOTEUR=$m RELANCE=1 RESEAU= DATA="$S" SHOT="${CLICHES:-@creation @monde @mesure @pause}" TIMEOUT=${DUREE:-420} nice -n 15 bash $T/emu_run.sh $n "$S/v.args" "$S/v.pad" > "$f" 2>&1; kill $g 2>/dev/null
  cp build/ps4_run/$n/shot*.png "$o/" 2>/dev/null; sed 's/\x1b\[[0-9;]*m//g' $L 2>/dev/null | grep -avE '\] <Info>|\[(Kernel|Lib)\.' > "$o/emulateur.log"
  e=demarrage; for q in creation monde mesure pause; do grep -aq "manette: $q" "$f" "$o/emulateur.log" && e=$q; done
  printf '%s\t%s\t%s\t%s\n' "$v" "$e" "$(cat "$f" "$o/emulateur.log" | grep -aE 'Assertion|<Critical>|Description:|Exception in thread|PLANTAGE|OutOfMemory|UnsatisfiedLink|A fatal error' | head -2 | cut -c1-160 | tr '\t\n' '  ')" $(($(date +%s)-t)) | tee -a build/nuit/emu_versions.tsv
  rm -rf "${S:?}" "build/ps4_run/${n:?}/home" "build/ps4_run/${n:?}/game"; }
export -f un; printf '%s\n' "$@" | LP_NUM_THREADS=4 xargs -P "${ENSEMBLE:-1}" -I{} bash -c 'un "$1"' _ {}; echo SERIE FINIE
