#!/usr/bin/env bash
# Vérification Ed25519 de la variante publique -> build/lanceur_essais/signature
set -eu; cd "$(dirname "$0")/../.."; O=build/lanceur_essais/signature; rm -rf "$O"; mkdir -p "$O"
gcc -O2 -g -Wall -D_GNU_SOURCE -fsanitize=address,undefined -Ips4/lanceur -Itools/tweetnacl tests/signature/essai.c ps4/lanceur/signature.c -x c -w tools/tweetnacl/tweetnacl.c -o "$O/essai"
"$O/essai" tests/signature/rfc8032.txt
# des messages quelconques signés par openssl, comme signer_maj.sh
openssl genpkey -algorithm ed25519 -out "$O/cle.pem"; openssl pkey -in "$O/cle.pem" -pubout -outform DER | tail -c 32 > "$O/pub"
for n in 1 111 112 127 128 4000 16384; do
    head -c $n /dev/urandom > "$O/m"; openssl pkeyutl -sign -rawin -inkey "$O/cle.pem" -in "$O/m" -out "$O/sig"
    "$O/essai" "$O/pub" "$O/m" "$O/sig" || { echo "FAUTE openssl, $n octets"; exit 1; }
done
echo "ok    signatures d'openssl"
