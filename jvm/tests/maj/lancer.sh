#!/usr/bin/env bash
# Essais des mises à jour sur PC, dans build/lanceur_essais/maj : faux réseau, clé d'essai, coupures à chaque pas.
set -u; cd "$(dirname "$0")/../.."; R="$PWD"; O="$R/build/lanceur_essais/maj"; rm -rf "$O"; mkdir -p "$O/inc"      # PUBLIC=1 : variante publique
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib; W=tools/wolfssl
if [ "${PUBLIC:-}" = 1 ]; then
    P=build/lanceur_pc_public; LIB="$P/mbed.a"; M=tools/mbedtls
    C=(-DPUBLIC -DMBEDTLS_USER_CONFIG_FILE='"mbed_config.h"' -I"$M/include" -Itools/tweetnacl); S=(ps4/lanceur/signature.c tools/tweetnacl/tweetnacl.c)
else P=build/lanceur_pc; LIB="$P/wolf.a"; C=(-DWOLFSSL_USER_SETTINGS -Ips4/ssh -I"$W"); S=(); fi
[ -e "$LIB" ] || bash ps4/lanceur/pc.sh || exit 1
for k in cle autre; do openssl genpkey -algorithm ed25519 -out "$O/$k.pem"; done
{ echo "static const unsigned char maj_cle[32] = {"; openssl pkey -in "$O/cle.pem" -pubout -outform DER | tail -c 32 | od -An -v -tu1 | sed 's/  */ /g; s/^ //; s/ /, /g; s/$/,/'; echo "};"; } > "$O/inc/cle_essai.h"
# le vrai code de démarrage du chargeur, /app0 remplacé par un dossier local
sed -n '/^static int copierVers/,$p' ps4/ssh/chargeur.c | sed '/^\/\* options : fichier/,$d' | sed 's|"/app0/|"app/|g' > "$O/inc/demarrage.h"
cc -g -Wall -Wno-unused-result -Wno-format-truncation -D_GNU_SOURCE "${C[@]}" -DVERSION_LANCEUR='"01.00"' -DATELIER='"data"' -DMAJ_CLE='"cle_essai.h"' -DMAJ_PLACE=placeEssai \
    "-DBASCULE_COUPURE()=coupure()" -include tests/maj/coupure.h -Ips4/lanceur -I"$O/inc" -I"$Z" \
    tests/maj/essai.c ps4/lanceur/{maj,json,langues}.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil}.c "${S[@]}" "$LIB" -lpthread -lm -o "$O/essai" || exit 1
