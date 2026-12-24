#!/usr/bin/env bash
# Essais des réglages par instance (ps4/lanceur/reglages.c et greffon.c) dans un dossier temporaire.
set -u; cd "$(dirname "$0")/../.."; O="$(mktemp -d)"; trap 'chmod -R u+w "$O" 2>/dev/null; rm -rf "$O"' EXIT
gcc -g -Wall -Wextra -Wno-unused-parameter -D_GNU_SOURCE -fsanitize=address,undefined -Ips4/lanceur tests/reglages/essai.c ps4/lanceur/{reglages,greffon,langues}.c -o "$O/essai" || exit 1
L="$O/launcher"; D="$O/console"; I="$D/data/GoldHEN/plugins.ini"; B="$I.atelier.base"; P=/data/GoldHEN/plugins; C="$L/instances/Un/atelier.cfg"; fautes=0
neuf() {
    chmod -R u+w "$L" "$D" 2>/dev/null; rm -rf "$L" "$D"; mkdir -p "$L/instances/Un" "$L/instances/Deux" "$L/instances/Mon pack 2" "$D$P" "$D/data/GnmScale"
    : > "$D$P/gnmscale.prx"; : > "$D$P/autre.prx"; : > "$D$P/trois.prx"; : > "$D$P/notes.txt"
    printf '; mes greffons\n[default]\n%s/trois.prx\n\n[CUSA00001]\n%s/autre.prx\n' $P $P > "$I"; cp "$I" "$O/origine"
}
ok() { if eval "$2"; then echo "ok    $1"; else echo "FAUTE $1"; fautes=$((fautes + 1)); fi; }
e() { "$O/essai" "$L" "$D" "$@"; }
dit() { local attendu="$1" r; shift; r="$(e "$@")"; [ "$r" = "$attendu" ] || { echo "      reçu : $r"; return 1; }; }

neuf
ok "absent : automatique" 'dit "moteur 0 memoire 0 plugins 0" lire Un'
ok "écrire et relire" 'dit "rc 0" ecrire Un 2 1536 0 && dit "moteur 2 memoire 1536 plugins 0" lire Un && [ ! -e "$C.atelier.tmp" ]'
printf 'ombre=oui\r\nmoteur=mesa\n# note' > "$C"; e ecrire Un 1 0 0 >/dev/null
ok "clés inconnues gardées" 'grep -q "^ombre=oui" "$C" && grep -qx "# note" "$C" && [ "$(grep -c "^moteur=" "$C")" = 1 ]'
ok "valeurs hors liste" 'dit "rc 0" ecrire Un 9 999 0 && dit "moteur 0 memoire 0 plugins 0" lire Un'
printf 'moteur=vulkan\nmemoire=-5\nplugins=peut-etre\n' > "$C"; ok "valeurs abîmées" 'dit "moteur 0 memoire 0 plugins 0" lire Un'
printf 'moteur=mesa\000\n' > "$C"; ok "binaire : automatique" 'dit "moteur 0 memoire 0 plugins 0" lire Un'
ok "binaire : refait" 'dit "rc 0" ecrire Un 1 768 0 && dit "moteur 1 memoire 768 plugins 0" lire Un'
head -c 300000 /dev/zero | tr '\0' a > "$C"; ok "trop gros : automatique" 'dit "moteur 0 memoire 0 plugins 0" lire Un'
ok "instance absente : écriture refusée" 'dit "rc -1" ecrire Rien 1 0 0 && [ ! -e "$L/instances/Rien" ]'
e ecrire Un 1 768 0 >/dev/null; cp "$C" "$O/avant"; chmod a-w "$L/instances/Un"
ok "dossier en lecture seule" 'dit "rc -1" ecrire Un 2 0 0 && cmp -s "$C" "$O/avant"'
chmod u+w "$L/instances/Un"

ok "moteurs permis" 'dit 110 permis 1.8.9 && dit 110 permis 1.16.5 && dit 111 permis 1.17 && dit 111 permis 1.21.11 && dit 111 permis 26.1.2'
ok "mémoire voisine" 'dit 768 memoire 0 1 && dit 2048 memoire 2048 1 && dit 0 memoire 768 -1 && dit 0 memoire 0 -1 && dit 1536 memoire 1100 1 && dit 1024 memoire 1100 -1 && dit 0 memoire 1100 0'
rm -f "$C"
ok "lignes automatiques" 'dit "1234 []" lignes Un 1.8.9 && dit "1234 []" lignes Un 1.21.1 && dit "1234 [-Dps4.gl=mesa]" lignes Un 1.21.2 && dit "1234 [-Dps4.gl=mesa]" lignes Un 26.1.2'
e ecrire Un 1 2048 0 >/dev/null
ok "lignes atelier" 'dit "2048 [-Dps4.gl=atelier]" lignes Un 1.21.11 && dit "2048 [-Dps4.gl=atelier]" lignes Un 1.17.1 && dit "2048 []" lignes Un 1.16.5'
e ecrire Un 2 0 0 >/dev/null
ok "lignes mesa" 'dit "1234 [-Dps4.gl=mesa]" lignes Un 1.17.1 && dit "1234 []" lignes Un 1.8.9'

