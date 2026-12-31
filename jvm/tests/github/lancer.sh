#!/usr/bin/env bash
# Liaison GitHub par code et envoi automatique, hors réseau : faux serveur, puis lecture par le programme du dépôt
set -u; cd "$(dirname "$0")/../.."; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
gcc -g -Wall -Wno-format-truncation -fsanitize=address,undefined -D_GNU_SOURCE -Ips4/lanceur tests/github/essai.c ps4/lanceur/{json,langues,partage}.c -lpthread -o "$W/essai" && "$W/essai" "$W" | grep -v '^github: ' ; R=${PIPESTATUS[0]}
python3 - "$W" <<'P'
import json,sys,time
d=json.load(open(sys.argv[1]+'/corps.json')); d.update(user={'id':7},number=1,state='open',created_at=time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()))
json.dump([d],open(sys.argv[1]+'/issues.json','w'))
P
perl build/github/public/.github/scripts/rassembler.pl "$W/issues.json" 01.03 | grep -q AAAAAAAA && echo "rassemblement OK" || { echo "rassemblement : le rapport n'est pas lu"; R=1; }
exit $R