fautes=0; ok() { if eval "$2"; then echo "ok    $1"; else echo "FAUTE $1"; fautes=$((fautes + 1)); sed 's/^/      /' "$O/sortie" | tail -12; fi; }
e() { (cd "$O/c" && "$O/essai" "$@") > "$O/sortie" 2>&1; }
a_() { grep -q "$1" "$O/sortie"; }
JARS="ps4.jar lwjgl-3.2.2.jar zipfs.jar"; MOTEURS="java17 java17m java21 java21m java25 java25m"
# une publication : version, dossier, clé, et le début du programme
publier() {
    local v="$1" s="$2" cle="${3:-$O/cle.pem}" prog="${4:-NEUF}" E="$O/entree"
    rm -rf "$E"; mkdir -p "$E/pkg/lanceur" "$E/pkg_maj"
    { echo "$prog $v"; echo "MCPS4-VERSION:$v;"; head -c 300000 /dev/urandom; } > "$E/pkg_maj/nouveau.elf"
    for m in $MOTEURS; do echo "$m moteur d'origine" > "$E/pkg/$m.elf"; done
    echo "java17 $v" > "$E/pkg/java17.elf"; head -c 100000 /dev/urandom >> "$E/pkg/java17.elf"
    for j in $JARS; do echo "$j origine" > "$E/pkg/lanceur/$j"; done; echo "ps4 $v" > "$E/pkg/lanceur/ps4.jar"
    ENTREE="$E" SORTIE="$s" CLE="$cle" VERSION="$v" bash ps4/lanceur/signer_maj.sh > "$O/signer.txt" 2>&1 || { cat "$O/signer.txt"; exit 1; }
    index "$s" "v$v"
}
index() {   # la réponse de l'API, d'après les fichiers
    local s="$1" f v=""; { printf '{"tag_name":"%s","body":"## Nouveautés\\n* manette\\n* **écran** partagé","assets":[' "$2"
      for f in "$s"/maj.txt "$s"/maj.sig "$s"/*.gz; do printf '%s{"url":"https://api.github.com/repos/Anon4844/Minecraft-Java-PS4/releases/assets/%s","name":"%s","size":%s,"browser_download_url":"https://github.com/Anon4844/Minecraft-Java-PS4/releases/download/%s/%s"}' "$v" "${f##*/}" "${f##*/}" "$(stat -c %s "$f")" "$2" "${f##*/}"; v=,; done
      echo ']}'; } > "$s/latest.json"
}
signer_a_la_main() { openssl pkeyutl -sign -rawin -inkey "$O/cle.pem" -in "$1/maj.txt" -out "$1/maj.sig"; index "$1" v01.01; }
# la console : PKG 01.00 installé, une ancienne version d'essai de java17 et les jars en place
console() {
    rm -rf "$O/c"; mkdir -p "$O/c/data/launcher/ps4" "$O/c/app/lanceur"; cd "$O/c"
    for m in $MOTEURS; do echo "$m moteur d'origine" > app/$m.elf; done
    for j in $JARS; do echo "$j origine" > app/lanceur/$j; cp app/lanceur/$j data/launcher/ps4/; done
    { echo marque-0100; echo $JARS | tr ' ' '\n'; } > app/paquet.txt; cp app/paquet.txt data/paquet.txt; cd "$R"
}
etat() { (cd "$O/c/data" && find . -type f ! -path './maj/*' ! -name paquet.txt ! -name '*.essai' -print0 | sort -z | xargs -0 sha1sum); }
export SERVEUR="$O/serveur"
publier 01.01 "$SERVEUR"

console; etat > "$O/vieux"
HORSLIGNE=1 e chercher; ok "hors ligne : rien, sans erreur" 'a_ "^etat 0 version  taille 0 ratee 0 erreur $"'
mkdir -p "$O/vide"; SERVEUR="$O/vide" e chercher; ok "404 (dépôt privé) : rien, sans erreur" 'a_ "^etat 0 .*erreur $" && ! a_ "^maj:"'
e chercher; ok "version disponible" 'a_ "^etat 1 version 01.01"'
ok "rien n'est écrit par une simple vérification" 'etat | cmp -s - "$O/vieux" && [ ! -e "$O/c/data/maj" ]'
e installer; ok "téléchargée, vérifiée, prête" 'a_ "^etat 3 version 01.01" && [ -e "$O/c/data/maj/etat" ]'
ok "rien de remplacé avant le redémarrage" 'etat | cmp -s - "$O/vieux"'
ok "fichiers inchangés non retéléchargés" '! a_ "demande zipfs.jar.gz" && ! a_ "demande java21.elf.gz" && a_ "demande java17.elf.gz" && a_ "demande ps4.jar.gz"'
e chercher; ok "au lancement suivant : toujours prête" 'a_ "^etat 3 version 01.01"'
cp -a "$O/c" "$O/pret"
e demarrer; ok "démarrage : la nouvelle version est chargée" 'a_ "^charge NEUF 01.01"'
etat > "$O/neuf"
ok "programme, moteur, jar et version en place" 'grep -q "NEUF 01.01" "$O/c/data/nouveau.elf" && grep -q "java17 01.01" "$O/c/data/java17.elf" && grep -q "ps4 01.01" "$O/c/data/launcher/ps4/ps4.jar" && [ "$(cat "$O/c/data/maj_version")" = 01.01 ]'
cp -a "$O/c" "$O/essai_en_cours"
e confirmer 01.00; ok "l'ancien programme ne confirme pas" '[ -e "$O/c/data/maj/etat" ]'
e confirmer; ok "confirmée" '[ ! -e "$O/c/data/maj/etat" ] && [ ! -e "$O/c/data/nouveau.essai" ]'
e demarrer; ok "démarrage suivant : toujours elle" 'a_ "^charge NEUF 01.01" && etat | cmp -s - "$O/neuf"'
rm -rf "$O/c"; cp -a "$O/essai_en_cours" "$O/c"; e demarrer; ok "pas confirmée (plantage) : tout revient, moteurs et jars compris" 'a_ "^charge PKG" && etat | cmp -s - "$O/vieux" && [ "$(cat "$O/c/data/maj/echec")" = 01.01 ]'
e chercher; ok "version ratée : signalée, pas installée d'office" 'a_ "ratee 1"'; e auto; ok "  (installation d'office)" 'a_ "^etat 1 "'
e installer; ok "installation demandée à la main possible" 'a_ "^etat 3 "'
console; e auto; ok "installation d'office" 'a_ "^occupe 0" && a_ "^etat 3 version 01.01"'
rm -rf "$O/c"; cp -a "$O/pret" "$O/c"; echo "moteur x" > "$O/c/data/suite.txt"; e demarrer; ok "relance d'un moteur : la mise à jour attend" 'a_ "^charge PKG" && etat | grep -vq nouveau.elf && grep -q "^pret" "$O/c/data/maj/etat"'

