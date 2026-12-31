#!/usr/bin/env bash
# Rassemble les « correctifs » (bibliothèques libres dont les mods Linux ont besoin) et la liste que l'Atelier vérifie : correctifs.sh
# build/linux/libs/ : tels que posés sur la console ; build/correctifs/ : noms plats, à joindre à la publication « correctifs-1 » du dépôt.
# Aucun fichier de mod ici : chaque mod apporte le sien. Licences : ps4/licences/AVIS.txt
set -eu; cd "$(dirname "$0")/../.."; L=build/linux/libs; P=build/correctifs; H=ps4/linux/correctifs_liste.h
for v in 17 21 25; do mkdir -p $L/java$v; for x in instrument awt awt_headless fontmanager freetype jli; do cp tools/jdk$v/lib/lib$x.so $L/java$v/; done; done
rm -rf $P; mkdir -p $P
{ echo '/* Produit par ps4/linux/correctifs.sh. */'; echo 'static const struct { int java; const char *nom, *sha1; long taille; } correctifs[] = {'
  (cd $L; find . -type f -name '*.*' ! -name '*.properties' | sed 's|^\./||' | LC_ALL=C sort) | while read -r f; do n=${f//\//-}; cp $L/$f $P/$n
    case $f in java*) j=${f%%/*}; j=${j#java} ;; *.ttf) j=1 ;; *) j=0 ;; esac
    printf '    { %s, "%s", "%s", %s },\n' $j "$f" "$(sha1sum < $L/$f | cut -d' ' -f1)" "$(stat -c %s $L/$f)"; done; echo '};'; } > $H
wc -l < $H; du -sh $P
