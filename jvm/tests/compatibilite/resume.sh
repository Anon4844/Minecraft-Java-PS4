#!/usr/bin/env bash
# Tire de resultats.tsv la table du launcher (ps4/lanceur/compat_table.h) et le tableau build/github/compat.md.
# Pour chaque version et chargeur : le dernier essai joué ; sinon le dernier plantage ; un essai « delai » seul ne compte pas (non testée).
#   niveau 4 : au moins 40 images/s, sans erreur grave ; 3 : au moins 25 ; 2 : jouable mais plus lent, ou erreurs notées ; 1 : ne va pas jusqu'au jeu
# Remarques du tableau : remarques.tsv (version, chargeur ou -, texte).
cd "$(dirname "$0")/../.."; T=tests/compatibilite; mkdir -p build/github
awk -F'\t' -v table=ps4/lanceur/compat_table.h -v md=build/github/compat.md '
function voir(k) { if(!(k in vu)) { vu[k]=1; o[++n]=k } }
FILENAME ~ /liste\.txt$/ { if($0 !~ /^#/ && split($0,c,"|")>=6) voir(c[1] "\t" (c[2]=="" ? "-" : c[2])); next }
FILENAME ~ /remarques\.tsv$/ { if($0 !~ /^#/ && NF>=3) rem[$1 "\t" $2]=$3; next }
$1 ~ /^20/ { k=$2 "\t" $3; voir(k)
    if($4=="joue") { j[k]++; e[k]="joue"; m[k]=$6; ms[k]=$7; g[k]=$8 }
    else if($4=="plantage" && e[k]!="joue") e[k]="plantage" }
END { split("Ne marche pas|Moyenne|Bonne|Excellente", noms, "|")
    print "/* Produit par tests/compatibilite/resume.sh : ne pas modifier à la main. */" > table
    print "| Version | Chargeur | Verdict | ms par image | Remarque |\n|---|---|---|---|---|" > md
    for(i=1;i<=n;i++) { k=o[i]; split(k,a,"\t"); q=0; v=0
        if(e[k]=="plantage") q=1
        if(e[k]=="joue") { v = ms[k]+0>0 ? int(1000/ms[k]+.5) : 0; if(v>60) v=60; q = v>=40 && !g[k] ? 4 : v>=25 && !g[k] ? 3 : 2 }
        if(q) printf "    { \"%s\", \"%s\", %d, %d, %d, %d },\n", a[1], a[2]=="-" ? "" : a[2], q, j[k], v, m[k]+0 > table
        printf "| %s | %s | %s | %s | %s |\n", a[1], a[2]=="-" ? "sans mods" : a[2], q ? noms[q] : "Non testée", e[k]=="joue" ? ms[k] : "-", rem[k] > md }
}' $T/liste.txt $([ -f $T/remarques.tsv ] && echo $T/remarques.tsv) $T/resultats.tsv
echo "$(grep -c '{ "' ps4/lanceur/compat_table.h) combinaisons dans la table"