# dépôt encore privé : jeton de lecture dans maj_jeton.txt
J=github_pat_ESSAI0123456789abcdef
console; PRIVE=$J e chercher; ok "dépôt privé sans jeton : rien" 'a_ "^etat 0 .*erreur $"'
console; echo "$J" > "$O/c/data/maj_jeton.txt"; PRIVE=$J e installer; ok "dépôt privé avec jeton : installée" 'a_ "^etat 3 version 01.01"'
ok "  le jeton n'est écrit nulle part" '! a_ "$J" && [ "$(grep -rl "$J" "$O/c" | wc -l)" = 1 ]'
console; echo "${J}x" > "$O/c/data/maj_jeton.txt"; PRIVE=$J e chercher; ok "mauvais jeton : rien, sans erreur" 'a_ "^etat 0 .*erreur $"'
e installer; ok "jeton périmé, dépôt devenu public : installée quand même" 'a_ "^etat 3 version 01.01"'
console; printf "a b\r\nHost: x" > "$O/c/data/maj_jeton.txt"; e chercher; ok "jeton illisible ignoré" 'a_ "^etat 1 version 01.01"'

# refus
console; mkdir -p "$O/s"
refus() { SERVEUR="$O/s" e installer; ok "$1" 'a_ "^etat 0 " && [ ! -e "$O/c/data/maj/etat" ] && etat | cmp -s - "$O/vieux"'; }
publier 01.01 "$O/s" "$O/autre.pem"; refus "signature d'une autre clé"
publier 01.01 "$O/s"; sed -i 's/java17.elf$/java21.elf/' "$O/s/maj.txt"; index "$O/s" v01.01; refus "manifeste modifié après signature"
publier 01.01 "$O/s"; head -c 32 "$O/s/maj.sig" > "$O/s/x"; mv "$O/s/x" "$O/s/maj.sig"; index "$O/s" v01.01; refus "signature tronquée"
publier 01.00 "$O/s"; refus "version égale"
publier 00.90 "$O/s"; refus "version plus ancienne"
publier 00.90 "$O/s"; index "$O/s" v09.00; refus "vieux manifeste signé sous un tag récent"
for d in ../x launcher/ps4/../../x /data/GoldHEN/plugins.ini maj_version ssh.actif launcher/ps4/autre.jar; do
    publier 01.01 "$O/s"; sed -i "s|nouveau.elf\$|nouveau.elf|; s|\(fichier java17.elf [0-9]* [0-9a-f]*\) java17.elf|\1 $d|" "$O/s/maj.txt"; signer_a_la_main "$O/s"; refus "chemin interdit $d"
