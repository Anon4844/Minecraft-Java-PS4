#!/usr/bin/env bash
# Essais de https.c sur PC, hors ligne : autorité d'essai et serveurs « openssl s_server » sur le port 443, dans un espace
# réseau à part (unshare). PUBLIC=1 : couche Mbed TLS. -> build/lanceur_essais/https
set -u; cd "$(dirname "$0")/../.."; R="$PWD"
[ -n "${DEDANS:-}" ] || DEDANS=1 exec unshare -rn bash "$R/tests/https/lancer.sh"
ip link set lo up
if [ "${PUBLIC:-}" = 1 ]; then P=build/lanceur_pc_public; LIB="$P/mbed.a"; M=tools/mbedtls; C=(-DPUBLIC -DMBEDTLS_USER_CONFIG_FILE='"mbed_config.h"' -I"$M/include")
else P=build/lanceur_pc; LIB="$P/wolf.a"; C=(-DWOLFSSL_USER_SETTINGS -Ips4/ssh -Itools/wolfssl); fi
[ -e "$LIB" ] || bash ps4/lanceur/pc.sh || exit 1
O="$R/build/lanceur_essais/https"; rm -rf "$O"; mkdir -p "$O/www"; cd "$O"
cle() { openssl genpkey -quiet -algorithm RSA -pkeyopt rsa_keygen_bits:2048 -out "$1.cle"; }
ca() {      # nom, signataire (- : lui-même)
    local s=(); [ "$2" = - ] || s=(-CA "$2.pem" -CAkey "$2.cle"); cle "$1"
    openssl req -x509 -new -key "$1.cle" -subj "/CN=$1" -days 30 "${s[@]}" -addext basicConstraints=critical,CA:TRUE -addext keyUsage=critical,keyCertSign -out "$1.pem"
}
feuille() {     # fichier, autorité, nom, options en plus
    local f="$1" a="$2" n="$3"; shift 3; cle "$f"
    local d=(-days 20); [ $# = 0 ] || d=("$@")
    openssl req -x509 -new -key "$f.cle" -subj "/CN=$n" -CA "$a.pem" -CAkey "$a.cle" "${d[@]}" -addext "subjectAltName=DNS:$n" -addext basicConstraints=CA:FALSE -out "$f.pem"
}
ca racine -; ca inconnue -; ca inter racine
feuille bon racine localhost
feuille nom racine autre.example
feuille perime racine localhost -not_before 20200101000000Z -not_after 20200201000000Z
feuille futur racine localhost -not_before 20400101000000Z -not_after 20400201000000Z
feuille etranger inconnue localhost
feuille chaine inter localhost
cle seul; openssl req -x509 -new -key seul.cle -subj /CN=localhost -addext subjectAltName=DNS:localhost -days 20 -out seul.pem
openssl ecparam -name prime256v1 -genkey -noout -out ec.cle; openssl req -x509 -new -key ec.cle -subj /CN=localhost -CA racine.pem -CAkey racine.cle -days 20 -addext subjectAltName=DNS:localhost -out ec.pem
cd "$R"; RACINES="$O/racine.pem" bash ps4/lanceur/racines.sh "$O/racines.h"
gcc -O2 -g -Wall -D_GNU_SOURCE "${C[@]}" -I"$O" -Ips4/lanceur tests/https/essai.c ps4/lanceur/https.c ps4/lanceur/langues.c "$LIB" -lpthread -o "$O/essai" || exit 1
head -c 5000000 /dev/urandom > "$O/www/gros"
{ printf 'HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n'; printf '5\r\nbonne\r\n6\r\n annee\r\n0\r\n\r\n'; } > "$O/www/morceaux"
fautes=0; S=
servir() {      # certificat, options du serveur
    local c="$1"; shift; [ -z "$S" ] || { kill "$S"; wait "$S" 2>/dev/null; }
    (cd "$O/www" && exec openssl s_server -accept 127.0.0.1:443 -cert "../$c.pem" -key "../$c.cle" -quiet "$@") > "$O/serveur.txt" 2>&1 < <(sleep 60) & S=$!
    for i in $(seq 50); do (: < /dev/tcp/127.0.0.1/443) 2>/dev/null && break; sleep .1; done
}
ok() {          # nom, motif attendu, adresse
    local r; r="$("$O/essai" "${3:-https://localhost/gros}" 2>/dev/null)"
    if [[ "$r" == $2 ]]; then echo "ok    $1 : $r"; else echo "FAUTE $1 : $r"; fautes=$((fautes + 1)); fi
}
servir bon -WWW; ok "bon certificat" "200 5000000 *"
ok "nom demandé différent du certificat (adresse IP)" "-1 *refusee*" https://127.0.0.1/gros
a="$("$O/essai" https://localhost/gros 2>/dev/null)"; r="$("$O/essai" -f 6 https://localhost/gros https://localhost/gros 2>/dev/null | grep -cxF "$a")"
if [ "$r" = 12 ]; then echo "ok    6 fils, 12 téléchargements identiques"; else echo "FAUTE fils : $r / 12"; fautes=$((fautes + 1)); fi
servir bon -WWW -tls1_2; ok "TLS 1.2 seul" "200 5000000 *"
servir bon -WWW -tls1_3; ok "TLS 1.3 seul" "200 5000000 *"
servir ec -WWW; ok "certificat ECDSA" "200 5000000 *"
servir chaine -WWW -cert_chain "$O/inter.pem"; ok "autorité intermédiaire" "200 5000000 *"
servir chaine -WWW; ok "autorité intermédiaire non fournie" "-1 *refusee*"
servir nom -WWW -servername localhost -cert2 "$O/bon.pem" -key2 "$O/bon.cle"; ok "nom envoyé au serveur (SNI)" "200 5000000 *"
servir bon -HTTP; ok "réponse en morceaux" "200 11 *" https://localhost/morceaux
for c in "nom:mauvais nom d'hôte" "perime:certificat périmé" "futur:certificat pas encore valable" "etranger:autorité inconnue" "seul:certificat auto-signé"; do
    servir "${c%%:*}" -WWW; ok "${c#*:}" "-1 *refusee*"
done
servir bon -WWW -tls1_1 -cipher 'DEFAULT:@SECLEVEL=0'; ok "TLS 1.1 refusé" "-1 *refusee*"
ok "adresse non chiffrée" "-1 adresse refusee" http://localhost/gros
servir bon; SECONDS=0; ok "serveur muet : abandon après le délai" "-1 *interrompue*"
if [ $SECONDS -ge 19 ] && [ $SECONDS -le 25 ]; then echo "ok    délai de $SECONDS s"; else echo "FAUTE délai : $SECONDS s"; fautes=$((fautes + 1)); fi
kill "$S" 2>/dev/null
echo "$fautes faute(s)"; [ $fautes = 0 ]
