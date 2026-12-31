#!/usr/bin/env bash
# Fabrique build/release/, à publier tel quel comme « release » GitHub dont le tag est la version (v01.01) :
# maj.txt (manifeste), maj.sig (sa signature) et les fichiers compressés. Prérequis : ps4/build_pkg.sh, avec le même
# numéro dans ps4/lanceur/version.h. La clé privée reste dans secret_ssh/maj/.
# Variante publique (celle qui se publie) : ENTREE=build/public, après PUBLIC=1 bash ps4/build_pkg.sh.
# Essais : ENTREE, SORTIE et CLE remplacent build, build/release et la clé.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
ENTREE="${ENTREE:-$ROOT/build}"; SORTIE="${SORTIE:-$ROOT/build/release}"; CLE="${CLE:-$ROOT/secret_ssh/maj/cle.pem}"
V="${VERSION:-$(sed -n 's/^#define VERSION_LANCEUR "\(.*\)"$/\1/p' "$ROOT/ps4/lanceur/version.h")}"
non() { echo "ECHEC : $*" >&2; exit 1; }
[ -n "$V" ] || non "version introuvable"
[ -r "$CLE" ] || non "clé privée absente"
if [ "$CLE" = "$ROOT/secret_ssh/maj/cle.pem" ]; then      # la clé doit être celle que le launcher connaît
    a="$(openssl pkey -in "$CLE" -pubout -outform DER | tail -c 32 | od -An -v -tu1 | tr -d ' \n')"
    b="$(grep '^    ' "$ROOT/ps4/lanceur/maj_cle.h" | tr -dc '0-9')"
    [ "$a" = "$b" ] || non "la clé ne correspond pas à ps4/lanceur/maj_cle.h"
fi
P="$ENTREE/pkg_maj/nouveau.elf"
[ -f "$P" ] || non "$P absent : lancer ps4/build_pkg.sh"
grep -aqF "MCPS4-VERSION:$V;" "$P" || non "le programme construit n'est pas en version $V : relancer le moteur puis build_pkg.sh"
# variante d'essai (wolfSSL, wolfSSH) : non distribuable ; la publication se fait avec ENTREE=build/public
! grep -aqF "Atelier pret : " "$P" || echo "ATTENTION : $P contient l'atelier SSH, ne pas le publier (build_pkg.sh avec PUBLIC=1, puis ENTREE=build/public)" >&2
# Une fonction que le paquet installé n'a pas doit être facultative (weak), sinon la mise à jour peut être refusée au chargement.
m="$("$ROOT/tools/llvm/bin/llvm-nm" -D --undefined-only "$P" 2>/dev/null | awk '$1=="U"{print $2}' | sort -u | grep -vxFf "$ROOT/ps4/lanceur/imports_0100.txt" | tr '\n' ' ' || true)"
[ -z "$m" ] || non "fonctions absentes du paquet 01.00 : $m"
rm -rf "$SORTIE"; mkdir -p "$SORTIE"
M="$SORTIE/maj.txt"; printf 'mcps4-maj 1\nversion %s\n' "$V" > "$M"
ajouter() {     # fichier, destination
    local n; n="$(basename "$2")"
    grep -qF "\"$2\"" "$ROOT/ps4/lanceur/bascule.h" || non "$2 n'est pas dans la liste de bascule.h"
    [ -s "$1" ] || non "$1 absent"
    printf 'fichier %s %s %s %s\n' "$n" "$(stat -c %s "$1")" "$(sha256sum "$1" | cut -d' ' -f1)" "$2" >> "$M"
    gzip -9 -n -c "$1" > "$SORTIE/$n.gz"
}
ajouter "$P" nouveau.elf
for n in 17 17m 21 21m 25 25m; do ajouter "$ENTREE/pkg/java$n.elf" "java$n.elf"; done
for j in "$ENTREE"/pkg/lanceur/*.jar; do case "$j" in */ps4-fils*) continue;; esac; ajouter "$j" "launcher/ps4/$(basename "$j")"; done
openssl pkeyutl -sign -rawin -inkey "$CLE" -in "$M" -out "$SORTIE/maj.sig"
echo "OK : $SORTIE, version $V ($(du -sm "$SORTIE" | cut -f1) Mo). Publier TOUS ses fichiers dans une release de tag v$V."
