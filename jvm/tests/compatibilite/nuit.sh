#!/usr/bin/env bash
# Campagne de nuit sur une vraie console, sans rien demander : nuit.sh LISTE   (HOTE=adresse)
# LISTE : « version|chargeur|parcours|attente au menu (ms)|délai (s) », ou « pack:DOSSIER|...» pour un modpack installé dans build/top100/inst.
# Crée et prépare l'instance sur le PC, envoie seulement ce qui manque, joue, mesure deux fois (démarrage, puis croisière).
# FLUX=1 DEBIT=2M : envoi en douceur (la 14.00 perd son réseau avec deux flux et des milliers de petits fichiers).
# TOURS=15 : dix minutes de jeu (preuve du Platine) au lieu de 40 s ; RES=fichier pour ses résultats ; la pire image moyenne va dans build/nuit/NOM/pire.txt.
# Chaque tour finit par un appui sur « Ressusciter » : mort, le joueur laissait le jeu au repos (30 images/s) jusqu'à la fin.
# Résultats : build/nuit/resultats.tsv ; journaux et images : build/nuit/NOM/. Reprend où elle s'était arrêtée (REFAIRE=1 : tout rejouer).
cd "$(dirname "$0")/../.."; export HOTE="${HOTE:-ADRESSE_B}"; O=build/nuit; P=build/lanceur_pc/data; R=/data/mcps4/launcher; RES="${RES:-$O/resultats.tsv}"; mkdir -p $O; S="$(mktemp -d)"; trap 'rm -rf "$S"' EXIT
menager=; grep -qxF "$HOTE" secret_ssh/fragiles 2>/dev/null && menager=1      # console à ménager : muette, on la laisse tranquille
V=$O/console_$HOTE.pid; [ -f $V ] && kill -0 "$(cat $V)" 2>/dev/null && { echo "la console est déjà prise par une autre campagne"; exit 1; }; echo $$ > $V
a() { timeout ${T:-60} bash ps4/atelier.sh "$@" 2>/dev/null; }
printf 'Host ps4\n HostName %s\n Port 2222\n User atelier\n IdentityFile "%s"\n IdentitiesOnly yes\n IdentityAgent none\n UserKnownHostsFile "%s"\n GlobalKnownHostsFile /dev/null\n StrictHostKeyChecking accept-new\n ConnectTimeout 8\n ServerAliveInterval 15\n LogLevel ERROR\n' "$HOTE" "$PWD/secret_ssh/cle" "$PWD/secret_ssh/consoles_connues" > "$S/conf"
s() { PORT=${SSHP:-$([ "$HOTE" = ADRESSE_A ] && echo 2223 || echo 2230)} timeout 25 bash ps4/atelier.sh "$@" 2>/dev/null; }      # SSH permanent (payload), hors de l'application
attend() { local i; for i in $(seq $1); do [[ "$(T=8 a etat)" == *"pas lance"* ]] && return 0; sleep 1; done; return 1; }
prete() {      # l'atelier répond, Java arrêté ; figé : tué puis rouvert, une seule demande de lancement à la fois
    local k; T=8 a relancer > /dev/null; sleep 6; attend 25 && return 0
    # Jamais de fermeture ni d'ouverture à distance : l'Atelier rouvert ainsi n'a plus d'utilisateur actif et l'interface de la console plante.
    echo "  application muette : à fermer puis rouvrir à la manette, campagne arrêtée"; return 1; }
inventaire() { # tailles présentes sur la console pour les dossiers de $S/dossiers (FTP de GoldHEN : le SSH de l'application n'en liste pas certains)
    split -n l/2 "$S/dossiers" "$S/dos."; for x in "$S"/dos.*; do perl tests/compatibilite/ftp.pl liste "ftp://$HOTE:2121$R" < "$x" > "$x.k"; timeout 200 curl -K "$x.k" 2>/dev/null | tr -d '\r' | awk 'BEGIN{n=0} /^=== /{d=substr($0,5); for(i=0;i<n;i++) print t[i] " " d "/" f[i]; n=0; next} /^-/{s=$0; for(i=1;i<9;i++) sub(/^ *[^ ]+ +/, "", s); t[n]=$5; f[n++]=s}' > "$x.r" & done; wait
    cat "$S"/dos.*.r >> $O/envoye_$HOTE; rm -f "$S"/dos.*; sort -u -o $O/envoye_$HOTE $O/envoye_$HOTE; }
