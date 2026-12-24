#!/usr/bin/env bash
# Le parcours de test_lanceur.sh pour la variante publique, qui n'a pas d'atelier SSH : les boutons sont les touches de
# ShadPS4, envoyées à son écran virtuel (xdotool), et l'on juge aux fichiers et au journal. CAPTURES=dossier : images.
cd "$(dirname "$0")/.."; S="${TMPDIR:-/tmp}/lanceur_$$"; mkdir -p "$S/mcps4/launcher"; cp -r build/lanceur_jars "$S/mcps4/launcher/ps4"
echo fr > "$S/mcps4/launcher/langue.txt"      # la console de l'émulateur parle anglais : les essais lisent le français
trap 'rm -rf "$S"' EXIT
XDO="${XDO:-$(command -v xdotool || ls -d /nix/store/*-xdotool-*/bin/xdotool 2>/dev/null | head -1)}"; [ -x "$XDO" ] || { echo "xdotool introuvable"; exit 2; }
A="$S/mcps4/launcher/instances/Essai a supprimer"; mkdir -p "$A/.minecraft/saves/monde"
printf '{ "components": [ { "uid": "net.minecraft", "version": "1.8.9" } ], "formatVersion": 1 }\n' > "$A/mmc-pack.json"
printf '[General]\nname=Essai a supprimer\n' > "$A/instance.cfg"
RUN="$PWD/build/ps4_run/lanceur"; D="$RUN/home/shadPS4/data/mcps4"; J="$D/journal.txt"
rm -f "$RUN/log.txt" "$J"
MOTEUR="${MOTEUR:-hotspot_public}" RESEAU=1 DATA="$S" RELANCE=1 TIMEOUT="${DUREE:-150}" bash ps4/run_shadps4.sh lanceur - > build/ps4_run/lanceur.txt 2>&1 & E=$!
fin() { pkill -f "$RUN/game/eboot.bin"; wait $E; }
echec() { echo "ECHEC : $1"; fin; echo "LAUNCHER ECHEC"; exit 1; }
attendre() { local i; for i in $(seq "$2"); do sleep .5; eval "$1" && return 0; done; return 1; }
t() {       # touche de ShadPS4 : n croix, v carré
    local x w; x="$(grep -aoP 'Xwayland server on \K:[0-9]+' "$RUN/log.txt" | head -1)"; [ -n "$x" ] || x="$(grep -aoP 'Starting Xwayland on \K:[0-9]+' "$RUN/log.txt" | head -1)"
    DISPLAY="$x" "$XDO" keydown "$1"; sleep .15; DISPLAY="$x" "$XDO" keyup "$1"; sleep "${2:-2}"
}
photo() {
    [ -n "${CAPTURES:-}" ] || return 0; mkdir -p "$CAPTURES"
    local w; w="$(grep -aoP "compositor on wayland display '?\K[a-z0-9-]+" "$RUN/log.txt" | head -1)"
    GAMESCOPE_WAYLAND_DISPLAY="$w" gamescopectl screenshot "$(realpath "$CAPTURES")/$1.png" > /dev/null 2>&1; sleep .7
}
attendre 'grep -aq "atelier: adresse" "$J" 2>/dev/null' 90 || echec "le launcher n'a pas démarré"
sleep 6; photo accueil
t j 1                                  # la première touche est perdue : une sans effet
t v; photo options; for i in $(seq "${BAS:-2}"); do t Down 1; done      # « Supprimer » : dernière des options
t n; photo suppression; t Right 1; t n 3; photo supprimee
[ ! -e "$D/launcher/instances/Essai a supprimer" ] || echec "le dossier de l'instance est resté"
echo "instance supprimée"
t n 10; photo versions; t n 10; photo chargeurs; t n 8; photo creee
[ -n "$(ls "$D/launcher/instances" 2>/dev/null)" ] || echec "aucune instance créée (liste des versions non reçue ?)"
echo "instance créée : $(ls "$D/launcher/instances")"
t n 15; photo telechargement
attendre 'grep -aq "Created: 512x512" "$J" 2>/dev/null' 160 || echec "le jeu n'a pas démarré"
echo "jeu lancé"
grep -aqE "atelier: ssh|Atelier pret|ssh: pret" "$J" && echec "le SSH a démarré"
echo "aucun SSH, malgré ssh.actif"; sleep 3; photo jeu; fin; echo "LAUNCHER OK"
