#!/usr/bin/env bash
# Compte honnête du top 100 (Modrinth) d'après les essais sur console : build/top100/bilan.tsv et un résumé.
# Niveau du dernier essai joué, selon la croisière ; un parcours automatique ne dépasse pas Or.
# vus.tsv (pack, date, niveau 0 à 4, ms, ce qui a été vu) : parties jouées en regardant l'écran (tests/joueur, ou une personne). Elles seules prouvent qu'un pack se joue.
# Un parcours de manette à l'aveugle (nuit.sh) ne prouve que le lancement : « lancé, à rejouer », jamais compté comme jouable.
# mods_eteints.tsv (pack, mod éteint par nous, niveau maximal, fin) : un essai fait avant « fin » n'avait pas ce mod. Il est plafonné et compté À PART, jamais parmi les compatibles.
cd "$(dirname "$0")/../.."; T=tests/compatibilite
cat build/nuit/*.tsv | awk -F'\t' '$1 ~ /^2026-/ && NF>=9' | sort -u | sort -t$'\t' -k1,1 -s > build/top100/essais.tmp
awk -F'\t' -v OFS='\t' '
FILENAME ~ /mods_eteints/ { if($0 !~ /^#/ && NF>=4) { n[$1]++; mod[$1,n[$1]]=$2; cap[$1,n[$1]]=$3; fin[$1,n[$1]]=$4 }; next }
FILENAME ~ /vus\.tsv/ { if($0 !~ /^#/ && NF>=4) { vu[$1]=$3; vms[$1]=$4 }; next }
FILENAME ~ /essais\.tmp/ { e[$2]=$3; if($3=="joue") { d[$2]=$1; ms[$2]=$7 ; g[$2]=$8 }; next }
{ p=$2; q=0; hors=""; if(p in d && ms[p]+0>0) { v=1000/ms[p]; q = v>=30 ? 4 : v>=20 ? 3 : v>=10 ? 2 : 1; if(g[p]+0 && q>2) q=2
    for(i=1;i<=n[p];i++) if(d[p] < fin[p,i]) { hors=hors (hors ? ", " : "") mod[p,i]; if(q>cap[p,i]) q=cap[p,i] } }
  etat = !(p in e) ? "jamais essayé" : !q ? "ne marche pas encore (" e[p] ")" : hors ? "incomplet" : "lancé, à rejouer"
  if(p in vu) { q=vu[p]; ms[p]=vms[p]; if(q>=2) { etat="complet"; hors="" } else { etat="ne marche pas encore (vu à l\047écran)"; q=0 } }
  c[etat ~ /^ne/ ? "ne marche pas encore" : etat]++; if(q) l[etat,q]++; print $1,p,etat,q ? N[q] : "-",q ? ms[p] : "-",hors > "build/top100/bilan.tsv" }
BEGIN { split("Cassé|Bronze|Argent|Or",N,"|") }
END { for(i=4;i;i--) if(l["complet",i]) s=s " " l["complet",i] " " N[i]; print "Joués en regardant l\047écran, tous mods allumés : " c["complet"]+0 " (" substr(s,2) ")"
  print "Lancés à l\047aveugle, à rejouer : " c["lancé, à rejouer"]+0; print "À part, un mod éteint pendant l\047essai : " c["incomplet"]+0; print "Ne marche pas encore : " c["ne marche pas encore"]+0; print "Jamais essayé sur console : " c["jamais essayé"]+0 }' $T/mods_eteints.tsv $T/vus.tsv build/top100/essais.tmp build/top100/modrinth100.tsv
rm -f build/top100/essais.tmp