neuf
ok "liste" 'dit "n 3 : autre=0 gnmscale=0 trois=1p" plugins Un'
ok "rien à appliquer, rien de touché" 'dit "rc 0 " appliquer Un && cmp -s "$I" "$O/origine" && [ ! -e "$B" ] && [ ! -e "$I.atelier.bak" ]'
ok "[default] non basculable" 'e basculer Un trois.prx | grep -q "rc -1 .*default" && dit "moteur 0 memoire 0 plugins 0" lire Un'
ok "plugin inconnu" 'e basculer Un ../x.prx | grep -q "rc -1"'
ok "basculer : choix propre, plugins.ini intact" 'dit "rc 0 " basculer Un autre.prx && cmp -s "$I" "$O/origine" && dit "n 3 : autre=1 gnmscale=0 trois=1p" plugins Un && dit "moteur 0 memoire 0 plugins 1" lire Un'
ok "autre instance inchangée" 'dit "n 3 : autre=0 gnmscale=0 trois=1p" plugins Deux'
ok "appliquer : à rouvrir" 'dit "rc 1 " appliquer Un && { cat "$O/origine"; printf "\n[MCPS00189]\n%s/autre.prx\n" $P; } | cmp -s - "$I" && [ -e "$B" ]'
ok "deuxième fois : déjà bon" 'dit "rc 0 " appliquer Un'
ok "général toujours affiché ailleurs" 'dit "n 3 : autre=0 gnmscale=0 trois=1p" plugins Deux && dit "rc 0 etat 1 " greffon'
ok "réécrire les réglages garde le choix" 'e ecrire Un 2 0 1 >/dev/null && dit "n 3 : autre=1 gnmscale=0 trois=1p" plugins Un'
ok "retour à l'état général, octet pour octet" 'dit "rc 1 " appliquer Deux && cmp -s "$I" "$O/origine" && [ ! -e "$B" ]'
ok "choix oublié au retour général" 'e ecrire Un 0 0 0 >/dev/null && ! grep -q actifs "$C" && e ecrire Un 0 0 1 >/dev/null && dit "n 3 : autre=0 gnmscale=0 trois=1p" plugins Un && dit "rc 0 " appliquer Un'

neuf; printf '\n[MCPS00189]\n; a moi\n%s/autre.prx ; garde\n/data/ailleurs/x.prx\n' $P >> "$I"
e basculer Un autre.prx >/dev/null; e basculer Un gnmscale.prx >/dev/null; e appliquer Un >/dev/null
ok "lignes étrangères de notre section gardées" 'grep -qx "; a moi" "$I" && grep -qx "/data/ailleurs/x.prx" "$I" && grep -qx "$P/gnmscale.prx" "$I" && [ "$(grep -c autre.prx "$I")" = 1 ]'
ok "état général rendu" 'dit "rc 1 " appliquer Deux && dit "n 3 : autre=1 gnmscale=0 trois=1p" plugins Deux && ! grep -q gnmscale "$I"'

neuf; e basculer Un autre.prx >/dev/null; e appliquer Un >/dev/null
ok "Paramètres pendant un choix propre : activer" 'dit "rc 0 etat 2 " greffon 1 && grep -qx gnmscale.prx "$B"'
ok "le général suit" 'dit "rc 1 " appliquer Deux && grep -qx "$P/gnmscale.prx" "$I" && ! grep -A3 MCPS "$I" | grep -q autre && [ ! -e "$B" ]'
ok "le choix propre reste propre" 'dit "rc 1 " appliquer Un && ! grep -q gnmscale "$I" && dit "rc 0 etat 2 " greffon'
ok "Paramètres : couper" 'dit "rc 0 etat 1 " greffon 0 && ! grep -q gnmscale "$B" && dit "rc 1 " appliquer Deux && cmp -s "$I" "$O/origine"'

neuf; e basculer Un autre.prx >/dev/null; chmod a-w "$D/data/GoldHEN"
ok "dossier GoldHEN en lecture seule" 'e appliquer Un | grep -q "rc -1" && cmp -s "$I" "$O/origine" && [ ! -e "$B" ]'
chmod u+w "$D/data/GoldHEN"
( trap '' XFSZ; ulimit -f 0; "$O/essai" "$L" "$D" appliquer Un >/dev/null 2>&1 ); ok "disque plein" 'cmp -s "$I" "$O/origine" && [ ! -e "$B" ]'
chmod a-w "$L/instances/Deux"; ok "choix impossible à enregistrer" 'e basculer Deux autre.prx | grep -q "rc -1"'; chmod u+w "$L/instances/Deux"
e appliquer Un >/dev/null; printf 'n importe quoi' > "$B"; cp "$I" "$O/avant"
ok "base abîmée : signalée, rien changé" 'e appliquer Deux | grep -q "rc -1" && cmp -s "$I" "$O/avant" && [ -e "$B.abime" ] && dit "rc 0 " appliquer Deux'
neuf; e basculer Un autre.prx >/dev/null; printf 'a\000b' > "$I"; cp "$I" "$O/avant"
ok "plugins.ini binaire" 'dit "n -1 :" plugins Un && e basculer Un autre.prx | grep -q "rc -1" && e appliquer Un | grep -q "rc -1" && cmp -s "$I" "$O/avant" && dit "rc 0 " appliquer Deux'
neuf; rm -rf "$D/data"; ok "rien d'installé" 'dit "n 0 :" plugins Un && dit "rc 0 " appliquer Un && [ ! -e "$D/data" ]'
neuf; rm "$I"; e basculer "Mon pack 2" autre.prx >/dev/null
ok "sans plugins.ini : créé puis vidé" 'dit "rc 1 " appliquer "Mon pack 2" && grep -qx "$P/autre.prx" "$I" && dit "rc 1 " appliquer Un && [ ! -s "$I" ]'
echo "$fautes faute(s)"; [ $fautes = 0 ]
