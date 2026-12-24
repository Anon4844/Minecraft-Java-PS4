#!/bin/bash
# Les traductions : autant de lignes que le français, et les mêmes %s/%d… dans le même ordre.
cd "$(dirname "$0")/../../ps4/lanceur/langues" && awk '
function formats(s,   r) { gsub(/%%/, "", s); while(match(s, /%[-+0# ]*[0-9]*(\.[0-9]+)?(ll|l)?[sdiufcxX]/)) { r = r substr(s, RSTART, RLENGTH) " "; s = substr(s, RSTART + RLENGTH) } return r }
FNR == NR { fr[FNR] = formats($0); n = FNR; next }
FNR == 1 { nb++ }
formats($0) != fr[FNR] { print "FAUTE " FILENAME ":" FNR " : formats différents du français"; f++ }
{ lignes[FILENAME] = FNR }
END { for(l in lignes) if(lignes[l] != n) { print "FAUTE " l " : " lignes[l] " lignes pour " n; f++ }
      print "langues : " nb " traductions, " n " phrases, " f + 0 " faute(s)"; exit f > 0 }' fr.txt $(ls *.txt | grep -v '^fr\.txt$')
