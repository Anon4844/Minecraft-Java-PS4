#!/usr/bin/env bash
# Essais PC des mods, shaders et packs d'une instance (ps4/lanceur/contenu.c) : vérification des dépendances, réparation,
# mises à jour. La première partie est hors réseau, avec de faux jars ; la seconde interroge Modrinth (SANS_RESEAU=1 : sautée).
set -u; cd "$(dirname "$0")/../.."
bash ps4/lanceur/pc.sh > /dev/null 2>&1 || { echo "ECHEC compilation"; exit 1; }
L="$PWD/build/lanceur_pc/lanceur"; R="$PWD/build/essai_mods"; rm -rf "$R"; mkdir -p "$R/racine" "$R/faux"; F=0
hors() { unshare -rn "$L" "$R/racine" "$@" 2>&1; }
net() { "$L" "$R/racine" "$@" 2>&1; }
attend() { if grep -qE -- "$2" <<< "$1"; then echo "  ok  $3"; else echo "  ECHEC  $3 (attendu : $2)"; sed 's/^/      /' <<< "$1" | head -30; F=$((F+1)); fi; }
absent() { if grep -qE -- "$2" <<< "$1"; then echo "  ECHEC  $3 (en trop : $2)"; F=$((F+1)); else echo "  ok  $3"; fi; }
vrai() { if eval "$1"; then echo "  ok  $2"; else echo "  ECHEC  $2"; F=$((F+1)); fi; }
jar() {     # jar SORTIE chemin contenu [chemin contenu]...
    local o="$1" d="$R/faux/d"; shift; rm -rf "$d"; mkdir -p "$d"
    while [ $# -ge 2 ]; do mkdir -p "$d/$(dirname "$1")"; if [ -f "$2" ]; then cp "$2" "$d/$1"; else printf '%s\n' "$2" > "$d/$1"; fi; shift 2; done
    (cd "$d" && zip -qr "$o" .)
}
fabric() { printf '{"schemaVersion":1,"id":"%s","version":"1"%s}' "$1" "${2:-}"; }

echo "== modpack avec un très gros fichier dans ses réglages, hors ligne"
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib
gcc -w -O1 -D_GNU_SOURCE -DWOLFSSL_USER_SETTINGS -Ips4/ssh -Itools/wolfssl -I"$Z" -Ips4/lanceur -Ibuild/lanceur_pc -Ibuild/lanceur_jars tests/mods/zip.c ps4/lanceur/{json,https,compte,github,texte,langues,partage,greffon,reglages,fils_java}.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil}.c build/lanceur_pc/wolf.a -lpthread -lm -o "$R/zip" || { echo "ECHEC compilation zip"; exit 1; }
mkdir -p "$R/z/overrides/mods"; truncate -s 300M "$R/z/overrides/mods/gros.jar"; echo "{}" > "$R/z/modrinth.index.json"; echo abc > "$R/z/overrides/petit.txt"
(cd "$R/z" && zip -q -X ../gros.mrpack overrides/mods/gros.jar overrides/petit.txt modrinth.index.json); rm -rf "$R/z"
V="$("$R/zip" "$R/gros.mrpack" "$R/sortie" 2>&1)"
attend "$V" '^liste 1 \{' "la liste se lit après une entrée de 300 Mo"
attend "$V" '^overrides/mods/gros.jar 314572800$' "l'entrée de 300 Mo est écrite en entier"
attend "$V" '^fin 0' "toutes les entrées"
rm -rf "$R/sortie" "$R/gros.mrpack"

