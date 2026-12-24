#!/usr/bin/env bash
# Version Debug dans l'émulateur, avec le contenu exact du PKG public : le réglage la lance (SSH ouvert), puis la version
# normale revient (SSH fermé). Prérequis : PUBLIC=1 ps4/build_pkg.sh et ps4/debug.sh.
cd "$(dirname "$0")/../.."; S="$(mktemp -d)"; trap 'rm -rf "$S"' EXIT; mkdir -p "$S/mcps4/launcher"
cp -r --reflink=auto build/debug "$S/mcps4/debug"; cp build/public/pkg/paquet.txt "$S/mcps4/"; cp -r build/lanceur_jars "$S/mcps4/launcher/ps4"; echo fr > "$S/mcps4/launcher/langue.txt"
XDO="${XDO:-$(command -v xdotool || ls -d /nix/store/*-xdotool-*/bin/xdotool 2>/dev/null | head -1)}"
RUN="$PWD/build/ps4_run/debug"; D="$RUN/home/shadPS4/data/mcps4"; J="$D/journal.txt"; export HOTE=127.0.0.1 CONNUS="$S/connus"; rm -f "$RUN/log.txt" "$J"
SANS_SSH=1 PAQUET=1 MOTEUR=hotspot_public RESEAU=1 DATA="$S" RELANCE=1 TIMEOUT="${DUREE:-100}" bash ps4/run_shadps4.sh debug - > "$S/run.txt" 2>&1 & E=$!
t() { local x; x="$(grep -aoP 'Xwayland server on \K:[0-9]+' "$RUN/log.txt" | head -1)"; [ -n "$x" ] || x="$(grep -aoP 'Starting Xwayland on \K:[0-9]+' "$RUN/log.txt" | head -1)"; DISPLAY="$x" "$XDO" keydown "$1"; sleep .15; DISPLAY="$x" "$XDO" keyup "$1"; sleep "${2:-1}"; }
photo() { local w; n=$((n+1)); w="$(grep -aoP "compositor on wayland display '?\K[a-z0-9-]+" "$RUN/log.txt" | head -1)"; GAMESCOPE_WAYLAND_DISPLAY="$w" gamescopectl screenshot "$RUN/p$n.png" > /dev/null 2>&1; sleep .5; }
attendre() { local i; for i in $(seq "$2"); do sleep .5; eval "$1" && return 0; done; return 1; }
fin() { pkill -f "$RUN/game/eboot.bin"; wait $E; echo "$1"; [ "$1" = "DEBUG OK" ]; exit; }
ssh_ouvert() { timeout 5 bash ps4/atelier.sh etat 2> /dev/null | grep -q adresse; }
attendre 'grep -aq "atelier: adresse" "$J" 2>/dev/null' 60 || fin "ECHEC : pas de démarrage"
sleep 4; grep -aq "ssh: pret" "$J" && fin "ECHEC : SSH ouvert en version normale"; ssh_ouvert && fin "ECHEC : SSH joignable"; echo "version normale, SSH fermé"
t j; t "${OPTIONS:-Return}" 2; photo; t Up; photo; t n 1
attendre '[ -e "$D/debug.actif" ]' 10 || fin "ECHEC : le réglage n'a pas été pris"
attendre 'grep -aq "ssh: pret" "$J" && ssh_ouvert' 50 || fin "ECHEC : la version Debug n'a pas démarré"; echo "version Debug lancée par le réglage, SSH joignable"
timeout 5 bash ps4/atelier.sh lanceur | head -1; bash ps4/atelier.sh touche rond; sleep 1; bash ps4/atelier.sh touche options; sleep 2; bash ps4/atelier.sh touche haut; sleep 1; timeout 5 bash ps4/atelier.sh lanceur | head -1; bash ps4/atelier.sh touche croix
attendre '[ ! -e "$D/debug.actif" ]' 10 || fin "ECHEC : réglage resté"
sleep 8; attendre 'grep -aq "atelier: adresse" "$J"' 40; grep -aq "ssh: pret" "$J" && fin "ECHEC : SSH resté"; ssh_ouvert && fin "ECHEC : SSH joignable"; echo "retour à la version normale, SSH fermé"
fin "DEBUG OK"
