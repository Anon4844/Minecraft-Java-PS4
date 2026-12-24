#!/usr/bin/env bash
# Joue les combinaisons de liste.txt sur une console et note le résultat : HOTE=... campagne.sh [LISTE] [FILTRE]
# Chaque essai part d'un dossier neuf (essais/), sans monde ; les fichiers du jeu doivent déjà être sur la console.
# Résultats : resultats.tsv (une ligne par essai, date comprise), journaux et images dans build/compat/.
cd "$(dirname "$0")/../.."; T=tests/compatibilite; D0=build/lanceur_pc/data; D=build/lanceur_pc/c_$HOTE; R=/data/mcps4/launcher; O=build/compat; TOUR=$(date +%d%H%M); mkdir -p $O $D; S="$(mktemp -d)"; trap 'rm -rf "$S"' EXIT
# dossier de travail propre à chaque console : deux campagnes peuvent tourner ensemble
for x in assets libraries meta ps4 instances; do ln -sfn ../data/$x $D/$x; done; cp build/lanceur_pc/lanceur $D/lanceur
a() { timeout 60 bash ps4/atelier.sh "$@" 2>/dev/null; }
grep -v '^#' "${1:-$T/liste.txt}" | grep -e "${2:-.}" > "$S/liste"
while IFS='|' read -r mc ch inst pad attente limite <&3; do
    n="${mc}_${ch:-seul}"; o=$O/$n; rm -rf "$o"; mkdir -p "$o"; e="$S/essais/${n}_$TOUR"; mkdir -p "$e/mods"
    $D/lanceur $D preparer "$inst" > "$o/preparer.txt" 2>&1 || { echo "$n : preparation refusee"; continue; }
    cp "$D/instances/$inst/.minecraft/options.txt" "$e/"; cp "$D/instances/$inst/.minecraft/mods/"*.jar "$e/mods/" 2>/dev/null
    [ -d "$D/instances/$inst/.minecraft/config" ] && cp -r "$D/instances/$inst/.minecraft/config" "$e/"      # réglages écrits par le launcher (fml.toml, splash.properties, forge.cfg)
    for x in $(seq 9); do grep -q '^pauseOnLostFocus' "$e/options.txt" && break; echo 'pauseOnLostFocus:false' >> "$e/options.txt"; done
    sed "0,/^attendre [0-9]/s/^attendre [0-9].*/attendre $attente/" $T/$pad.pad > "$S/essai.pad"
    sed -e "s|$D/instances/$inst/.minecraft|$R/essais/${n}_$TOUR|g; s|$D|$R|g; s|^-Xms64m|-Dps4.manette=/data/mcps4/essai.pad\n&|" $D/lancement.args > "$S/essai.args"
    [ -n "${SANS:-}" ] && sed -i "/$SANS/d" "$S/essai.args"      # essai de diagnostic : retire une option de Java, résultat non noté
    a relancer > /dev/null; sleep 6; for i in $(seq 20); do e1="$(a etat)"; [[ "$e1" =~ depuis\ ([0-9]+)\ s ]] && [ "${BASH_REMATCH[1]}" -lt 40 ] && [[ "$e1" == *"pas lance"* ]] && break; sleep 1; done
    a envoyer "$S/essais" $R && a envoyer "$S/essai.args" "$S/essai.pad" /data/mcps4 || { echo "$n : envoi rate"; rm -rf "$S/essais"; sleep 30; a etat | grep -q . && continue; echo "$n : la console ne repond plus, campagne arretee"; break; }
    rm -rf "$S/essais"; for i in 1 2 3; do a java /data/mcps4/essai.args; sleep 2; a etat | grep -q "en cours" && break; done; d=$(date +%s); vu=0; menu=; monde=; etat=delai; photo=
    while [ $(($(date +%s) - d)) -lt "$limite" ]; do sleep 2; a journal 900000 > "$o/t"; k=$(stat -c %s "$o/t"); [ "$k" -gt 0 ] || continue
        if [ "$k" -lt 850000 ] && ! grep -aq "atelier: java" "$o/t"; then a recevoir /data/mcps4/journal.1.txt "$o/journal.txt"; etat=plantage; break; fi
        vu=$k; mv "$o/t" "$o/journal.txt"; s=$(($(date +%s) - d))
        [ -z "$menu" ] && grep -aq 'manette: creation' "$o/journal.txt" && menu=$((s - attente / 1000)) && a image "$o/menu.png"
        [ -z "$monde" ] && grep -aq 'manette: monde' "$o/journal.txt" && monde=$s
        [ -z "$photo" ] && grep -aq 'manette: mesure' "$o/journal.txt" && photo=1 && a image "$o/jeu.png"
        grep -aq 'manette: pause' "$o/journal.txt" && etat=joue && break
    done; rm -f "$o/t"; [ $etat = plantage ] || a image "$o/fin.png"
    ms=$(awk '/manette: mesure/{m=1} /manette: fini/{m=0} m&&/gfx: image/{s+=$3;n++} END{if(n) printf "%.1f", s/n}' "$o/journal.txt")
    g=$(grep -acE 'PLANTAGE|Minecraft Crash Report|/FATAL|UnsatisfiedLink|OutOfMemory|NoSuchMethodError' "$o/journal.txt")
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$(date +%F)" "$mc" "${ch:--}" $etat "${menu:--}" "${monde:--}" "${ms:--}" "$g" "$HOTE" >> "$([ -n "${SANS:-}" ] && echo /dev/null || echo $T/resultats.tsv)"; echo "$n : $etat, menu ${menu:--} s, monde ${monde:--} s, ${ms:--} ms, $g graves"
done 3< "$S/liste"
a relancer > /dev/null; echo CAMPAGNE FINIE
