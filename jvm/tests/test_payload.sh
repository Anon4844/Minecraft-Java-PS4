#!/usr/bin/env bash
# Essais du payload SSH sur PC (rien ne va vers la console, ni vers le port 2222) :
#  1. « pc »   : la logique SSH compilée pour Linux, sur 127.0.0.1:22231 ;
#  2. « banc » : le vrai code PS4 (chargeur et image) exécuté sur un noyau simulé, 127.0.0.1:2223.
# Clé d'essai créée exprès dans build/payload/essai ; secret_ssh/ n'est pas lu.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
P="$ROOT/ps4/payload"; E="$ROOT/build/payload/essai"; BIN="$ROOT/tools/llvm/bin"
rm -rf "$E"; mkdir -p "$E/obj" "$E/data_pc" "$E/data_banc" "$E/gen"
SERVEUR=""; trap '[ -n "$SERVEUR" ] && kill "$SERVEUR" 2>/dev/null' EXIT
ssh-keygen -q -t ed25519 -N '' -C essai -f "$E/cle"; ssh-keygen -q -t ed25519 -N '' -C intrus -f "$E/mauvaise"
{ echo "static const unsigned char cle_autorisee[] = {"
  cut -d" " -f2 "$E/cle.pub" | base64 -d | od -An -v -tu1 | sed "s/  */,/g; s/^,//; s/\$/,/"; echo "};"; } > "$E/gen/cle_autorisee.h"

# 1 : compilation Linux
. "$P/sources.sh"
CF=(-O1 -g -w -D_GNU_SOURCE -DWOLFSSL_USER_SETTINGS -I"$P" -I"$ROOT/tools/wolfssl" -I"$ROOT/tools/wolfssh" -I"$E/gen"
    -DBOUCLE_LOCALE -DPORT=22231 -DDOSSIER="\"ssh_payload\"" -DRACINE="\".\"")   # relatifs : le chemin du projet a des espaces
pids=()
for f in "${SOURCES[@]}" "$P/essai/systeme_pc.c"; do
    while [ "$(jobs -rp | wc -l)" -ge 4 ]; do wait -n; done
    nice cc "${CF[@]}" -c "$f" -o "$E/obj/$(basename "$f" .c).o" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p" || exit 1; done
