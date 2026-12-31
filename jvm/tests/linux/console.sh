#!/usr/bin/env bash
# Les bibliothèques Linux des mods sur la vraie console HOTE, une par lancement : console.sh [zstd lz4 sqlite axiom flashback caxton physique]. ENVOI=1 : envoyer d'abord les fichiers.
cd "$(dirname "$0")/../.."; O=build/linux/console; D=/data/mcps4/natifs; mkdir -p $O; a() { timeout ${T:-30} bash ps4/atelier.sh "$@" 2>/dev/null; }
if [ -n "${ENVOI:-}" ]; then T=100 a envoyer build/linux/natifs/petits/* $D > /dev/null; a envoyer build/linux/libs/* /data/mcps4/launcher/linux > /dev/null; a ls $D; a ls /data/mcps4/launcher/linux; [ $# -gt 0 ] || exit; fi
[ $# -gt 0 ] || set -- zstd lz4 sqlite axiom flashback caxton physique
for t in "$@"; do
  printf -- "-Dps4.java=${JAVA:-21}\n-Xms128m\n-Xmx512m\n-Djava.class.path=$D/natifs.jar\nNatifs\n$D\n$D/travail\n$t\n" > $O/$t.args
  rm -f $O/$t.journal*.txt; a envoyer $O/$t.args $D > /dev/null; a rm /data/mcps4/journal.txt > /dev/null; a java $D/$t.args > /dev/null; r=
  for i in $(seq 25); do sleep 2; for j in journal.txt journal.1.txt; do a recevoir /data/mcps4/$j $O/$t.$j > /dev/null; grep -aqE "NATIFS (OK|[0-9])|fatal error has been" $O/$t.$j 2>/dev/null && r=$j; done; [ -n "$r" ] && break; done
  echo "$t : $(grep -aE '^NATIF |^# +SIG|^# [CV] ' $O/$t.${r:-journal.txt} 2>/dev/null | cut -c1-150 | head -4)"; sleep 4
  a etat | grep -q 'pas lance' || { a relancer > /dev/null; sleep 6; }
done
