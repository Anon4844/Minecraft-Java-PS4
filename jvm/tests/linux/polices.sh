#!/usr/bin/env bash
# Polices et agents de Java dans l'émulateur, pour les trois Java en même temps : polices.sh [17 21 25]
cd "$(dirname "$0")/../.."; N=build/linux/natifs
un() { local v=$1 d=build/ps4_run/police_$1 p; printf -- "-Xms128m\n-Xmx384m\n-Dps4.awt=1\n-Dsun.boot.library.path=/app0/jre$v/lib:/app0/linux/java$v\n-Dsun.awt.fontconfig=/app0/linux/fontconfig.properties\n--add-opens=java.instrument/sun.instrument=ALL-UNNAMED\n-Djava.class.path=/app0/classes\nPolices\n" > $N/police$v.args
  MOTEUR=hotspot${v}_propre TIMEOUT=30 setsid timeout 40 bash ps4/run_shadps4.sh police_$v $N/police$v.args $N/classes $N/linux > $N/police$v.txt 2>&1 & p=$!
  for i in $(seq 25); do sleep 1; grep -aqE 'NATIFS (OK|[0-9])|fatal error has been|Error: ' $d/log.txt 2>/dev/null && { sleep 1; break; }; kill -0 $p 2>/dev/null || break; done
  kill -- -$p 2>/dev/null; grep -aoE '\] (NATIF|linux:|	at |#).*|\] [a-z.]+(Error|Exception).*|Caused by.*' $d/log.txt | sed 's/\x1b\[[0-9;]*m//g; s/^/'$v' > /' | cut -c1-190 | awk '!v[$0]++' | head -${L:-22}; }
[ $# -gt 0 ] || set -- 17 21 25
for v in "$@"; do un $v & done; wait
