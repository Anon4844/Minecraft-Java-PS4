#!/usr/bin/env bash
# Les quatre moteurs publics à la fois, puis, avec PAQUET=1, le PKG et la mise à jour signée (build/public, build/release).
set -u; cd "$(dirname "$0")/.."; L=build/journaux; mkdir -p "$L"; p=()
# les bibliothèques Java d'abord : oubliées, le paquet partait avec celles de la fois d'avant
{ bash ps4/build_lwjgl.sh && bash ps4/lanceur/jars.sh; } > "$L/jars.txt" 2>&1 || { echo "bibliotheques Java ECHEC : $L/jars.txt"; exit 1; }
[ -z "$(find ps4/java ps4/java_lanceur ps4/java_lwjgl ps4/java_lwjgl3 ps4/java_lwjgl34 -name '*.java' -newer build/lanceur_jars/ps4.jar)" ] || { echo "bibliotheques Java perimees"; exit 1; }
for m in hotspot hotspot17 hotspot21 hotspot25; do PUBLIC=1 MOTEUR=$m JOBS="${JOBS:-4}" nice bash ps4/build_ps4.sh > "$L/$m.txt" 2>&1 & p+=($!:$m); done
r=0; for x in "${p[@]}"; do if wait "${x%%:*}"; then echo "${x#*:} OK"; else echo "${x#*:} ECHEC : $L/${x#*:}.txt"; r=1; fi; done
[ $r = 0 ] || exit 1; [ "${PAQUET:-}" = 1 ] || exit 0
PUBLIC=1 bash ps4/build_pkg.sh > "$L/pkg.txt" 2>&1 && ENTREE="$PWD/build/public" bash ps4/lanceur/signer_maj.sh > "$L/maj.txt" 2>&1; r=$?
tail -qn1 "$L/pkg.txt" "$L/maj.txt"; exit $r
