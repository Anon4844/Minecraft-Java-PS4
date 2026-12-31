#!/usr/bin/env bash
# Tire de resultats.tsv la table du launcher (ps4/lanceur/compat_table.h) et le tableau build/github/compat.md.
# Pour chaque version et chargeur : le dernier essai joué ; sinon le dernier plantage ; un essai « delai » seul ne compte pas (non testée).
#   5 Platine : au moins 40 images/s et une vraie partie de 15 min (« joueur » dans la dernière colonne) ; un parcours automatique, même de dix minutes, ne dépasse pas Or ; 4 Or : 30 ; 3 Argent : 20 ; 2 Bronze : 10, ou erreurs graves notées ; 1 Cassé : moins de 10, ou plantage avant le jeu
# Une ligne dont la dernière colonne (machine) contient « shad » vient de l'émulateur : elle ne sert que faute de PS4, marquée « on shadPS4 ».
# Remarques du tableau : remarques.tsv (version, chargeur ou -, texte, et au besoin le niveau maximal : défaut connu).
cd "$(dirname "$0")/../.."; T=tests/compatibilite; mkdir -p build/github
awk -F'\t' -v table=ps4/lanceur/compat_table.h -v md=build/github/compat.md '
function voir(k) { if(!(k in vu)) { vu[k]=1; o[++n]=k } }
FILENAME ~ /liste\.txt$/ { if($0 !~ /^#/ && split($0,c,"|")>=6) voir(c[1] "\t" (c[2]=="" ? "-" : c[2])); next }
FILENAME ~ /remarques\.tsv$/ { if($0 !~ /^#/ && NF>=3) { rem[$1 "\t" $2]=$3; if($4+0) max[$1 "\t" $2]=$4+0 }; next }
$1 ~ /^20/ { k=$2 "\t" $3; voir(k)
    p = tolower($9) ~ /shad/; h = k SUBSEP p
    if($9 ~ /joueur/) humain[k]=1
    if($4=="joue") { j[h]++; e[h]="joue"; m[h]=$6; ms[h]=$7; g[h]=$8 }
    else if($4=="plantage" && e[h]!="joue") e[h]="plantage" }
END { split("Cassé|Bronze|Argent|Or|Platine", noms, "|")
    print "/* Produit par tests/compatibilite/resume.sh : ne pas modifier à la main. */" > table
    print "| Version | Chargeur | Verdict | ms par image | Remarque |\n|---|---|---|---|---|" > md
    for(i=1;i<=n;i++) { k=o[i]; split(k,a,"\t"); q=0; v=0
        p = e[k SUBSEP 0]=="" && e[k SUBSEP 1]!=""; h = k SUBSEP p
        if(e[h]=="plantage") q=1
        if(e[h]=="joue") { v = ms[h]+0>0 ? int(1000/ms[h]+.5) : 0; if(v>60) v=60; q = v>=40 ? 5 : v>=30 ? 4 : v>=20 ? 3 : v>=10 ? 2 : 1
            if(g[h]+0 && q>2) q=2
            if(q==5 && !humain[k]) q=4; if(max[k] && q>max[k]) q=max[k] }
        if(q) printf "    { \"%s\", \"%s\", %d, %d, %d, %d, %d, %d },\n", a[1], a[2]=="-" ? "" : a[2], q, j[h], v, m[h]+0, p, humain[k]+0 > table
        printf "| %s | %s | %s | %s | %s |\n", a[1], a[2]=="-" ? "Vanilla" : a[2], q ? noms[q] (p ? " on shadPS4" : "") : "Non testée", e[h]=="joue" ? ms[h] : "-", rem[k] > md }
}' $T/liste.txt $([ -f $T/remarques.tsv ] && echo $T/remarques.tsv) $T/resultats.tsv
echo "$(grep -c '{ "' ps4/lanceur/compat_table.h) combinaisons dans la table"
