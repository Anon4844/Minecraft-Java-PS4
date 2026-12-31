#!/usr/bin/env bash
# Parle à l'atelier SSH de la console (ou de ShadPS4).
#   atelier.sh adresse IP            retient l'adresse de la console
#   atelier.sh COMMANDE...           « atelier.sh aide » liste les commandes
#   atelier.sh envoyer SOURCE... DOSSIER     fichiers ou dossiers, par SFTP
#   atelier.sh version NOUVEAU.ELF           met à jour l'atelier (puis : relancer)
#   atelier.sh recevoir CHEMIN DESTINATION
#   atelier.sh image FICHIER.png     image affichée par la console
# La clé et l'adresse sont dans secret_ssh/ ; ~/.ssh n'est jamais touché.
set -eu
D="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/secret_ssh"
if [ "${1:-}" = adresse ]; then echo "$2" > "$D/adresse"; echo "console : $2"; exit; fi
HOTE="${HOTE:-$(cat "$D/adresse" 2>/dev/null || true)}"
[ -n "$HOTE" ] || { echo "Adresse inconnue : atelier.sh adresse IP"; exit 2; }
# Consoles à ménager (secret_ssh/fragiles) : ni arrêt forcé ni ouverture à distance, qui figent l'interface et obligent à couper le courant. FRAGILE=oui pour passer outre.
if [ "${FRAGILE:-}" != oui ] && grep -qxF "$HOTE" "$D/fragiles" 2>/dev/null; then case "${1:-}" in tuer|lancer|fermer|clore|reprendre) echo "console à ménager : « $1 » refusé"; exit 3 ;; esac; fi
# Chemins avec espaces : passés par un fichier de configuration, entre guillemets
CONF="$(mktemp)"; trap 'rm -f "$CONF"' EXIT
cat > "$CONF" <<C
Host ps4
  HostName $HOTE
  Port ${PORT:-2222}
  User atelier
  IdentityFile "$D/cle"
  IdentitiesOnly yes
  IdentityAgent none
  UserKnownHostsFile "${CONNUS:-$D/consoles_connues}"
  GlobalKnownHostsFile /dev/null
  StrictHostKeyChecking accept-new
  ConnectTimeout 8
  ServerAliveInterval 15
  LogLevel ERROR
C
case "${1:-aide}" in
    envoyer) shift; scp -q -r -F "$CONF" "${@:1:$#-1}" "ps4:${!#}" ;;
    version)     # programme allégé et compressé ; mis en place seulement si la console le retrouve intact
        G="$(mktemp -d)"; "$(dirname "$0")/../tools/llvm/bin/llvm-strip" --strip-all -o "$G/v" "$2"; gzip -c "$G/v" > "$G/nouveau.gz"; T="$(stat -c %s "$G/v")"
        scp -q -F "$CONF" "$G/nouveau.gz" ps4:/data/mcps4/nouveau.gz || { rm -rf "$G"; echo "envoi coupe : version non changee"; exit 1; }
        rm -rf "$G"; R="$(ssh -F "$CONF" ps4 degzip /data/mcps4/nouveau.gz /data/mcps4/nouveau.tmp < /dev/null || true)"
        [ "$R" = "intact, $T octets" ] || { echo "envoi incomplet ($R) : version non changee"; exit 1; }
        ssh -F "$CONF" ps4 mv /data/mcps4/nouveau.tmp /data/mcps4/nouveau.elf < /dev/null; ssh -F "$CONF" ps4 rm /data/mcps4/nouveau.gz < /dev/null || true
        echo "version en place ($T octets)" ;;
    recevoir) scp -q -r -F "$CONF" "ps4:$2" "$3" ;;
    image) ssh -F "$CONF" ps4 ecran | ffmpeg -loglevel error -y -f image2pipe -c:v ppm -i - "$2" ;;
    piloter) ssh -F "$CONF" ps4 piloter ;;
    *) ssh -F "$CONF" ps4 "${@:-aide}" < /dev/null ;;
esac