done
publier 01.01 "$O/s"; sed -i 's|https://github.com/Anon4844/|https://example.com/x/|g' "$O/s/latest.json"; refus "fichiers servis hors du dépôt"
rate() { SERVEUR="$O/s" e installer; ok "$1" 'a_ "^etat 1 .*erreur ." && [ ! -e "$O/c/data/maj/etat" ] && etat | cmp -s - "$O/vieux"'; }
publier 01.01 "$O/s"; truncate -s -20 "$O/s/nouveau.elf.gz"; console; rate "fichier tronqué"
publier 01.01 "$O/s"; n=$(stat -c %s "$O/entree/pkg/java17.elf"); head -c $n /dev/urandom | gzip -n > "$O/s/java17.elf.gz"; console; rate "somme fausse"
publier 01.01 "$O/s"; { cat "$O/entree/pkg/lanceur/ps4.jar"; head -c 5000000 /dev/zero; } | gzip -n > "$O/s/ps4.jar.gz"; console; rate "fichier qui dépasse la taille annoncée"
publier 01.01 "$O/s"; echo pas-du-gzip > "$O/s/ps4.jar.gz"; console; rate "fichier non compressé"
console; COUPE_RESEAU=java17.elf.gz e installer; ok "réseau coupé en route" 'a_ "^etat 1 .*erreur ." && [ ! -e "$O/c/data/maj/etat" ]'
e installer; ok "reprise : ce qui était reçu est gardé" 'a_ "^etat 3 " && ! a_ "demande nouveau.elf.gz" && a_ "demande java17.elf.gz"'
console; LIBRE=1000000 e installer; ok "disque plein, vu d'avance" 'a_ "Pas assez de place" && ! a_ "demande nouveau.elf.gz"'
console; (cd "$O/c" && trap '' XFSZ && ulimit -f 100 && "$O/essai" installer > ../sortie 2>&1); ok "disque plein pendant l'écriture" 'a_ "^etat 1 .*criture" && [ ! -e "$O/c/data/maj/etat" ] && etat | cmp -s - "$O/vieux"'
console; SERVEUR="$O/serveur" LIBRE=-1 e installer; ok "place inconnue : on essaie" 'a_ "^etat 3 "'

# coupures de courant : à chaque pas, on retrouve une version entière
serie() {   # nom, point de départ
    local n=0 rc mauvais=0 neufs=0 vieux=0
    while :; do
        n=$((n + 1)); rm -rf "$O/c"; cp -a "$2" "$O/c"
        COUPE=$n e demarrer; rc=$?
        e demarrer
        if etat | cmp -s - "$O/neuf"; then a_ "^charge NEUF" || mauvais=1; neufs=$((neufs + 1))
        elif etat | cmp -s - "$O/vieux"; then a_ "^charge PKG" || mauvais=1; vieux=$((vieux + 1))
        else mauvais=1; echo "      coupure $n : mélange"; fi
        [ $rc = 99 ] || break
    done
    ok "$1 : $n essais, coupure à chaque pas ($neufs fois la nouvelle, $vieux l'ancienne)" '[ $mauvais = 0 ] && [ $n -gt 5 ]'
}
serie "mise en place" "$O/pret"
serie "retour en arrière" "$O/essai_en_cours"
n=0; mauvais=0
while :; do     # coupure pendant l'écriture du journal, à la fin du téléchargement
    n=$((n + 1)); console; COUPE=$n e installer; rc=$?
    e demarrer; etat | cmp -s - "$O/vieux" || etat | cmp -s - "$O/neuf" || [ "$(cat "$O/c/data/maj_version")" = 01.01 ] || mauvais=1
    [ $rc = 99 ] || break
done
ok "fin de téléchargement : $((n - 1)) coupures" '[ $mauvais = 0 ] && [ $n -gt 2 ]'

publier 01.01 "$O/s" "$O/cle.pem" CASSE; console; SERVEUR="$O/s" e installer; e demarrer
ok "programme qui ne se charge pas : retour immédiat" 'a_ "^charge PKG" && etat | cmp -s - "$O/vieux" && [ -e "$O/c/data/maj/echec" ]'
console; echo "ANCIEN envoye" > "$O/c/data/nouveau.elf"; etat > "$O/avec"; SERVEUR="$O/s" e installer; e demarrer
ok "  avec une version déjà en place : elle revient et se charge" 'a_ "^charge ANCIEN" && etat | cmp -s - "$O/avec"'
publier 01.01 "$O/s"; console; echo "ANCIEN envoye" > "$O/c/data/nouveau.elf"; SERVEUR="$O/s" e installer; rm "$O/c/data/maj/nouveau.elf.nv"; e demarrer
ok "fichier reçu disparu avant l'échange : rien ne bouge" 'a_ "^charge ANCIEN" && [ ! -e "$O/c/data/java17.elf" ]'