manque() { (cd "$1"; xargs -d'\n' stat -L -c '%s %n' < "$2" 2>/dev/null) | sort > "$S/veut"; comm -23 "$S/veut" <(sort $O/envoye_$HOTE) > "$S/manque"
    cut -d' ' -f2- "$S/manque" | awk -F/ '{d=""; for(i=1;i<NF;i++){d=d (i>1?"/":"") $i; if(!(d in v)){v[d]=1; print d}}}' > "$S/dossiers"; }
envoyer() {    # $1 : racine PC, $2 : liste de chemins relatifs. N'envoie que ce que la console n'a pas à la même taille, puis relit les tailles.
    touch $O/envoye_$HOTE; manque "$1" "$2"; [ -s "$S/manque" ] || return 0; inventaire; manque "$1" "$2"; [ -s "$S/manque" ] || return 0
    local n; n="$(wc -l < "$S/manque") fichiers, $(awk '{s+=$1} END{printf "%d", s/1e6}' "$S/manque") Mo"
    for essai in 1 2 3; do cut -d' ' -f2- "$S/manque" | split -n l/${FLUX:-2} - "$S/lot."; for x in "$S"/lot.*; do perl tests/compatibilite/ftp.pl envoi "ftp://$HOTE:2121$R" "$(realpath "$1")" < "$x" > "$x.k"; timeout 1200 curl ${DEBIT:+--limit-rate $DEBIT} -K "$x.k" > /dev/null 2>&1 & done; wait; rm -f "$S"/lot.*; inventaire; manque "$1" "$2"; [ -s "$S/manque" ] || break; done
    if [ -s "$S/manque" ]; then      # dossiers créés par l'application : seul son propre SFTP peut y écrire
        cut -d' ' -f2- "$S/manque" | awk -v p="$(realpath "$1")" -v r="$R" -F/ '{d=""; for(i=1;i<NF;i++){d=d "/" $i; if(!(d in v)){v[d]=1; print "-mkdir \"" r d "\""}} print "-rm \"" r "/" $0 "\""; print "-put \"" p "/" $0 "\" \"" r "/" $0 "\""}' > "$S/b"
        timeout 900 sftp -q -F "$S/conf" -b "$S/b" ps4 > /dev/null 2>&1; inventaire; manque "$1" "$2"; fi
    echo "  envoyé : $n, reste $(wc -l < "$S/manque")"; [ ! -s "$S/manque" ] || { head -2 "$S/manque"; return 1; }; }
