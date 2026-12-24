#!/usr/bin/env bash
# Tant que le dépôt est privé : pose le jeton de LECTURE (secret_ssh/github_lire.txt) sur nos consoles, par le FTP de GoldHEN.
# jeton_console.sh ADRESSE... ; RETIRER=1 : l'enlève, une fois le dépôt public.
set -eu; cd "$(dirname "$0")/../.."; J=secret_ssh/github_lire.txt
for h in "$@"; do F="ftp://$h:2121/data/mcps4/"
    if [ -n "${RETIRER:-}" ]; then curl -sS -Q "DELE /data/mcps4/maj_jeton.txt" "$F" > /dev/null && echo "$h : retiré"; continue; fi
    grep -qxE '[A-Za-z0-9_]{20,255}' "$J" || { echo "ECHEC : $J absent, ou autre chose que le jeton seul sur une ligne" >&2; exit 1; }
    curl -sS --connect-timeout 8 -T "$J" "${F}maj_jeton.txt" && echo "$h : jeton posé"
done
