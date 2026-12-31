#!/usr/bin/env bash
# Dépose la mise à jour signée de build/release/ là où le launcher l'aurait téléchargée : elle est prise à son prochain
# démarrage, avec le même retour à l'ancienne version si elle ne démarre pas. Pour une console dont la version ne sait pas
# encore lire le dépôt privé. deposer_maj.sh ADRESSE... (FTP de GoldHEN, launcher fermé) ou DOSSIER=copie_de_data_mcps4.
set -eu; cd "$(dirname "$0")/../.."; R="${RELEASE:-build/release}"; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
V="$(sed -n 's/^version //p' "$R/maj.txt")"; [ -n "$V" ] || { echo "ECHEC : pas de version dans $R/maj.txt" >&2; exit 1; }
echo "pret $V" > "$W/etat"
while read -r mot nom taille sha dest reste; do [ "$mot" = fichier ] || continue
    n="$W/$(tr / _ <<< "$dest").nv"; gzip -dc "$R/$nom.gz" > "$n"
    [ "$(sha256sum < "$n" | cut -d' ' -f1) $(stat -c %s "$n")" = "$sha $taille" ] || { echo "ECHEC : $nom ne correspond pas au manifeste" >&2; exit 1; }
    echo "0 $taille $dest" >> "$W/etat"
done < "$R/maj.txt"
printf '%s' "$V" > "$W/maj_version.nv"; echo "0 ${#V} maj_version" >> "$W/etat"
if [ -n "${DOSSIER:-}" ]; then mkdir -p "$DOSSIER/maj"; cp "$W"/*.nv "$DOSSIER/maj/"; cp "$W/etat" "$DOSSIER/maj/"; echo "$DOSSIER : $V déposée"; fi
for h in "$@"; do F="ftp://$h:2121/data/mcps4/maj/"
    taille() { curl -sSI --connect-timeout 8 "$F$1" 2> /dev/null | tr -d "\r" | sed -n "s/^Content-Length: //p"; }
    curl -sS --connect-timeout 8 "$F" -Q "-*DELE /data/mcps4/maj/etat" > /dev/null 2>&1 || true        # pas d'ancien état pendant la copie
    for f in "$W"/*.nv; do n="$(basename "$f")"; s="$(stat -c %s "$f")"
        # un fichier de même taille laissé par une copie coupée est gardé : le launcher revérifie les tailles, REFAIRE=1 renvoie tout
        [ -z "${REFAIRE:-}" ] && [ "$(taille "$n")" = "$s" ] && continue
        for essai in 1 2 3; do curl -sS --connect-timeout 8 --speed-limit 1000 --speed-time 20 --ftp-create-dirs -T "$f" "$F" || true; t="$(taille "$n")"; [ "$t" != "$s" ] || break; sleep 2; done
        [ "$t" = "$s" ] || { echo "ECHEC : $h, $n incomplet ($t)" >&2; exit 1; }
    done
    curl -sS -T "$W/etat" "$F"; echo "$h : $V déposée, prise au prochain démarrage du launcher"      # en dernier : sans lui, rien n'est pris
done