grep -v '^#' "$1" > "$S/liste"
while IFS='|' read -r mc ch pad attente limite <&3; do
    [ -e $O/ARRET ] && { echo "arrêt demandé"; break; }
    [ -e $O/POSER_$HOTE ] && rm -f $O/POSER_$HOTE && prete && T=100 bash tests/suivi/poser_debug.sh > $O/pose_$HOTE.txt 2>&1       # nouveaux moteurs, entre deux essais
    case "$ch" in forge) uid=net.minecraftforge ;; neoforge) uid=net.neoforged ;; fabric) uid=net.fabricmc.fabric-loader ;; quilt) uid=org.quiltmc.quilt-loader ;; *) uid= ;; esac
    case $mc in pack:*) n="${mc#pack:}"; D=build/top100/inst/$n; inst="$(ls $D/instances | head -1)" ;; *) n="${mc}_${ch:-seul}"; D=$P; inst="N_$n" ;; esac
    [ -z "${REFAIRE:-}" ] && grep -qP "^\S+\t$(sed 's/\./\\./g' <<< "$n")\t" $RES 2>/dev/null && continue
    o=$O/$n; rm -rf "$o"; mkdir -p "$o"; dire() { printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$(date +%F_%H:%M)" "$n" "$1" "${2:--}" "${3:--}" "${4:--}" "${5:--}" "${6:--}" "$7" "$HOTE" >> $RES; echo "$(date +%H:%M) $n : $1, menu ${2:--} s, monde ${3:--} s, démarrage ${4:--} ms, croisière ${5:--} ms, ${6:--} graves $7"; }
    if [ "$D" = $P ] && [ ! -d "$P/instances/$inst" ]; then cv=; [ -z "$ch" ] || cv="$(build/lanceur_pc/lanceur $P chargeurs "$uid" "$mc" 2>/dev/null | head -1 | awk '{print $1}')"; [ -z "$ch" ] || [ -n "$cv" ] || { dire sans_chargeur; continue; }
        build/lanceur_pc/lanceur $P creer "$inst" "$mc" ${ch:+"$uid" "$cv"} > "$o/creer.txt" 2>&1; fi
    nice build/lanceur_pc/lanceur $D preparer "$inst" > "$o/preparer.txt" 2>&1 || { dire prepare_refuse "" "" "" "" "" "$(tail -1 "$o/preparer.txt" | cut -c1-160)"; continue; }
    cp $D/lancement.args "$o/pc.args"; I="$D/instances/$inst/.minecraft"; W="nuit/$n"
    # fichiers nécessaires : chemins cités par les arguments, ressources de la version, dossier du jeu
    tr ':' '\n' < "$o/pc.args" | grep -oP "(^|=|/)\K$D/(libraries|assets)/.*" | sed "s|^$D/||" | sort -u > "$S/f"; ix="$(awk '/^--assetIndex$/{getline; print}' "$o/pc.args")"
    [ -f "$D/assets/indexes/$ix.json" ] && { echo "assets/indexes/$ix.json"; grep -oP '"hash": *"\K[0-9a-f]{40}' "$D/assets/indexes/$ix.json" | sed 's|^\(..\)|assets/objects/\1/\1|'; } >> "$S/f"
    [ -d "$D/libraries" ] && grep -q 'forge\|quilt' <<< "$ch$mc$(grep -c forge "$o/pc.args" | sed 's/^0$//;s/^[1-9].*/forge/')" && (cd "$D"; find -L libraries -type f -newermt '2000-01-01' | grep -E 'forge|mcp|srg|srgutils|installertools|binarypatcher|jarsplitter|AutoRenaming|client' ) >> "$S/f"
    sort -u "$S/f" | while read -r x; do [ -f "$D/$x" ] && echo "$x"; done > "$S/g"
    prete || { echo "la console ne répond plus"; break; }
    # slim et extra : ForgeWrapper échoue si ceux déjà présents diffèrent de ceux que Forge attend ; la console les refabrique
    grep -E "^libraries/net/minecraft/client/.*(slim|extra)\\.jar(\\.cache)?\$" "$S/g" > "$S/fab"; grep -vxFf "$S/fab" "$S/g" > "$S/g2"; [ -s "$S/fab" ] && mv "$S/g2" "$S/g"
    if [ -s "$S/fab" ]; then sed "s|^|-*DELE $R/|" "$S/fab" | awk '{print "quote = \"" $0 "\""}' | sed 's|"-\*DELE|"*DELE|' > "$S/del.k"; echo "url = \"ftp://$HOTE:2121/\"" >> "$S/del.k"; timeout 60 curl -s -K "$S/del.k" > /dev/null 2>&1
        awk 'NR==FNR{x[$0]=1; next} {n=$0; sub(/^[0-9]+ /,"",n)} !(n in x)' "$S/fab" $O/envoye_$HOTE > "$S/env" && cp "$S/env" $O/envoye_$HOTE; fi
    envoyer "$D" "$S/g" || { dire envoi_rate; continue; }
    # modpack : son menu peut être changé, on ouvre donc un monde déjà créé (monde.sh) quand le jeu sait le faire
    vm=$(tr -d ' \n' < "$D/instances/$inst/mmc-pack.json" | grep -oP '"uid":"net.minecraft"[^}]*?"version":"\K[^"]+|"version":"\K[^"]+(?="[^{}]*"uid":"net.minecraft")' | head -1); qp=; case $mc in pack:*) [ -s "$O/mondes/$vm/level.dat" ] && { qp=1; pad=qp; } ;; esac
    [ -f "tests/compatibilite/$n.pad" ] && pad="$n"      # parcours propre à ce modpack
    rm -rf "$S/e"; mkdir -p "$S/e/nuit/ps4"; cp -L "$D"/ps4/*.jar "$S/e/nuit/ps4/"; cp -rL "$I" "$S/e/nuit/$n"; rm -rf "$S/e/nuit/$n"/{logs,crash-reports,saves}; rm -rf "$S/e/nuit/$n/config/defaultoptions/extra/saves"; [ -z "$qp" ] || { mkdir -p "$S/e/nuit/$n/saves"; cp -r "$O/mondes/$vm" "$S/e/nuit/$n/saves/Essai"; }; opt="$S/e/nuit/$n/options.txt"; touch "$opt"; sed -i '/^pauseOnLostFocus/d' "$opt"; echo 'pauseOnLostFocus:false' >> "$opt"
    (cd "$S/e"; find . -type f | sed "s|^\./||") > "$S/h"; grep -vF " nuit/$n/saves/" $O/envoye_$HOTE > "$S/env"; cp "$S/env" $O/envoye_$HOTE    # le monde a pu être joué ou déplacé : toujours revérifié
    envoyer "$S/e" "$S/h" || { dire envoi_rate; continue; }
    # réglages que le jeu réécrit : une taille déjà vue ne prouve pas que le contenu est le bon
    for x in options.txt config/iris.properties config/oculus.properties config/modernfix-mixins.properties config/c2me.toml; do [ -f "$S/e/nuit/$n/$x" ] && { [ "$x" = options.txt ] && z= || z=/config; a envoyer "$S/e/nuit/$n/$x" "$R/$W$z" > /dev/null || echo "  $x non envoyé"; }; done
    # mods éteints : la console ne doit pas garder l'exemplaire allumé d'un essai d'avant
    if grep '/mods/.*\.disabled$' "$S/h" > "$S/ete"; then { echo "url = \"ftp://$HOTE:2121/\""; sed "s|\.disabled$||; s|^|quote = \"*DELE $R/|; s|$|\"|" "$S/ete"; } > "$S/del.k"; timeout 60 curl -s -K "$S/del.k" > /dev/null 2>&1; fi
    sed "0,/^attendre [0-9]/s/^attendre [0-9].*/attendre $attente/; /^dire fini/,\$d" tests/compatibilite/$pad.pad > "$S/essai.pad"
    printf 'dire fini\nattendre 25000\ndire croisiere\n%sdire arrivee\nappui options\nattendre 1500\ndire pause\nfin\n' "$(for x in $(seq ${TOURS:-1}); do printf 'droite 40 0 15000\ngauche 0 -80 15000\ndroite 40 0 9000\nviser 640 426\nattendre 1200\nappui croix\n'; done)
