#!/usr/bin/env bash
# Parcours complet du launcher dans l'émulateur : suppression d'une instance d'essai puis, depuis un dossier vide,
# version, chargeur, création, téléchargement, jeu. CAPTURES=dossier : une image de chaque écran traversé.
case "${MOTEUR:-}" in *_public) exec bash "$(dirname "$0")/test_lanceur_public.sh" ;; esac      # pas de SSH : autre pilotage
cd "$(dirname "$0")/.."; S="${TMPDIR:-/tmp}/lanceur_$$"; mkdir -p "$S/mcps4/launcher"
echo fr > "$S/mcps4/launcher/langue.txt"      # la console de l'émulateur parle anglais : les essais lisent le français
if [ -n "${PAQUET:-}" ]; then echo ancien > "$S/mcps4/nouveau.elf"; else cp -r build/lanceur_jars "$S/mcps4/launcher/ps4"; fi      # PAQUET=1 : le PKG doit poser ses jars lui-même
trap 'rm -rf "$S"' EXIT
# Une instance faite pour être effacée
A="$S/mcps4/launcher/instances/Essai a supprimer"; mkdir -p "$A/.minecraft/saves/monde" "$A/.minecraft/mods"
printf '{ "components": [ { "uid": "net.minecraft", "version": "1.8.9" } ], "formatVersion": 1 }\n' > "$A/mmc-pack.json"
printf '[General]\nname=Essai a supprimer\n' > "$A/instance.cfg"; echo monde > "$A/.minecraft/saves/monde/level.dat"; echo mod > "$A/.minecraft/mods/essai.jar"
export HOTE=127.0.0.1 CONNUS="$S/connus"
a() { timeout 8 bash ps4/atelier.sh "$@" 2>&1; }
t() { a touche "$1"; echo "$1"; }
attendre() { local i; for i in $(seq "$2"); do sleep .5; a lanceur | tee "$S/ou" | grep -q "$1" && { cat "$S/ou"; return 0; }; done; echo "ECHEC, attendu $1 : $(cat "$S/ou")"; return 1; }
passerConseils() {      # l'écran « mods conseillés » d'avant le premier jeu : on joue sans rien ajouter
    local i e; for i in $(seq 30); do sleep .5; e="$(a lanceur)"; case "$e" in conseils*'tache 0'*) echo "$e"; t bas; sleep .5; a lanceur; t croix; return 0 ;; *'Mo'[!d]*|*textures*) return 0 ;; esac; done; echo "$e"; return 0; }
photo() {      # écran virtuel de l'émulateur
    [ -n "${CAPTURES:-}" ] || return 0; sleep .7; mkdir -p "$CAPTURES"
    local w; w="$(grep -aoP "compositor on wayland display '?\K[a-z0-9-]+" build/ps4_run/lanceur/log.txt | head -1)"
    GAMESCOPE_WAYLAND_DISPLAY="$w" gamescopectl screenshot "$(realpath "$CAPTURES")/$1.png" > /dev/null 2>&1; sleep .5
}
MOTEUR="${MOTEUR:-hotspot_propre}" RESEAU=1 DATA="$S" RELANCE=1 SHOT="${SHOT:-}" TIMEOUT="${DUREE:-135}" bash ps4/run_shadps4.sh lanceur - > build/ps4_run/lanceur.txt 2>&1 & E=$!
rc=1
abandon() { pkill -f "$PWD/build/ps4_run/lanceur/game/eboot.bin"; wait $E; echo "LAUNCHER ECHEC"; exit 1; }
attendre '^instances, 1/1 « Essai a supprimer »' 40 && sleep 2 && photo accueil_essai && t carre && attendre '^options, 1/[0-9]* « Jouer »' 10 && t haut && photo options \
  && t croix && attendre 'choix « Annuler »' 10 && photo suppression && t droite && attendre 'choix « Supprimer »' 10 && t croix && attendre '^instances, 1/2 .*Instance supprimée' 20 && photo supprimee || abandon
[ ! -e "build/ps4_run/lanceur/home/shadPS4/data/mcps4/launcher/instances/Essai a supprimer" ] || { echo "ECHEC, le dossier de l'instance est resté"; abandon; }
sleep 1 && t croix && attendre '^versions, .*« 1.8.9 ».*tache 0' 30 && photo versions && sleep 2 && t croix && attendre '^chargeurs, .*« Forge ».*tache 0' 40 && photo chargeurs \
  && sleep 2 && t croix && attendre 'Instance créée' 20 && photo instance_creee && sleep 2 && t croix && passerConseils && attendre ' Mo\|textures\|[0-9]/[0-9][0-9]' 40 && photo telechargement && rc=0 || abandon
date +%T; av=; fixe=0; for i in $(seq 220); do sleep 1; grep -aq 'Created: 512x512' build/ps4_run/lanceur/home/shadPS4/data/mcps4/journal.txt 2>/dev/null && { echo "jeu lancé"; break; }
  [ $((i % 5)) = 0 ] || continue; e=$(a lanceur | tail -n 1; stat -c %s build/ps4_run/lanceur/home/shadPS4/data/mcps4/journal.txt 2>/dev/null); [ "$e" = "$av" ] && fixe=$((fixe + 5)) || { fixe=0; echo "$e" | head -1 | cut -c1-140; }; av=$e; [ $fixe -lt 45 ] || { echo "plus rien n'avance"; break; }; done; date +%T
[ -n "${GARDER:-}" ] || pkill -f "$PWD/build/ps4_run/lanceur/game/eboot.bin"; wait $E
grep -aq 'Created: 512x512' build/ps4_run/lanceur/home/shadPS4/data/mcps4/journal.txt 2>/dev/null || rc=1
[ $rc = 0 ] && echo "LAUNCHER OK" || echo "LAUNCHER ECHEC"; exit $rc
