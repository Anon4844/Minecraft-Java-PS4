#!/usr/bin/env bash
# Commandes à la manette sur une vraie console : joue un parcours et prend une image à chaque « dire ». console.sh ARGS PAD [DOSSIER_DES_MONDES]   (HOTE)
# Images et journal : build/ps4_run/commandes/
cd "$(dirname "$0")/../.."; mkdir -p build/ps4_run; exec 9> "build/ps4_run/essai_$HOTE.verrou"; flock -n 9 || { echo "un essai tourne deja sur $HOTE"; exit 1; }      # deux à la fois : le premier fini relançait la console sous le second
O=${SORTIE:-build/ps4_run/commandes}; rm -rf "$O"; mkdir -p "$O"; a() { timeout 30 bash ps4/atelier.sh "$@" 2>/dev/null; }
sed 's/^\(dire .*\)/\1\nattendre 7000/' "$2" > "$O/essai.pad"; sed 's|/launcher/nuit/ps4/|/launcher/ps4/|g; /^-Xlog/d'"${CHANGER:+; $CHANGER}" "$1" > "$O/essai.args"
a envoyer "$O/essai.args" "$O/essai.pad" /data/mcps4 > /dev/null || { echo "envoi rate"; exit 1; }
[ -z "${3:-}" ] || a mv "$3" "$3_$(date +%d%H%M%S)" > /dev/null
# le journal d'un Atelier au repos est ouvert : l'effacer le perdrait. Seul celui d'une partie passée gêne.
a recevoir /data/mcps4/journal.txt "$O/journal.txt" > /dev/null; grep -aq "manette: " "$O/journal.txt" 2>/dev/null && a rm /data/mcps4/journal.txt > /dev/null; rm -f "$O/journal.txt"
a java /data/mcps4/essai.args > /dev/null; vus=; fin=$(($(date +%s)+${DUREE:-400}))
while [ $(date +%s) -lt $fin ]; do sleep 1; a recevoir /data/mcps4/journal.txt "$O/journal.txt" > /dev/null
  m=$(grep -ao 'manette: [a-z0-9_]*, image' "$O/journal.txt" | tail -1 | cut -d' ' -f2 | tr -d ,); [ -n "$m" ] && [ "$m" != "$vus" ] && { a image "$O/$m.png" > /dev/null; vus=$m; echo "$m"; }
  [ "$m" = "${FIN:-fin}" ] && break; grep -aqE 'Game crashed|fatal error has been' "$O/journal.txt" && { echo PLANTE; break; }
  n=$((n+1)); [ $((n%15)) = 0 ] && a etat | grep -q 'java pas lance' && { a recevoir /data/mcps4/journal.1.txt "$O/journal.txt" > /dev/null; echo "JEU ARRETE"; exit 1; }; done
[ -n "${GARDER:-}" ] || a relancer > /dev/null