echo "== slim et extra de Forge vérifiés avant ForgeWrapper, hors ligne"
r="$R/sommes"; d="$r/libraries/net/minecraft/client/1-2"; mkdir -p "$d" "$r/libraries/f"; s="$d/client-1-2-slim.jar"; x="$d/client-1-2-extra.jar"
printf slim > "$r/slim"; printf extra > "$r/extra"; h() { sha1sum "$r/$1" | cut -c1-40; }
profil() { jar "$r/libraries/f/$1-installer.jar" install_profile.json "$2"; }
profil a "{\"data\":{\"MC_SLIM\":{\"client\":\"[net.minecraft:client:1-2:slim]\"},\"MC_SLIM_SHA\":{\"client\":\"'$(h slim)'\"},\"MC_EXTRA\":{\"client\":\"[net.minecraft:client:1-2:extra]\"},\"MC_EXTRA_SHA\":{\"client\":\"'$(h extra)'\"}}}"
profil b '{"data":{}}'
sommes() { "$R/zip" sommes "$r" "f/$1-installer.jar"; }
cp "$r/slim" "$s"; cp "$r/extra" "$x"; sommes a
vrai '[ -f "$s" ] && [ -f "$x" ] && [ -f "$s.ps4" ]' "slim et extra justes : gardés, témoins écrits"
printf faux-slim > "$s"; : > "$s.cache"; : > "$x.cache"; sommes b
vrai '[ -f "$s" ] && [ -f "$x" ] && [ -f "$s.cache" ]' "profil sans clés : rien"
sommes a
vrai '! ls "$d" | grep -q .' "slim faux : slim, extra, .cache et témoins effacés"
sommes a; vrai '[ $? = 0 ] && [ ! -e "$s" ]' "jars absents : rien"

echo "== Fabric 1.20.1, hors ligne"
net creer Fab 1.20.1 net.fabricmc.fabric-loader 0.15.11 > /dev/null; M="$R/racine/instances/Fab/.minecraft/mods"; mkdir -p "$M"
jar "$M/a.jar" fabric.mod.json "$(fabric a ',"depends":{"manque":"*","eteint":">=1","minecraft":"1.20.1","fabricloader":"*"},"breaks":{"b":"*","c":"<0.1"}')"
jar "$M/eteint.jar.disabled" fabric.mod.json "$(fabric eteint)"
jar "$M/b.jar" fabric.mod.json "$(fabric b)"
jar "$M/dup-1.jar" fabric.mod.json "$(fabric dup)"
jar "$M/dup-2.jar" fabric.mod.json "$(fabric dup ',"x":2')"
jar "$M/forge.jar" META-INF/mods.toml $'modLoader="javafml"\n[[mods]]\nmodId="pourforge"'
jar "$R/faux/dedans.jar" fabric.mod.json "$(fabric dedans)"
jar "$M/porteur.jar" fabric.mod.json "$(fabric porteur)" META-INF/jars/dedans.jar "$R/faux/dedans.jar"
jar "$M/c.jar" fabric.mod.json "$(fabric c ',"depends":{"dedans":"*"}')"
avant=$(ls "$M" | wc -l)
V="$(hors verifier Fab)"
attend "$V" '^2 0 1 a.jar \| manque ' "dépendance manquante"
attend "$V" '^2 1 1 a.jar \| eteint \| eteint.jar.disabled' "dépendance éteinte"
attend "$V" '^2 2 0 a.jar \| b \| b.jar' "incompatibilité déclarée pour toutes les versions"
absent "$V" '^2 2 0 a.jar \| c ' "incompatibilité limitée à d'anciennes versions : rien"
attend "$V" '^2 3 0 dup-.\.jar .*dup-.\.jar' "doublon"
attend "$V" '^2 4 0 forge.jar ' "mauvais chargeur"
absent "$V" 'c.jar \| dedans' "jar dans le jar pris en compte"
attend "$V" '^5 probleme\(s\), hors ligne 1' "cinq problèmes, hors ligne"
V="$(hors reparer Fab)"
attend "$V" 'rc -1 ' "réparation incomplète sans réseau, signalée"
vrai '[ -f "$M/eteint.jar" ] && [ ! -e "$M/eteint.jar.disabled" ]' "le mod éteint est rallumé"
vrai '[ $(ls "$M" | wc -l) = $avant ]' "rien n'est supprimé"
V="$(hors contenu Fab 0 maj)"; attend "$V" '^-1 mise' "mises à jour : pas pu savoir sans réseau"
V="$(hors contenu Fab 0 basculer '../x.jar')"; attend "$V" 'rc -1' "nom avec « .. » refusé"
cp "$M/b.jar" "$M/eteint.jar.disabled"; V="$(hors contenu Fab 0 basculer eteint.jar)"; attend "$V" 'rc -1' "basculer n'écrase pas un fichier"; rm "$M/eteint.jar.disabled"

