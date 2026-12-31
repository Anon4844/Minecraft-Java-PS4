#!/usr/bin/env bash
# Les bibliothèques Linux des mods dans l'émulateur, chacune dans le sien, en même temps : emulateur.sh [zstd lz4 sqlite axiom flashback caxton physique]
cd "$(dirname "$0")/../.."; N=build/linux/natifs; M=${MOTEUR:-hotspot21_propre}
un() { local d=build/ps4_run/natif_$1 p; printf -- '-Xms128m\n-Xmx384m\n-Djava.class.path=/app0/classes\nNatifs\n/app0\n/data/natifs\n%s\n' "$1" > $N/$1.args
  local j=(); case $1 in zstd|lz4|sqlite) j=($N/dh.jar) ;; axiom|flashback|physique) j=($N/$1.jar) ;; caxton) j=($N/caxton.so) ;; esac
  MOTEUR=$M TIMEOUT=${T:-50} setsid timeout 60 bash ps4/run_shadps4.sh natif_$1 $N/$1.args $N/classes "${j[@]}" $N/linux > $N/$1.txt 2>&1 & p=$!
  for i in $(seq 22); do sleep 1; grep -aqE 'NATIFS (OK|[0-9])|fatal error has been' $d/log.txt 2>/dev/null && { sleep 1; break; }; kill -0 $p 2>/dev/null || break; done
  kill -- -$p 2>/dev/null; grep -aoE '\] (NATIF|linux:).*|SIG[A-Z]+ .*|#  *\[?[CVj] .*|Caused by.*|^.*Exception.*' $d/log.txt | sed 's/\x1b\[[0-9;]*m//g; s/^/'$1' > /' | cut -c1-190 | sort -u | head -14; }
[ $# -gt 0 ] || set -- zstd lz4 sqlite axiom flashback caxton physique
for t in "$@"; do un $t & done; wait
