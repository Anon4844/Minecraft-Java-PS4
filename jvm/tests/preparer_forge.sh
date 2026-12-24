#!/usr/bin/env bash
# Forge 1.8.9 pour ShadPS4 : complète build/ps4_java/game et écrit les options de lancement
#   build/ps4_java/forge/{forge,forge_monde}.args          émulateur (/app0/game)
#   build/ps4_java/forge/{forge,forge_monde}_console.args  console (/data/mcps4/game)
# Les dossiers de Forge (mods, config) sont dans /data/forge.
set -eu
cd "$(dirname "${BASH_SOURCE[0]}")/.."
bash tests/preparer_jeu.sh; bash tools/forge189/telecharger.sh > /dev/null
G=build/ps4_java/game; O=build/ps4_java/forge
mkdir -p "$G/forge" "$O/data/forge/config" "$O/data/forge/mods"
cp --reflink=auto tools/forge189/forge.jar tools/forge189/lib/*.jar "$G/forge/"
# L'écran de chargement animé de Forge dessine depuis un second contexte OpenGL, que nous n'avons pas
echo 'enabled=false' > "$O/data/forge/config/splash.properties"
F="$(ls "$G"/forge/*.jar | sed 's|.*/|@/forge/|' | tr '\n' ':')"
for n in jeu monde; do
    s=forge; [ $n = jeu ] || s=forge_monde
    # Forge doit être avant client.jar : il fournit ses propres versions de quelques fichiers
    sed "s|/app0/game|@|g; s|^\(-Djava.class.path=@/classes:\)|\1$F|; s|^net.minecraft.client.main.Main$|net.minecraft.launchwrapper.Launch|; s|/data/minecraft$|/data/forge|" tests/ps4_java/$n.args > "$O/$s.tmp"
    printf '%s\n' --tweakClass net.minecraftforge.fml.common.launcher.FMLTweaker >> "$O/$s.tmp"
    sed 's|@|/app0/game|g' "$O/$s.tmp" > "$O/$s.args"
    sed 's|@|/data/mcps4/game|g; s|/app0/monde.pad|/data/mcps4/monde.pad|' "$O/$s.tmp" > "$O/${s}_console.args"; rm "$O/$s.tmp"
done
echo "OK : Forge"