cp "$M/b.jar" "$M/V10..zip.jar"; attend "$(hors contenu Fab 0 basculer V10..zip.jar)" 'rc 0' "« .. » au milieu d'un nom : accepté"; rm "$M"/V10..zip.jar*

net creer Fab3 1.20.1 net.fabricmc.fabric-loader 0.15.11 > /dev/null; M="$R/racine/instances/Fab3/.minecraft/mods"; mkdir -p "$M"
jar "$M/deux.jar" fabric.mod.json "$(fabric deux)" META-INF/mods.toml $'[[mods]]\nmodId="deux"\n[[dependencies.deux]]\nmodId="pourforge"\nmandatory=true'
attend "$(hors verifier Fab3)" '^0 probleme' "Fabric : la partie Forge d'un jar double est ignorée"

echo "== compte Microsoft exigé, hors ligne (fichiers factices)"
echo 00000000-1111-2222-3333-444444444444 > "$R/racine/client_microsoft.txt"
attend "$(hors preparer Fab)" 'Connectez une fois un compte Microsoft' "identifiant sans compte : lancement refusé, rien de téléchargé"
rm "$R/racine/client_microsoft.txt"
absent "$(hors preparer Fab)" 'Connectez une fois' "sans identifiant : rien n'est demandé"

echo "== versions jamais essayées, hors ligne"
net creer V265 26.5 > /dev/null; attend "$(hors instances)" 'V265' "26.5 peut être créée"
attend "$(hors preparer V265)" 'ne peut pas démarrer' "26.5 : message clair au lancement, sans rien télécharger"
vrai '[ -n "$(net versions | grep "^26\.3 ")" ]' "26.3 reste listée"

echo "== modules de Fabric API et Sodium, hors ligne"
net creer Fab2 1.20.1 net.fabricmc.fabric-loader 0.15.11 > /dev/null; M="$R/racine/instances/Fab2/.minecraft/mods"; mkdir -p "$M"
jar "$M/a.jar" fabric.mod.json "$(fabric a ',"depends":{"fabric-rendering-v1":"*","fabric-api-base":"*","fabric":"*","sodium":"*"}')"
V="$(hors verifier Fab2)"
attend "$V" '^2 probleme' "un seul manque pour les modules de Fabric API"
attend "$V" '^2 0 0 a.jar \| sodium .*OpenGL 4.5' "Sodium signalé, pas installé d'office"

echo "== Forge 1.20.1 et NeoForge 1.21.1, hors ligne"
net creer Forge 1.20.1 net.minecraftforge 47.2.0 > /dev/null; M="$R/racine/instances/Forge/.minecraft/mods"; mkdir -p "$M"
jar "$M/a.jar" META-INF/mods.toml $'[[mods]]\nmodId="a"\ndescription=\'\'\'\n[[dependencies.piege]]\n\'\'\'\n[[dependencies.a]]\n modId="requis"\n mandatory=true\n[[dependencies.a]]\n modId="facultatif"\n mandatory=false\n[[dependencies.a]]\n modId="serveur"\n mandatory=true\n side="SERVER"\n[[dependencies.a]]\n modId="forge"\n mandatory=true'
jar "$M/fab.jar" fabric.mod.json "$(fabric pourfabric)"
# un jar fait pour les deux chargeurs : seul celui de l'instance compte
jar "$M/deux.jar" fabric.mod.json "$(fabric deux ',"depends":{"fabric-api":"*"}')" META-INF/mods.toml $'[[mods]]\nmodId="deux"'
V="$(hors verifier Forge)"
attend "$V" '\| requis ' "dépendance obligatoire de mods.toml"
attend "$V" '^2 4 0 fab.jar' "mod Fabric dans Forge"
attend "$V" '^2 probleme' "facultative, serveur et forge ignorées"
absent "$V" 'deux.jar' "Forge : la partie Fabric d'un jar double est ignorée (pas de fabric-api manquant)"
net creer Neo 1.21.1 net.neoforged 21.1.0 > /dev/null; M="$R/racine/instances/Neo/.minecraft/mods"; mkdir -p "$M"
jar "$M/a.jar" META-INF/neoforge.mods.toml $'[[mods]]\nmodId="a"\n[[dependencies.a]]\nmodId="requis"\ntype="required"\n[[dependencies.a]]\nmodId="b"\ntype="incompatible"'
jar "$M/b.jar" META-INF/neoforge.mods.toml $'[[mods]]\nmodId="b"'
V="$(hors verifier Neo)"
attend "$V" '\| requis ' "dépendance de neoforge.mods.toml"
attend "$V" '^2 2 0 a.jar \| b ' "incompatibilité NeoForge"

