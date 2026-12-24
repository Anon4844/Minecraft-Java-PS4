#!/usr/bin/env bash
# Essais de l'écriture de plugins.ini (ps4/lanceur/greffon.c) sur une racine dans build/lanceur_essais/greffon.
set -u; cd "$(dirname "$0")/../.."; O="$PWD/build/lanceur_essais/greffon"; rm -rf "$O"; mkdir -p "$O"
cc -O1 -g -Wall -D_GNU_SOURCE -fsanitize=address,undefined -Ips4/lanceur tests/lanceur_image/greffon.c ps4/lanceur/greffon.c ps4/lanceur/langues.c -o "$O/essai" || exit 1
R="$O/racine"; I="$R/data/GoldHEN/plugins.ini"; P=/data/GoldHEN/plugins/gnmscale_plugin.prx; fautes=0
neuf() { rm -rf "$R"; mkdir -p "$R/data/GoldHEN/plugins" "$R/data/GnmScale" "$R/data/pkg"; : > "$R$P"; }
ok() { if eval "$2"; then echo "ok    $1"; else echo "FAUTE $1"; fautes=$((fautes + 1)); fi; }
e() { "$O/essai" "$R" "$@"; }
egal() { cmp -s "$I" "$O/attendu"; }

rm -rf "$R"; mkdir -p "$R"; ok "rien d'installé" 'e | grep -q "etat 0 partout 0 pkg 0"'
ok "activer sans greffon refusé, rien de créé" '! e 1 >/dev/null && [ ! -e "$R/data" ]'
mkdir -p "$R/data/pkg"; : > "$R/data/pkg/IV0000-GNMS00001_00-GNMSCALE00000000.pkg"; ok "PKG repéré" 'e | grep -q "etat 0 partout 0 pkg 1"'

neuf; ok "fichier absent : coupé" 'e | grep -q "etat 1"'
e 1 >/dev/null; printf '[MCPS00189]\n%s\n' $P > "$O/attendu"; ok "fichier absent : créé" 'egal && [ ! -e "$I.atelier.bak" ]'
cp "$I" "$O/avant"; e 1 >/dev/null; ok "activer deux fois" 'cmp -s "$I" "$O/avant"'
e 0 >/dev/null; ok "couper : plus de section" '[ ! -s "$I" ] && e | grep -q "etat 1"'

neuf; : > "$I"; e 1 >/dev/null; ok "fichier vide" 'egal && [ -e "$I.atelier.bak" ]'

neuf; printf '; mes greffons\n[default]\n/data/GoldHEN/plugins/a.prx\n\n[CUSA00001]\n# commentaire\n/data/GoldHEN/plugins/b.prx\n' > "$I"; cp "$I" "$O/origine"
e 1 >/dev/null; { cat "$O/origine"; printf '\n[MCPS00189]\n%s\n' $P; } > "$O/attendu"; ok "autres sections gardées" 'egal'
ok "copie de secours = original" 'cmp -s "$I.atelier.bak" "$O/origine"'
e 0 >/dev/null; ok "couper rend l'original" 'cmp -s "$I" "$O/origine"'
e 1 >/dev/null; ok "copie de secours jamais réécrite" 'cmp -s "$I.atelier.bak" "$O/origine"'

neuf; printf '[default]\r\n; x\r\n/data/a.prx\r\n\r\n[MCPS00189]\r\n;%s\r\n/data/autre.prx\r\n\r\n[CUSA00002]\r\n/data/b.prx' $P > "$I"; cp "$I" "$O/origine"
ok "ligne en commentaire : coupé" 'e | grep -q "etat 1"'
e 1 >/dev/null; printf '[default]\r\n; x\r\n/data/a.prx\r\n\r\n[MCPS00189]\r\n;%s\r\n/data/autre.prx\r\n%s\r\n\r\n[CUSA00002]\r\n/data/b.prx' $P $P > "$O/attendu"
ok "section existante, CRLF, sans fin de ligne finale" 'egal'
e 0 >/dev/null; ok "couper : autres greffons gardés, octet pour octet" 'cmp -s "$I" "$O/origine"'

neuf; printf '[MCPS00189]\n%s\n\n[CUSA00002]\n/data/b.prx\n' $P > "$I"; e 0 >/dev/null; printf '[CUSA00002]\n/data/b.prx\n' > "$O/attendu"; ok "section à nous seuls, au début" 'egal'

neuf; printf '[default]\n%s\n' $P > "$I"; cp "$I" "$O/origine"; ok "dans [default] : actif partout" 'e | grep -q "etat 2 partout 1"'
e 0 >/dev/null; ok "[default] jamais touché" 'cmp -s "$I" "$O/origine"'

neuf; printf 'abc\000def\n' > "$I"; cp "$I" "$O/origine"; ok "binaire : refusé" '! e 1 >/dev/null && cmp -s "$I" "$O/origine"'
neuf; head -c 300000 /dev/zero | tr '\0' a > "$I"; cp "$I" "$O/origine"; ok "trop gros : refusé" '! e 1 >/dev/null && cmp -s "$I" "$O/origine"'
neuf; echo '[default]' > "$I"; chmod 000 "$I"; ok "illisible : refusé" 'e | grep -q "illisible 1" && ! e 1 >/dev/null'; chmod 644 "$I"; ok "illisible : intact" '[ "$(cat "$I")" = "[default]" ]'

neuf; printf '[default]\n/data/a.prx\n' > "$I"; cp "$I" "$O/origine"
( trap '' XFSZ; ulimit -f 0; "$O/essai" "$R" 1 > /dev/null 2>&1 ); rc=$?
ok "disque plein (copie de secours)" '[ $rc != 0 ] && cmp -s "$I" "$O/origine" && [ -z "$(ls "$R/data/GoldHEN" | grep tmp)" ]'
cp "$I" "$I.atelier.bak"; ( trap '' XFSZ; ulimit -f 0; "$O/essai" "$R" 1 > /dev/null 2>&1 ); rc=$?
ok "disque plein (fichier)" '[ $rc != 0 ] && cmp -s "$I" "$O/origine" && [ -z "$(ls "$R/data/GoldHEN" | grep tmp)" ]'
echo "$fautes faute(s)"; [ $fautes = 0 ]
