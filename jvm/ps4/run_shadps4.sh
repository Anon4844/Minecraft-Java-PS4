#!/usr/bin/env bash
# Lance un programme Java dans ShadPS4 avec l'exécutable de build_ps4.sh.
# Usage : run_shadps4.sh NOM ARGS_FILE [FICHIER_OU_DOSSIER...]
#   NOM        nom de l'essai (dossier build/ps4_run/NOM)
#   ARGS_FILE  options de la VM, classe et arguments, un par ligne (java.args)
#              (- : aucun, le programme ouvre alors son atelier SSH)
#   le reste   copié dans /app0
# RELANCE=1 : l'écran virtuel survit quand le programme se relance (atelier).
# Variables : TIMEOUT (60 s par défaut), DATA (dossier copié dans /data au départ).
set -eu
MOTEUR="${MOTEUR:-jamvm}"    # MOTEUR=hotspot : exécutable avec JIT
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SHAD="$(ls "$ROOT"/tools/shadps4/cache/appimage-run/*/usr/bin/shadps4 | head -1)"
NAME="$1"; ARGS="$2"; shift 2
RUN="$ROOT/build/ps4_run/$NAME"; GAME="$RUN/game"
LIB="$ROOT/tools/jdk8/jre/lib"

rm -rf "$RUN"; mkdir -p "$GAME/jre/lib/ext" "$GAME/jre/lib/amd64" "$RUN/home"
cp "$ROOT/build/ps4_${MOTEUR/jamvm/jvm}/eboot.bin" "$GAME/"
# Java 17, 21 et 25 : leurs propres classes, à la place de celles de Java 8
[ "$ARGS" = - ] || cp "$ARGS" "$GAME/java.args"
# JRE réduit : sans interface graphique ni bibliothèques Linux
case "$MOTEUR" in hotspot17*|hotspot21*|hotspot25*) JRE=jre17; case "$MOTEUR" in *21*) JRE=jre21 ;; *25*) JRE=jre25 ;; esac; rm -rf "$GAME/jre"; cp -r --reflink=auto "$ROOT/build/$JRE" "$GAME/" ;; *)
cp --reflink=auto "$LIB"/{rt,jce,jsse,charsets,resources}.jar "$GAME/jre/lib/"
cp -r "$LIB"/{security,meta-index,tzdb.dat,currency.data,net.properties,logging.properties,content-types.properties,calendars.properties,management} "$GAME/jre/lib/"
cp "$LIB"/ext/{sunjce_provider,sunec,localedata}.jar "$GAME/jre/lib/ext/"
;; esac
for f in "$@"; do cp -r --reflink=auto "$f" "$GAME/"; done
# PAQUET=1 : le contenu exact du PKG (build/pkg) à la place
[ -z "${PAQUET:-}" ] || { rm -rf "$GAME"; cp -r --reflink=auto "${PAQUET_DE:-$ROOT/build/$(case "${MOTEUR:-}" in *_public) echo public/;; esac)pkg}" "$GAME"; rm -f "$GAME"/*.gp4 "$GAME"/*.txt.log; }

# Sans ces dossiers, ShadPS4 demande à chaque essai s'il faut migrer d'anciennes
# sauvegardes, et attend la réponse.
for u in 1000 1001 1002 1003; do
    mkdir -p "$RUN/home/shadPS4/home/$u"/{savedata,trophy,inputs}
done
mkdir -p "$RUN/home/shadPS4/data/mcps4"; [ -n "${SANS_SSH:-}" ] || : > "$RUN/home/shadPS4/data/mcps4/ssh.actif"      # accès distant, coupé sans ce fichier
if [ -n "${DATA:-}" ]; then mkdir -p "$RUN/home/shadPS4/data"; cp -r --reflink=auto "$DATA"/. "$RUN/home/shadPS4/data/"; fi
set +e
# La surveillance tourne en arrière-plan.
# Elle l'arrête à la fin du programme, car il reste parfois bloqué à la sortie.
(
    while ! grep -aq "Exiting with status code" "$RUN/log.txt" 2>/dev/null; do sleep 0.3; done
    sleep 1; pkill -KILL -f "$GAME/eboot.bin"
) &
WATCH=$!
# Écran virtuel : aucune fenêtre n'apparaît sur le bureau. SHOW=1 pour voir l'essai.
SCREEN=()
if [ -z "${SHOW:-}" ]; then
    SCREEN=(gamescope --backend headless -W 1280 -H 720 --)
    # le premier processus se termine : un autre garde l'écran ouvert
    [ -z "${RELANCE:-}" ] || SCREEN+=(bash -c '"$@"; sleep 600' garde)
    export SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy     # ni fenêtre ni bruit sur le bureau
    unset WAYLAND_DISPLAY DISPLAY
fi
# SHOT="n m ..." : captures de l'écran virtuel après n, m... secondes (RUN/shot.png, shot1.png...)
# ou "@mot" : quand le scénario de manette dit ce mot
# ou "+texte" : 3 s après que le programme a écrit ce texte (sans espace)
if [ -n "${SHOT:-}" ] && [ -z "${SHOW:-}" ]; then
    ( n=; t=0; for s in $SHOT; do case $s in
          @*) while ! grep -aq "manette: ${s#@}," "$RUN/log.txt"; do sleep 0.2; done ;;
          +*) while ! grep -aqF "] ${s#+}" "$RUN/log.txt"; do sleep 0.2; done; sleep 3 ;;
          *) sleep $((s-t)); t=$s ;; esac
      W="$(grep -aoP "compositor on wayland display '?\K[a-z0-9-]+" "$RUN/log.txt" | head -1)"
      GAMESCOPE_WAYLAND_DISPLAY="$W" gamescopectl screenshot "$RUN/shot$n.png" > "$RUN/shot.txt" 2>&1; n=$((n+1)); done ) &
    CAPTURE=$!
fi
# HotSpot provoque des erreurs mémoire exprès ; le suivi habituel de ShadPS4 les prend
# pour celles de la carte graphique et les rejoue sans fin.
UFFD=false; case $MOTEUR in hotspot*) UFFD=true ;; esac
# RESEAU=1 : noms de machines et téléchargements (coupés sinon)
NET=false; [ -z "${RESEAU:-}" ] || NET=true
echo "{\"GPU\":{\"userfaultfd\":$UFFD},\"Network\":{\"connected_to_network\":$NET}}" > "$RUN/home/shadPS4/config.json"
XDG_CACHE_HOME="$ROOT/tools/shadps4/cache" XDG_DATA_HOME="$RUN/home" \
    timeout -k 5 "${TIMEOUT:-60}" "${SCREEN[@]}" ${WRAP:-} "$SHAD" "$GAME/eboot.bin" < /dev/null > "$RUN/log.txt" 2>&1
kill "$WATCH" ${CAPTURE:-} 2>/dev/null
RC="$(grep -ao "Exiting with status code [0-9]*" "$RUN/log.txt" | head -1 | grep -o "[0-9]*$")"
RC="${RC:-aucun (plantage ou délai dépassé)}"
sed 's/\x1b\[[0-9;]*m//g' "$RUN/log.txt" | grep -a -oP '\[Tty\].*log_flush: \[std(out|err)\] \K.*' > "$RUN/tty.txt"
echo "Programme : code de sortie $RC ; journal $RUN/log.txt"
cat "$RUN/tty.txt"
