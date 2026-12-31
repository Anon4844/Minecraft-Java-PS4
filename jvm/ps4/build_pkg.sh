#!/usr/bin/env bash
# PKG complet : launcher, Java 8, 17, 21 et 25 avec leurs classes réduites, Mesa, sans aucun fichier de Minecraft.
# Prérequis : tests/suivi/envoi.sh (les moteurs), ps4/jre17.sh, ps4/jre21.sh, ps4/jre25.sh et ps4/lanceur/jars.sh. Sortie : build/atelier-ps4.pkg
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TC="$ROOT/tools/oo/OpenOrbis/PS4Toolchain"; B="$TC/bin/linux"
LIB="$ROOT/tools/jdk8/jre/lib"; EX="$TC/samples/hello_world"
TITLE_ID=MCPS00189; CONTENT_ID="IV0000-${TITLE_ID}_00-ATELIERMINECRAFT"; VERSION="${VERSION:-$(sed -n 's/^#define VERSION_LANCEUR "\(.*\)"$/\1/p' "$ROOT/ps4/lanceur/version.h")}"
# PUBLIC=1 : variante à publier (moteurs construits avec PUBLIC=1, voir build_ps4.sh) -> build/public/atelier-ps4.pkg
if [ "${PUBLIC:-}" = 1 ]; then P=_public; B_="$ROOT/build/public"; J8=ps4_hotspot_public; else P=; B_="$ROOT/build"; J8=ps4_hotspot_j; fi
W="$B_/pkg"; rm -rf "$W"; mkdir -p "$W"/{sce_sys/about,sce_module,jre/lib/ext,jre/lib/amd64}
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 OO_PS4_TOOLCHAIN="$TC"
export LD_LIBRARY_PATH="$ROOT/tools/openssl10${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"     # PkgTool veut OpenSSL 1.0 ou 1.1
cd "$W"                 # chemins relatifs : les outils coupent aux espaces
M="$ROOT/build/$J8";     # Java 8 et launcher ; Java 17, 21 et 25, avec notre OpenGL puis avec Mesa
cp "$M/eboot.bin" .
mkdir -p ../pkg_maj; "$ROOT/tools/llvm/bin/llvm-strip" --strip-all -o ../pkg_maj/nouveau.elf "$M/nouveau.elf"      # programme des mises à jour, voir lanceur/signer_maj.sh
for v in 17 21 25; do for x in "" _mesa; do "$ROOT/tools/llvm/bin/llvm-strip" --strip-all -o "java$v${x:+m}.elf" "$ROOT/build/ps4_hotspot$v$P/nouveau$x.elf"; done; done
cp -r "$ROOT/build/jre17" "$ROOT/build/jre21" "$ROOT/build/jre25" .; mkdir lanceur; cp "$ROOT"/build/lanceur_jars/*.jar lanceur/
for v in 17 21 25; do : > jre$v/lib/libsyslookup.so; done      # java.lang.foreign exige que ce fichier existe ; notre programme répond à sa place
cp -r "$ROOT/build/linux/libs" linux        # correctifs des mods, voir ps4/linux/correctifs.sh ; absents du paquet léger, qui les télécharge
! grep -laF "$ROOT" eboot.bin java*.elf ../pkg_maj/nouveau.elf || { echo "ECHEC : le dossier du projet est lisible dans ces programmes"; exit 1; }
{ cat eboot.bin java*.elf lanceur/*.jar | sha1sum | cut -c1-16; ls lanceur; } > paquet.txt        # voir paquetNeuf, ps4/ssh/chargeur.c
cp "$EX/sce_sys/about/right.sprx" sce_sys/about/
cp "$EX"/sce_module/*.prx sce_module/
cp "$LIB"/{rt,jce,jsse,charsets,resources}.jar jre/lib/
cp -r "$LIB"/{security,meta-index,tzdb.dat,currency.data,net.properties,logging.properties,content-types.properties,calendars.properties,management} jre/lib/
cp "$LIB"/ext/{sunjce_provider,sunec,localedata}.jar jre/lib/ext/
rmdir jre/lib/amd64
cp "$ROOT"/ps4/icone/{icon0,pic1}.png sce_sys/
# les licences accompagnent le paquet publié (wolfSSL n'y est pas)
[ -z "$P" ] || { mkdir licences; cp "$ROOT"/ps4/licences/* licences/; rm licences/wolfSSL.txt; }
"$ROOT/tools/llvm/bin/llvm-nm" -D --undefined-only "$M/java.elf" | awk '{print $NF}' | sort -u > imports.txt
sfo() { "$B/PkgTool.Core" sfo_setentry sce_sys/param.sfo "$1" --type "$2" --maxsize "$3" --value "$4" > /dev/null; }
"$B/PkgTool.Core" sfo_new sce_sys/param.sfo
sfo APP_TYPE Integer 4 1; sfo APP_VER Utf8 8 "$VERSION"; sfo ATTRIBUTE Integer 4 65536      # bit 16 : 7 cœurs du processeur au lieu de 6
sfo CATEGORY Utf8 4 gd; sfo CONTENT_ID Utf8 48 "$CONTENT_ID"; sfo DOWNLOAD_DATA_SIZE Integer 4 0
sfo SYSTEM_VER Integer 4 0; sfo TITLE Utf8 128 "Atelier Minecraft PS4"
sfo TITLE_ID Utf8 12 "$TITLE_ID"; sfo VERSION Utf8 8 "$VERSION"
dirs() { local d; for d in "$1"/*/; do [ -d "$d" ] || continue; d="${d%/}"; printf '<dir targ_name="%s">' "${d##*/}"; dirs "$d"; printf '</dir>\n'; done; }
faire() {      # nom du paquet
    "$B/create-gp4" -out pkg.gp4 --content-id="$CONTENT_ID" --files "$(find * -type f | paste -sd' ')" > gp4.txt
    # create-gp4 se trompe au-delà d'un niveau de dossiers : on réécrit l'arbre
    { sed "/<rootdir/,\$d" pkg.gp4; echo "<rootdir>"; dirs .; echo "</rootdir></psproject>"; } > arbre.gp4
    "$B/PkgTool.Core" pkg_build arbre.gp4 . > pkg.txt 2>&1 || { tail -5 pkg.txt; exit 1; }
    "$B/PkgTool.Core" pkg_validate "$CONTENT_ID.pkg" > valide.txt 2>&1 || true
    mv "$CONTENT_ID.pkg" "$B_/$1.pkg"; rm -f pkg.gp4 arbre.gp4 gp4.txt pkg.txt valide.txt
}
faire atelier-ps4
[ -z "$P" ] || { mv linux ../linux_hors; faire atelier-ps4-leger; mv ../linux_hors linux; }
echo "OK : ${B_#"$ROOT/"}/atelier-ps4.pkg ($(du -m "$B_/atelier-ps4.pkg" | cut -f1) Mo)"
[ -z "$P" ] || echo "OK : ${B_#"$ROOT/"}/atelier-ps4-leger.pkg ($(du -m "$B_/atelier-ps4-leger.pkg" | cut -f1) Mo)"