" >> "$S/essai.pad"
    sed -e "s|$I|$R/$W|g; s|$D/ps4/|$R/nuit/ps4/|g; s|$D|$R|g; s|^-Xms64m|-Dps4.manette=/data/mcps4/essai.pad\n${OPT:+$OPT\n}&|" "$o/pc.args" > "$S/essai.args"; [ -z "$qp" ] || printf '%s\n' --quickPlaySingleplayer Essai >> "$S/essai.args"; [ "${D#build/top100}" = "$D" ] || { grep -q "ps4.java=\(17\|21\|25\)" "$S/essai.args" && sed -i "s|^-Xms64m|-Xlog:gc:stdout\n&|" "$S/essai.args"; }; cp "$S/essai.args" "$o/"
    [ -n "$qp" ] || a mv "$R/$W/saves" "$R/$W/saves_$(date +%d%H%M)" > /dev/null      # un monde déjà là change le premier écran, et le parcours cliquait à côté
    [ -z "${COEURS:-}" ] || sed -i "s/ActiveProcessorCount=[0-9]*/ActiveProcessorCount=$COEURS/" "$S/essai.args"    # COEURS=7 : comparer avec la limite posée par le launcher
    if [ -n "${PROFIL:-}" ]; then a envoyer build/profil/profil.jar /data/mcps4; fi
    [ -z "${PROFIL:-}" ] || { awk '!f && NF && !/^-/ {print "profil.Profil"; f=1} 1' "$S/essai.args" | sed "s#^-Djava.class.path=#&/data/mcps4/profil.jar:#" > "$S/essai.p" && mv "$S/essai.p" "$S/essai.args"; }    # PROFIL=1 : où passe le temps, dans le journal
    a envoyer "$S/essai.args" "$S/essai.pad" /data/mcps4 || { dire envoi_rate; continue; }
    for i in 1 2 3; do a java /data/mcps4/essai.args > /dev/null; sleep 2; a etat | grep -q "en cours" && break; done; d=$(date +%s); menu=; monde=; e=delai; ph=; ec=; k0=0
    while [ $(($(date +%s) - d)) -lt "$limite" ]; do sleep 3; a journal 1500000 > "$S/t"; k=$(stat -c %s "$S/t"); [ "$k" -gt 0 ] || { k0=$((k0+1)); [ $k0 -gt 12 ] && { e=muette; break; }; continue; }; k0=0
        if [ "$k" -lt 1400000 ] && ! grep -aq "atelier: java" "$S/t"; then a recevoir /data/mcps4/journal.1.txt "$o/journal.txt"; e=plantage; break; fi
        cp "$S/t" "$o/journal.txt"; s=$(($(date +%s) - d))
        [ -z "$menu" ] && grep -aq 'manette: creation' "$o/journal.txt" && menu=$((s - attente / 1000)) && a image "$o/menu.png"
        [ -z "$monde" ] && grep -aq 'manette: monde' "$o/journal.txt" && monde=$s
        [ -z "$ph" ] && grep -aq 'manette: croisiere' "$o/journal.txt" && ph=1 && a image "$o/jeu.png"; [ -z "$ec" ] && grep -aq 'manette: mesure' "$o/journal.txt" && { ec="$(a etat | grep '^ecran')"; ec="${ec:-ecran inconnu}"; echo "  $ec"; echo "$ec" > "$o/ecran.txt"; }
        grep -aq 'manette: pause' "$o/journal.txt" && e=joue && break
        [ $((s % 20)) -lt 4 ] && [ $s -gt 20 ] && a etat | grep -q 'java fini' && { sleep 3; a journal 1500000 > "$S/t"; [ -s "$S/t" ] && cp "$S/t" "$o/journal.txt"; e=plantage; break; }
        [ $((s % 40)) -lt 4 ] && [ -z "$monde" ] && a image "$o/attente.png"
    done; [ $e = plantage ] || a image "$o/fin.png"; case "$ec" in *arriere*|*recouvert*) [ $e = joue ] && e=arriere_plan ;; esac
    m() { awk -v a="manette: $1" -v b="manette: $2" '$0~a{m=1} $0~b{m=0} m&&/gfx: image/{s+=$3;n++} END{if(n) printf "%.1f", s/n}' "$o/journal.txt"; }
    awk '/manette: croisiere/{m=1} /manette: arrivee/{m=0} m&&/gfx: image/{n++; if($3>p) p=$3; if($3>25) l++} END{printf "releves %d, pire %.1f ms, sous 40 images/s %d\n", n, p, l}' "$o/journal.txt" | tee "$o/pire.txt" | sed 's/^/  /'
    # Sans effet pour le joueur, donc pas comptés : priorité des fils demandée par C2ME (setpriority, sched_setscheduler), voix du narrateur (flite), nom de la classe OutOfMemoryScreen cité par un mixin.
    g=$(grep -aE 'PLANTAGE|Minecraft Crash Report|/FATAL|UnsatisfiedLink|OutOfMemory|NoSuchMethodError' "$o/journal.txt" | grep -avcE "Unable to link to (setpriority|sched_setscheduler)|libflite\.so|library 'flite'|OutOfMemoryScreen\.class")
    dire $e "$menu" "$monde" "$(m mesure fini)" "$(m croisiere arrivee)" "$g" "$(grep -aE 'PLANTAGE|Caused by|Exception in|UnsatisfiedLink|OutOfMemory|requires' "$o/journal.txt" | head -1 | cut -c1-160 | tr '\t' ' ')"
    [ $e = joue ] && [[ $n =~ ^(1\.2[01]|2[6-9]).*_seul$ ]] && [ ! -d $O/mondes/$mc ] && HOTE=$HOTE timeout 100 bash tests/compatibilite/monde.sh "$mc"
done 3< "$S/liste"
prete; echo "CAMPAGNE FINIE"