cc "$E"/obj/*.o -lpthread -o "$E/serveur_pc" || exit 1
# 2 : le payload réel avec la clé d'essai, et le banc qui le charge
CLE="$E/cle.pub" SORTIE="$E/ps4" bash "$P/construire.sh" || exit 1
"$BIN/clang" --target=x86_64-unknown-linux-gnu -DIMAGE="\"$E/ps4/serveur.strip.elf\"" -c "$P/image.S" -o "$E/image.o" || exit 1
cc -O1 -g -Wall -Wno-unused -DESSAI_PC -DPORT=2223 -I/usr/include "$P/essai/banc.c" "$P/depart.c" "$E/image.o" -lpthread -o "$E/banc" 2> "$E/banc.log" || { cat "$E/banc.log"; exit 1; }

echecs=0
ok() { if "${@:2}" > "$E/sortie.txt" 2>&1; then echo "  ok     $1"; else echo "  ECHEC  $1"; tail -5 "$E/sortie.txt"; echecs=$((echecs+1)); fi; }
non() { ! "$@"; }
# chemin entre guillemets DANS la valeur : ssh coupe sinon aux espaces et écrit hors du dossier
OPT=(-F /dev/null -o UserKnownHostsFile="\"$E/connues\"" -o StrictHostKeyChecking=accept-new -o IdentitiesOnly=yes -o IdentityAgent=none
     -o BatchMode=yes -o ConnectTimeout=10 -o LogLevel=ERROR)
s() { timeout 60 ssh "${OPT[@]}" -i "$E/cle" -p "$PORT" ps4@127.0.0.1 "$@"; }
copie() { timeout 60 scp -q "${OPT[@]}" -i "$E/cle" -P "$PORT" "$@"; }
lot() { timeout 60 sftp -q "${OPT[@]}" -i "$E/cle" -P "$PORT" -b - ps4@127.0.0.1; }
vivant() { kill -0 "$SERVEUR" && s etat >/dev/null; }

essais() {      # $1 : nom ; D : dossier vu par le client ; R : le même dossier sur le PC
    echo "== $1 (port $PORT)"
    head -c 20000000 /dev/urandom > "$E/gros"; : > "$E/vide"; rm -f "$E/connues"
    ok "connexion et etat" s etat
    ok "aide" s aide
    s etat | sed 's/^/           | /'
    ok "mauvaise cle refusee" non timeout 30 ssh "${OPT[@]}" -i "$E/mauvaise" -p "$PORT" ps4@127.0.0.1 etat
    ok "mot de passe refuse" non timeout 30 ssh "${OPT[@]}" -o PubkeyAuthentication=no -p "$PORT" ps4@127.0.0.1 etat
    ok "deuxieme connexion de suite" s etat
    ok "mkdir" s mkdir "$D/d"
    ok "scp aller 20 Mo" copie "$E/gros" "ps4@127.0.0.1:$D/d/gros"
    ok "fichier recu identique" cmp "$E/gros" "$R/d/gros"
    ok "scp retour" copie "ps4@127.0.0.1:$D/d/gros" "$E/retour"
    ok "retour identique" cmp "$E/gros" "$E/retour"
    rm -f "$E/retour"
    ok "sftp aller-retour, nom avec espace" lot <<FIN
put "$E/gros" "$D/d/avec espace"
ls -l $D/d
get "$D/d/avec espace" "$E/retour"
FIN
    ok "sftp identique" cmp "$E/gros" "$E/retour"
    ok "fichier vide" copie "$E/vide" "ps4@127.0.0.1:$D/d/vide"
    ok "ls" sh -c "$(declare -p OPT | sed 's/declare -a //'); timeout 30 ssh \"\${OPT[@]}\" -i '$E/cle' -p $PORT ps4@127.0.0.1 ls '$D/d' | grep -q '20000000 gros'"
    s cat "$D/d/gros" > "$E/cat"
    ok "cat identique" cmp "$E/gros" "$E/cat"
    ok "mv avec guillemets" s "mv '$D/d/avec espace' $D/d/renomme"
    ok "rm" s rm "$D/d/renomme"
    ok "rm d'un absent : code d'erreur" non s rm "$D/d/absent"
    ok "commande inconnue : code d'erreur" non s nimporte
    # coupures en plein transfert : le client est tue pendant que le serveur envoie, puis recoit
    for i in 1 2 3; do
        ( s cat "$D/d/gros" | head -c 1000 >/dev/null ) 2>/dev/null
        timeout -s KILL 0.$((i+2)) ssh "${OPT[@]}" -i "$E/cle" -p "$PORT" ps4@127.0.0.1 cat "$D/d/gros" 2>/dev/null | (sleep 1; head -c 1 >/dev/null)
        timeout -s KILL 0.$((i+2)) scp -q -l 8000 "${OPT[@]}" -i "$E/cle" -P "$PORT" "$E/gros" "ps4@127.0.0.1:$D/d/coupe" 2>/dev/null
        timeout -s KILL 0.$((i+2)) scp -q -l 8000 "${OPT[@]}" -i "$E/cle" -P "$PORT" "ps4@127.0.0.1:$D/d/gros" "$E/coupe" 2>/dev/null
    done
    sleep 6
    ok "serveur vivant apres 12 coupures" vivant
    ok "transfert intact apres coupures" copie "ps4@127.0.0.1:$D/d/gros" "$E/retour"
    ok "identique" cmp "$E/gros" "$E/retour"
    # quatre connexions muettes occupent toutes les places, puis les liberent
    for i in 1 2 3 4; do exec {m}<>/dev/tcp/127.0.0.1/$PORT; muets+=($m); done
    for m in "${muets[@]}"; do exec {m}>&-; done; muets=(); sleep 6
    ok "places liberees apres des connexions muettes" s etat
    s rm "$D/d/gros"; s rm "$D/d/coupe"; s rm "$D/d/vide"
    ok "rmdir" s rmdir "$D/d"
    ok "dossier disparu" test ! -e "$R/d"
}
muets=()
attendre() { for i in $(seq 100); do grep -qE "$1" "$2" 2>/dev/null && return 0; sleep 0.1; done; return 1; }

# --- 1 : logique sur PC ---
PORT=22231; D="."; R="$E/data_pc"; cd "$R" || exit 1
"$E/serveur_pc" 2> "$E/serveur_pc.log" & SERVEUR=$!
attendre '^pret' "$E/serveur_pc.log" || { echo "ECHEC demarrage"; cat "$E/serveur_pc.log"; exit 1; }
essais "logique compilee pour Linux"
ok "deuxieme exemplaire refuse" non timeout 10 "$E/serveur_pc"
cp "$E/sortie.txt" "$E/second.txt"
ok "et dit pourquoi" grep -q "deja en marche" "$E/second.txt"
ok "arreter" s arreter
ok "le serveur se termine" timeout 10 tail --pid="$SERVEUR" -f /dev/null
SERVEUR=""
ok "port ferme ensuite" non s etat

# --- 2 : vrai code PS4 sur noyau simulé ---
PORT=2223; D="/data"; R="$E/data_banc"; cd "$E"
"$E/banc" "$E/data_banc" 2> "$E/banc.log" & SERVEUR=$!
attendre 'charger : ' "$E/banc.log"
ok "chargement du payload" grep -q "charger : 0" "$E/banc.log"
essais "payload PS4 sur noyau simule"
ok "tourne (faux processus)" sh -c "grep -q 'oui, pid 4242' <<< \"$(s tourne)\""
ok "lancer : indisponible ici, sans plantage" non s lancer
ok "deuxieme exemplaire refuse" non timeout 10 "$E/banc" "$E/data_banc"
cp "$E/sortie.txt" "$E/second.txt"
ok "et le dit a l'ecran" grep -q "deja en marche" "$E/second.txt"
ok "serveur toujours la" vivant
ok "arreter" s arreter
ok "le banc se termine" timeout 10 tail --pid="$SERVEUR" -f /dev/null
SERVEUR=""
ok "relance apres arret" sh -c "'$E/banc' '$E/data_banc' 2>'$E/banc2.log' & p=\$!; sleep 1; grep -q 'charger : 0' '$E/banc2.log'; r=\$?; kill \$p; exit \$r"

echo; echo "echecs : $echecs"
[ "$echecs" = 0 ]