# paquet installé après une mise à jour
installe_paquet() { rm -f "$O/c/data/nouveau.essai"; sed -i 's/^marque.*/marque-nouvelle/' "$O/c/app/paquet.txt"; echo "ps4 du paquet" > "$O/c/app/lanceur/ps4.jar"; }
rm -rf "$O/c"; cp -a "$O/essai_en_cours" "$O/c"; e confirmer; installe_paquet; e demarrer     # le paquet 01.00 est plus ancien que 01.01
ok "paquet plus ancien : la mise à jour reste" 'a_ "^charge NEUF 01.01" && etat | cmp -s - "$O/neuf"'
echo 01.00 > "$O/c/data/maj_version"; installe_paquet; sed -i 's/nouvelle/egale/' "$O/c/app/paquet.txt"; e demarrer
ok "paquet de même version : la mise à jour reste" 'a_ "^charge NEUF" && grep -q "ps4 01.01" "$O/c/data/launcher/ps4/ps4.jar"'
echo 00.90 > "$O/c/data/maj_version"; sed -i 's/egale/recente/' "$O/c/app/paquet.txt"; e demarrer
ok "paquet plus récent : il l'emporte" 'a_ "^charge PKG" && [ ! -e "$O/c/data/maj_version" ] && [ -e "$O/c/data/java17.elf.avant" ] && grep -q "ps4 du paquet" "$O/c/data/launcher/ps4/ps4.jar"'
rm -rf "$O/c"; cp -a "$O/pret" "$O/c"; sed -i 's/01\.01/00.90/' "$O/c/data/maj/etat"; e demarrer
ok "mise à jour en attente plus vieille que le paquet : abandonnée" 'a_ "^charge PKG" && [ ! -e "$O/c/data/maj/etat" ] && etat | cmp -s - "$O/vieux"'

# version Debug : à côté de la normale, et jamais bloquante
debug() { mkdir -p "$O/c/data/debug"; echo "${1:-DEBUG}" > "$O/c/data/debug/nouveau.elf"; : > "$O/c/data/debug.actif"; }
console; echo "ANCIEN envoye" > "$O/c/data/nouveau.elf"; debug; rm "$O/c/data/debug.actif"; e demarrer; ok "Debug présente mais coupée : version normale" 'a_ "^charge ANCIEN"'
rm -f "$O/c/data/nouveau.essai"; debug; e demarrer; ok "Debug en marche : elle est chargée" 'a_ "^charge DEBUG"'
e demarrer; ok "Debug plantée au démarrage : la normale revient" 'a_ "^charge ANCIEN" && [ ! -e "$O/c/data/debug.actif" ]'
rm -f "$O/c/data/nouveau.essai"; debug CASSE; e demarrer; ok "Debug illisible : la normale, tout de suite" 'a_ "^charge ANCIEN" && [ ! -e "$O/c/data/debug.actif" ]'
rm -rf "$O/c"; cp -a "$O/pret" "$O/c"; debug; e demarrer; ok "mise à jour prête pendant la Debug : elle attend" 'a_ "^charge DEBUG" && grep -q "^pret" "$O/c/data/maj/etat"'
rm -f "$O/c/data/nouveau.essai" "$O/c/data/debug.actif"; e demarrer; ok "  et se fait au retour à la normale" 'a_ "^charge NEUF 01.01"'
console; debug; e chercher; ok "aucune recherche de mise à jour en Debug" 'a_ "^etat 0 " && ! a_ "^demande"'
installe_paquet; e demarrer; ok "paquet neuf : la Debug est coupée" 'a_ "^charge PKG" && [ ! -e "$O/c/data/debug.actif" ]'

for x in "01.00 01.01 -1" "01.10 01.9 1" "1.0 01.00 0" "2 01.99 1" "01.00.1 01.00 1"; do set -- $x; e comparer $1 $2; attendu=$3; ok "versions $1 $2" 'a_ "^$attendu 1$"'; done
e comparer "1.0-beta" 1; ok "version non numérique refusée" 'a_ " 0$"'
echo "$fautes faute(s)"; [ $fautes = 0 ]
