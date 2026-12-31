#!/usr/bin/env bash
# Verse dans resultats.tsv les essais de dix minutes réussis (nuit.sh, TOURS=15, RES=build/nuit/preuves.tsv), une seule fois chacun, puis refait la table.
# Les lignes « graves » de ces journaux (JNA absent, noms de classes) n'ont pas empêché dix minutes de jeu : elles ne comptent pas ici.
cd "$(dirname "$0")/../.."; T=tests/compatibilite/resultats.tsv
awk -F'\t' -v OFS='\t' 'FNR==NR { if($9 ~ /10 min/) vu[$2 FS $3]=1; next }
  $3=="joue" && $2 ~ /^[0-9][0-9.]*_/ { split($2,a,"_"); c = a[2]=="seul" ? "-" : a[2]; if(vu[a[1] FS c]++) next
    f="build/nuit/" $2 "/pire.txt"; n=0; if((getline l < f) > 0) { split(l,b," "); n=b[2]+0 } close(f)
    if(n >= 540) print substr($1,1,10), a[1], c, "joue", $4, $5, $7, 0, "PS4, 10 min" }' $T build/nuit/preuves.tsv > build/nuit/preuves_neuves.tsv
cat build/nuit/preuves_neuves.tsv >> $T; echo "$(grep -c . build/nuit/preuves_neuves.tsv) preuve(s) ajoutée(s)"; bash tests/compatibilite/resume.sh
