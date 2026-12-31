#!/usr/bin/env bash
# L'essai Fermeture.java sur la vraie console HOTE : fermeture.sh [17 21 25 8]
cd "$(dirname "$0")/../.."; O=build/fermeture; D=/data/mcps4/natifs; a() { timeout ${T:-20} bash ps4/atelier.sh "$@" 2>/dev/null; }
[ $# -gt 0 ] || set -- 17; timeout 10 curl -s -Q "MKD $D" "ftp://$HOTE:2121/" > /dev/null; a envoyer $O/fermeture.jar $D > /dev/null
for v in "$@"; do printf -- "-Dps4.java=$v\n-Xms64m\n-Xmx256m\n-Djava.class.path=$D/fermeture.jar\n${CLASSE:-Fermeture}\n" > $O/f$v.args; rm -f $O/j.txt $O/j1.txt
  a etat | grep -q 'pas lance' || { a relancer > /dev/null; sleep 7; }; a envoyer $O/f$v.args $D > /dev/null; a rm /data/mcps4/journal.txt > /dev/null; a java $D/f$v.args > /dev/null
  for i in $(seq 18); do sleep 2; for j in journal.txt:j.txt journal.1.txt:j1.txt; do a recevoir /data/mcps4/${j%:*} $O/${j#*:} > /dev/null; done; r=$(grep -alE 'NATIFS (OK|1)' $O/j.txt $O/j1.txt 2>/dev/null | head -1); [ -n "$r" ] && break; done
  echo "Java $v :"; grep -a 'FERMETURE\|OPTION\|NATIFS\|Exception' ${r:-$O/j.txt} | cut -c1-160; sleep 3; done
