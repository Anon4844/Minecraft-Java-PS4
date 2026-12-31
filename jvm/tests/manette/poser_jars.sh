#!/usr/bin/env bash
# Envoie seulement les jars de la couche LWJGL sur la console HOTE, l'Atelier étant au repos.
cd "$(dirname "$0")/../.."; for j in lwjgl3-recent.jar lwjgl3-glfw.jar lwjgl-ps4.jar lwjgl-3.2.2.jar; do timeout 25 bash ps4/atelier.sh rm /data/mcps4/launcher/ps4/$j > /dev/null 2>&1; timeout 25 bash ps4/atelier.sh envoyer build/lanceur_jars/$j /data/mcps4/launcher/ps4 > /dev/null 2>&1 || echo "$j rate"; done