echo "== Forge 1.8.9 et Vanilla, hors ligne"
net creer Vieux 1.8.9 net.minecraftforge 11.15.1.2318 > /dev/null; M="$R/racine/instances/Vieux/.minecraft/mods"; mkdir -p "$M"
jar "$M/a.jar" mcmod.info $'[{"modid":"a","description":"deux\nlignes","useDependencyInformation":true,"requiredMods":["Forge@[11,)","requis@[1.0,)"]}]'
jar "$M/neuf.jar" META-INF/mods.toml $'[[mods]]\nmodId="neuf"'
V="$(hors verifier Vieux)"
attend "$V" '\| requis ' "requiredMods de mcmod.info"
attend "$V" '^2 4 0 neuf.jar' "mod moderne dans Forge 1.8.9"
net creer Vanilla 1.20.1 > /dev/null
attend "$(hors shaders Vanilla)" '^0 ' "Vanilla : pas de shaders"
attend "$(hors verifier Vanilla)" '^-1 probleme' "Vanilla : pas de mods à vérifier"

if [ -z "${SANS_RESEAU:-}" ]; then
    echo "== Modrinth (réseau)"
    API=https://api.modrinth.com/v2/project
    ancien() { curl -s "$API/$1/version?game_versions=%5B%22$3%22%5D&loaders=%5B%22fabric%22%5D" | grep -oE "\"url\":\"[^\"]*/[^\"/]*$2[^\"/]*\.jar\"" | head -1 | cut -d'"' -f4; }
    net creer Reel 1.20.1 net.fabricmc.fabric-loader 0.15.11 > /dev/null; M="$R/racine/instances/Reel/.minecraft/mods"; mkdir -p "$M"
    u="$(ancien appleskin '2\.5\.0' 1.20.1)"; vrai '[ -n "$u" ]' "ancienne version trouvée d'AppleSkin"
    curl -s -o "$M/appleskin.jar" "$u"
    V="$(net verifier Reel)"
    attend "$V" '^2 0 1 appleskin.jar \| Fabric API ' "Modrinth : Fabric API manquante"
    attend "$V" 'hors ligne 0' "en ligne"
    attend "$(net reparer Reel)" 'rc [1-9]' "tout réparer installe"
    vrai 'ls "$M" | grep -q "^fabric-api-"' "Fabric API installée"
    attend "$(net verifier Reel)" '^0 probleme' "plus de problème"
    api="$(cd "$M" && ls fabric-api-*.jar)"; net basculer Reel "$api" > /dev/null
    attend "$(net verifier Reel)" '^2 1 1 appleskin.jar \| Fabric API' "Fabric API éteinte"
    attend "$(net reparer Reel)" 'rc 1 ' "rallumée"
    vrai '[ -f "$M/$api" ]' "même fichier, pas de second exemplaire"
    attend "$(net contenu Reel 0 maj)" '^maj appleskin.jar \| AppleSkin' "mise à jour proposée"
    V="$(COUPER=1 net contenu Reel 0 toutmaj)"
    attend "$V" 'rc -1 ' "mise à jour coupée en route"
    vrai '[ -f "$M/appleskin.jar" ] && [ $(ls "$M" | grep -c appleskin) = 1 ] && ! ls "$M" | grep -q tmp' "l'ancien reste, aucun reste de fichier"
    net basculer Reel appleskin.jar > /dev/null
    attend "$(net contenu Reel 0 toutmaj)" 'rc [1-9]' "mise à jour complète"
    vrai '[ ! -e "$M/appleskin.jar.disabled" ] && ls "$M" | grep -qE "^appleskin.*\.jar\.disabled$"' "ancien retiré, le nouveau reste éteint"
    attend "$(net contenu Reel 0 maj)" '^0 mise' "à jour"
    curl -s -o "$M/appleskin.jar" "$u"; n="$(cd "$M" && ls appleskin*.disabled)"; net basculer Reel "$n" > /dev/null
    attend "$(net verifier Reel)" '^2 3 0 appleskin' "Modrinth : deux versions du même mod"
    attend "$(net contenu Reel 0 maj)" '^0 mise' "pas de mise à jour vers un fichier déjà là"

    net basculer Reel "$(cd "$M" && ls fabric-api-*.jar)" > /dev/null
    attend "$(hors verifier Reel)" '^2 1 1 appleskin.*Fabric API' "hors ligne ensuite : d'après ce qui a été gardé"
    echo "== versions et modpacks hors des listes"
    net creer V113 1.13.2 > /dev/null; attend "$(net preparer V113)" 'rc 0' "1.13.2 préparée"
    vrai 'grep -q "lwjgl-3\.2\.2\.jar" "$R/racine/lancement.args" && ! grep -q "3\.1\.[0-9]" "$R/racine/lancement.args"' "1.13 : LWJGL 3.2.2, celui de nos liens natifs"
    attend "$(net chargeurs net.minecraftforge 1.13.2)" '^25\.0\.' "Forge 1.13.2 proposé"
    net creer F113 1.13.2 net.minecraftforge 25.0.223 > /dev/null; attend "$(net preparer F113)" 'premier lancement de Forge' "Forge moderne : premier lancement annoncé"
    j="$(grep -m1 '^-Dforgewrapper.installer=' "$R/racine/lancement.args" | cut -d= -f2-)"; : > "${j%-installer.jar}-client.jar"      # comme ForgeWrapper le pose
    absent "$(net preparer F113)" 'premier lancement' "jeu construit : plus d'annonce"; rm -f "${j%-installer.jar}-client.jar"
    echo "== profil hors ligne (fichiers factices, sans réseau)"
    echo 00000000-1111-2222-3333-444444444444 > "$R/racine/client_microsoft.txt"
    printf 'Famille_1\n0123456789abcdef0123456789abcdef\njetonfactice\n' > "$R/racine/compte.txt"
    printf 'alex_2\nalex_2\n' > "$R/racine/profils.txt"
    u=$(perl -MDigest::MD5=md5 -e '@b=unpack("C16",md5("OfflinePlayer:alex_2")); $b[6]=($b[6]&15)|48; $b[8]=($b[8]&63)|128; print join("",map sprintf("%02x",$_),@b)')
    attend "$(hors preparer V113)" 'rc 0' "préparée sans réseau sous le profil"
    attend "$(cat "$R/racine/lancement.args")" '^alex_2$' "lancement.args : le nom du profil"
    attend "$(cat "$R/racine/lancement.args")" "^$u\$" "lancement.args : son uuid hors ligne"
    absent "$(cat "$R/racine/lancement.args")" 'jetonfactice|Famille_1|^msa$' "ni jeton ni compte"
    rm "$R/racine/client_microsoft.txt" "$R/racine/compte.txt" "$R/racine/profils.txt"
    V="$(COUPER='Mods du modpack' net pack projecte-plus Coupe)"; attend "$V" 'rc -1 ' "modpack coupé pendant ses mods"
    vrai '[ ! -e "$R/racine/instances/Coupe" ]' "l'instance ratée est effacée"
    attend "$(net pack projecte-plus Hors)" 'rc 0 ' "modpack 1.10.2, hors des versions préférées"
    vrai '[ $(ls "$R/racine/instances/Hors/.minecraft/mods" | wc -l) -gt 5 ]' "ses mods sont là"
    attend "$(net pack projecte-plus '整合包')" 'rc 0 .*\[projecte-plus\]' "titre sans lettre latine : dossier au nom du projet"
    attend "$(net pack hypixel-skyblock-for-lunar-client Long)" 'rc 0 ' "modpack au nom de projet de plus de 31 signes"
    attend "$(net pack heropack-verse-fiskheroes-server Hero)" 'rc 0 ' "Forge écrit « 1.7.10-10.13.4.1614-1.7.10 » dans le modpack"
    echo "== Minecraft 1.0 à 1.5.2 : sans classe principale au catalogue, et sans AWT"
    net creer V125 1.2.5 > /dev/null; attend "$(net preparer V125)" 'rc 0' "1.2.5 préparée"
    attend "$(cat "$R/racine/lancement.args")" '^ps4\.Ancien$' "départ sans fenêtre"
    absent "$(cat "$R/racine/lancement.args")" '\$\{' "aucun argument resté à remplacer"
    vrai 'ls "$R/racine/instances/V125/.minecraft/resources/" | grep -q .' "sons sous leurs noms dans resources/"
    mkdir -p "$R/classes"; vrai 'tools/jdk8/bin/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$R/classes" ps4/java_lanceur/ps4/*.java ps4/java/ps4/*.java >/dev/null 2>&1' "ps4.Ancien se compile"
    echo "== modpack : taille annoncée fausse, la somme fait foi"
    u=https://cdn.modrinth.com/data/vuWNr14n/versions/4VeEKlR8/keybind_fix-1.0.0.jar s=d99355fe589dfb41b2d7d7e2c20b733ca3a086d8      # 16312 octets
    for n in 17468 15000; do attend "$("$R/zip" taille $u $s $n "$R/taille/$n.jar" 2>&1)" '^rc 0' "annoncé $n : accepté"; done
    attend "$("$R/zip" taille $u 0000000000000000000000000000000000000000 16312 "$R/taille/faux.jar" 2>&1)" '^rc -1' "somme fausse : refusé"
    echo "== fichiers qu'un modpack ne peut pas fournir (Missing Mods Checker)"
    net creer Manque 1.20.1 > /dev/null; C="$R/racine/instances/Manque/.minecraft"; mkdir -p "$C/config" "$C/mods" "$C/resourcepacks"
    printf '[{"displayName":"Absent","pattern":"absent-1.0.jar","url":"https://exemple.invalid/a","destination":"mods"},{"displayName":"Ici","pattern":"ici-1.0.zip","destination":"resourcepacks"}]' > "$C/config/missing_mods_checker.json"
    : > "$C/resourcepacks/ICI-1.0.zip"; : > "$C/mods/missingmodschecker.jar"
    V="$(net preparer Manque)"; attend "$V" 'Modrinth : 1\..*Absent' "le jeu n'est pas lancé, le manquant est nommé"
    vrai 'grep -q "mods/absent-1.0.jar" "$R/racine/instances/Manque/fichiers_manquants.txt"' "liste écrite"
    mv "$C/mods/missingmodschecker.jar" "$C/mods/missingmodschecker.jar.disabled"
    attend "$(net preparer Manque)" 'rc 0' "contrôleur éteint par le joueur : lancement permis"
    mv "$C/mods/missingmodschecker.jar.disabled" "$C/mods/missingmodschecker.jar"; : > "$C/mods/absent-1.0.jar"
    attend "$(net preparer Manque)" 'rc 0' "fichier posé à la main : lancement permis"
    echo "== modpack : réseau perdu, fermeture, annulation, disque plein"
    rm -rf "$R/racine/instances/Reprise"* "$R/racine/meta/"modpack*
    V="$(COUPURE=8000000 net pack projecte-plus Reprise)"; attend "$V" 'rc -1 ' "réseau perdu pendant l'archive"
    vrai 'ls "$R/racine/meta/" | grep -q "^modpack-.*\.mrpack\.tmp$" && [ ! -e "$R/racine/instances/Reprise" ]' "le début de l'archive est gardé, pas d'instance"
    t=$(stat -c %s "$R/racine/meta/"modpack-*.mrpack.tmp)
    V="$(COUPURE=26000000 net pack projecte-plus Reprise)"; attend "$V" 'rc -1 ' "réseau perdu pendant les mods"
    vrai '[ -f "$R/racine/instances/Reprise/installation.txt" ] && [ -f "$R/racine/meta/"modpack-*.mrpack ]' "instance marquée inachevée, archive reprise après $((t / 1000000)) Mo et complète"
    attend "$(net preparer Reprise)" 'Installation inachevée' "elle ne démarre pas"
    avant=$(ls "$R/racine/instances/Reprise/.minecraft/mods" | grep -c '\.jar$')
    V="$(net pack projecte-plus Reprise)"; attend "$V" 'rc 0 .*\[Reprise\]' "relancée : la même instance est terminée"
    attend "$V" 'Modpack, 0 fichiers' "sans retélécharger l'archive"
    total=$(ls "$R/racine/instances/Reprise/.minecraft/mods" | grep -c '\.jar$')
    attend "$V" "Mods du modpack, [0-9]+ fichiers" "les mods qui manquaient"
    vrai '[ $(sed -n "s/.*Mods du modpack, \([0-9]*\) fichiers.*/\1/p" <<< "$V") -le $((total - avant)) ]' "et eux seuls ($avant mods sur $total étaient là)"
    vrai '[ ! -e "$R/racine/instances/Reprise/installation.txt" ] && [ ! -e "$R/racine/instances/Reprise 2" ] && ! ls "$R/racine/meta/" | grep -q mrpack' "plus de marque, plus d'archive"
    "$L" "$R/racine" pack projecte-plus Ferme > "$R/ferme.log" 2>&1 & p=$!
    for i in $(seq 600); do [ -f "$R/racine/instances/Ferme/installation.txt" ] && break; sleep 0.05; done; kill -9 $p 2>/dev/null; wait $p 2>/dev/null
    vrai '[ -f "$R/racine/instances/Ferme/installation.txt" ]' "application fermée en cours d'installation : marquée inachevée"
    attend "$(net preparer Ferme)" 'Installation inachevée' "elle ne démarre pas"
    attend "$(net pack projecte-plus Ferme)" 'rc 0 .*\[Ferme\]' "relancée et terminée"
    attend "$(COUPER=1 net pack projecte-plus Annule)" 'rc -1 ' "annulée"
    vrai '[ ! -e "$R/racine/instances/Annule" ] && ! ls "$R/racine/meta/" | grep -q mrpack' "annulation : ni instance ni fichier temporaire"
    attend "$(PLACE=1000000 net pack projecte-plus Plein)" 'Pas assez de place libre : il faut [0-9]+ Mo' "disque presque plein : message clair"
    vrai '[ ! -e "$R/racine/instances/Plein" ] && ! ls "$R/racine/meta/" | grep -q mrpack' "rien n'est laissé"
    echo "== shaders et packs de ressources"
    attend "$(net shaders Reel)" '^1 0 Aucun chargeur' "aucun chargeur de shaders signalé"
    V="$(net contenu Reel 1 chercher complementary)"; attend "$V" 'HVnmMxH1' "recherche de shaders"
    attend "$(net contenu Reel 1 installer HVnmMxH1)" 'rc 0' "shader installé"
    attend "$(net contenu Reel 1 liste)" 'Complementary.*Actif.*\.zip' "listé dans shaderpacks"
    s="$(cd "$R/racine/instances/Reel/.minecraft/shaderpacks" && ls)"
    attend "$(net contenu Reel 1 basculer "$s")" 'rc 0' "shader éteint"
    attend "$(net contenu Reel 1 retirer "$s.disabled")" 'rc 0' "shader retiré"
    V="$(net contenu Vanilla 2 chercher faithful)"; id="$(awk 'NR==1{print $1}' <<< "$V")"; attend "$V" 'aithful' "Vanilla : recherche de packs"
    attend "$(net contenu Vanilla 2 installer "$id")" 'rc 0' "Vanilla : pack installé"
    vrai 'ls "$R/racine/instances/Vanilla/.minecraft/resourcepacks/" | grep -q "\.zip$"' "dans resourcepacks"
    attend "$(net contenu Vanilla 2 maj)" '^0 mise' "pack à jour"
    attend "$(net contenu Vanilla 0 installer P7dR8mSH)" 'rc -1' "Vanilla : mod refusé"
fi
echo; [ $F = 0 ] && echo "MODS OK" || echo "MODS : $F échec(s)"; exit $((F > 0))
