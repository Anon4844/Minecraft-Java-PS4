#!/usr/bin/env bash
# Atelier SSH dans ShadPS4 : connexion, fichiers, lancement du vrai jeu, plantage et
# reprise, refus d'une autre clé. Prérequis : build_ps4.sh, preparer_jeu.sh. ~70 s
cd "$(dirname "${BASH_SOURCE[0]}")/.."
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
export HOTE=127.0.0.1 CONNUS="$W/connus"
a() { timeout "${T:-15}" bash ps4/atelier.sh "$@" 2>&1; }
v() { if [ "$2" = 0 ]; then echo "atelier, $1 : PASS"; else echo "atelier, $1 : FAIL"; fi; }
pret() { for _ in $(seq 30); do sleep 0.7; T=3 a etat > /dev/null && return; done; return 1; }
RELANCE=1 SHOT="9 64" TIMEOUT=72 bash ps4/run_shadps4.sh atelier - > "$W/run.txt" 2>&1 &
RUN=$!
pret; v "connexion" $?
a jit > "$W/jit"; grep -q 'mprotect RX : MARCHE' "$W/jit"; v "essai JIT" $?
dd if=/dev/urandom of="$W/gros" bs=1M count=30 status=none
a envoyer "$W/gros" /data/mcps4 && a recevoir /data/mcps4/gros "$W/retour" && cmp -s "$W/gros" "$W/retour"; v "fichier aller-retour" $?
# connexion coupée pendant un transfert, dans les deux sens : l'atelier doit survivre
T=0.6 a recevoir /data/mcps4/gros "$W/coupe1"; T=0.6 a envoyer "$W/gros" /data/mcps4/coupe; sleep 1; a etat > /dev/null; v "connexion coupée en plein envoi" $?
E="$(ls -t build/ps4_{hotspot,jvm}/nouveau.elf 2>/dev/null | head -1)"; T=40 a version "$E" > "$W/version"; tail -2 "$W/version" >&2; grep -q "version en place" "$W/version" && a rm /data/mcps4/nouveau.elf; v "mise à jour vérifiée" $?
ssh-keygen -q -t ed25519 -N '' -f "$W/autre"
O=(-F /dev/null -p 2222 -o IdentityAgent=none -o BatchMode=yes -o UserKnownHostsFile="$W/connus" -o StrictHostKeyChecking=accept-new)
ssh "${O[@]}" -o IdentitiesOnly=yes -i "$W/autre" atelier@127.0.0.1 etat > "$W/refus" 2>&1; [ $? = 255 ] && grep -q 'Permission denied (publickey)' "$W/refus"; v "autre clé refusée" $?
a planter > /dev/null; sleep 1; pret && a avant | grep -q 'PLANTAGE : signal 11'; v "plantage noté et reprise" $?
sed 's|/app0/game|/data/mcps4/game|g' tests/ps4_java/jeu.args > "$W/jeu.args"
T=40 a envoyer build/ps4_java/game "$W/jeu.args" /data/mcps4; v "envoi du jeu" $?
a java /data/mcps4/jeu.args; sleep 25
a journal | grep -q 'Created: .*textures-atlas'; v "jeu lancé par SSH" $?
a ecran > "$W/image"; R=$?; [ $R = 0 ] && [ "$(stat -c %s "$W/image")" = 2764816 ]; v "image complète, connexion bien fermée" $?
n1=$(a etat | grep -a 'images montrees' | grep -o '[0-9]*'); sleep 2; n2=$(a etat | grep -a 'images montrees' | grep -o '[0-9]*')
[ "${n2:-0}" -gt "${n1:-0}" ]; v "SSH répond pendant le jeu ($n1 puis $n2 images)" $?
wait $RUN; ls build/ps4_run/atelier/*.png
