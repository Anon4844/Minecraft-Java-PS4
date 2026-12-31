#!/usr/bin/env bash
# Table des fonctions de la libc de la console données telles quelles aux bibliothèques Linux : generer.sh SORTIE.c
# fonctions.list : les noms voulus. Sautés : ceux que la chaîne n'a pas, et ceux que linux.c traduit. Ceux du seul système que le premier paquet publié
# ne demandait pas sont facultatifs (weak) : une mise à jour doit se charger dans ce paquet-là.
set -eu; cd "$(dirname "$0")"; TC=../../tools/oo/OpenOrbis/PS4Toolchain/lib; NM="${NM:-nm}"
"$NM" "$TC/libc.a" 2>/dev/null | awk '$2 ~ /^[TWDBRV]$/ {print $3}' | sort -u > "$1.a"
{ cat "$1.a"; "$NM" -D "$TC/libkernel.so" 2>/dev/null | awk '{print $NF}'; } | sort -u > "$1.la"
grep -oE 'X\("[A-Za-z0-9_]+"' linux.c | cut -d'"' -f2 | sort -u > "$1.x"
grep -v '^#' fonctions.list | sed '/^$/d' | sort -u | comm -12 - "$1.la" | comm -23 - "$1.x" > "$1.noms"
sort -u ../lanceur/imports_0100.txt "$1.a" | comm -23 "$1.noms" - > "$1.weak"
{ echo '/* Produit par ps4/linux/generer.sh. */'; echo '#include "../../../ps4/linux/linux_table.h"'; sed 's/.*/extern char l_&[] __asm__("&");/' "$1.noms"; sed 's/.*/#pragma weak l_&/' "$1.weak"
  echo 'const struct linux_nom linux_table[] = {'; LC_ALL=C sort "$1.noms" | sed 's/.*/    { "&", l_& },/'; echo '};'; echo 'const int linux_ntable = sizeof(linux_table) / sizeof(*linux_table);'; } > "$1"
echo "bibliotheques Linux : $(wc -l < "$1.noms") fonctions, dont $(wc -l < "$1.weak") facultatives"; rm -f "$1".{a,la,x,noms,weak}
