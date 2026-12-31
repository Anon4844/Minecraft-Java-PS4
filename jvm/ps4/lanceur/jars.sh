#!/usr/bin/env bash
# Fichiers Java dont le launcher a besoin -> build/lanceur_jars (sur la console : /data/mcps4/launcher/ps4)
set -eu; cd "$(dirname "$0")/../.."; J=tools/jdk8/bin; O=build/lanceur_jars; mkdir -p "$O"
W="$(mktemp -d build/jars.XXXX)"; trap 'rm -rf "$W"' EXIT
$J/javac -encoding UTF-8 -nowarn -XDignore.symbol.file -d "$W" ps4/java/ps4/*.java ps4/java_lanceur/ps4/*.java
MX="$(find build/lanceur_pc/data/libraries/net/fabricmc/sponge-mixin -name "*.jar" | head -1)"; mkdir "$W/f"
$J/javac -encoding UTF-8 -nowarn -proc:none -cp "$MX" -d "$W/f" ps4/java_fabric/ps4/fabric/*.java; cp ps4/java_fabric/*.json "$W/f/"
$J/jar cf "$O/ps4-allegement-fabric.jar" -C "$W/f" .; cp tools/jdk8/jre/lib/ext/{zipfs,nashorn}.jar "$O/"      # Fabric ouvre les jars comme des dossiers
# GLFW 3.2.2 complété pour Minecraft 1.20 ; tout le paquet, pour qu'il vienne d'un seul jar
G="$(find build/lanceur_pc/data/libraries -name "lwjgl-glfw-3.2.2.jar" | head -1)"; X="--add-exports java.base/jdk.internal.org.objectweb.asm=ALL-UNNAMED"; mkdir "$W/g" "$W/a"
(cd "$W/g" && "$OLDPWD/tools/jdk17/bin/jar" xf "$OLDPWD/$G" && rm -rf META-INF)
tools/jdk17/bin/javac $X -nowarn -d "$W/a" ps4/java_lwjgl3/Completer.java; tools/jdk17/bin/java $X -cp "$W/a" Completer "$W/g/org/lwjgl/glfw"
mkdir "$W/t"; sed "s/PAQUET/glfw/" ps4/java_texte/Champs.java > "$W/t/Champs.java"; $J/javac -encoding UTF-8 -nowarn -d "$W/g" "$W/t/Champs.java"
echo "Automatic-Module-Name: org.lwjgl.glfw" > "$W/manifeste"; $J/jar cfm "$O/lwjgl3-glfw.jar" "$W/manifeste" -C "$W/g" .
# Coeur de LWJGL 3.2.2, même nom de fichier que l'original (Forge en tire le nom du module) : les tranches gardent leur mémoire
mkdir "$W/c"; C=build/lanceur_pc/data/libraries/org/lwjgl/lwjgl/3.2.2/lwjgl-3.2.2.jar
unzip -qo "$C" org/lwjgl/system/MemoryUtil.class -d "$W/c"; $J/javac -encoding UTF-8 -d "$W/c" ps4/java_lwjgl3/coeur/org/lwjgl/system/*.java
tools/jdk17/bin/javac $X -nowarn -d "$W/a" ps4/java_lwjgl3/Retenir.java; tools/jdk17/bin/java $X -cp "$W/a" Retenir "$W/c/org/lwjgl/system/MemoryUtil.class"
# Ce que les mods écrits pour LWJGL 3.3 demandent en plus (Sodium, Create...)
GL=build/lanceur_pc/data/libraries/org/lwjgl/lwjgl-opengl/3.2.2/lwjgl-opengl-3.2.2.jar; unzip -qo "$C" org/lwjgl/system/{APIUtil,Library}.class -d "$W/c"; unzip -qo "$GL" org/lwjgl/opengl/GLCapabilities.class -d "$W/c"
tools/jdk17/bin/javac $X -nowarn -d "$W/a" ps4/java_lwjgl3/Completer3[34].java; tools/jdk17/bin/java $X -cp "$W/a" Completer33 "$W/c"
# OpenGL complété voyage dans lwjgl3-glfw.jar : un nouveau nom de fichier ferait refuser la mise à jour aux launchers déjà installés
mkdir "$W/o"; unzip -qo "$GL" "org/*" -d "$W/o"; cp "$W/c/org/lwjgl/opengl/GLCapabilities.class" "$W/o/org/lwjgl/opengl/"; $J/jar uf "$O/lwjgl3-glfw.jar" -C "$W/o" .; rm -r "$W/c/org/lwjgl/opengl"
# noms de structures de LWJGL 3.3
tools/jdk17/bin/javac $X -nowarn -d "$W/a" ps4/java_lwjgl3/Structures.java; tools/jdk17/bin/java $X -cp "$W/a" Structures "$W/g/org"; $J/jar uf "$O/lwjgl3-glfw.jar" -C "$W/g" .
# polices TrueType, de 1.20.5 à 1.21.11 : voir FreeType.java
mkdir "$W/p"; $J/javac -encoding UTF-8 -d "$W/p" -cp "$C" ps4/java_lwjgl34/org/lwjgl/util/freetype/FreeType.java; $J/jar uf "$O/lwjgl3-glfw.jar" -C "$W/p" .
cp "$C" "$O/lwjgl-3.2.2.jar"; $J/jar uf "$O/lwjgl-3.2.2.jar" -C "$W/c" .
# Complément 3.4 pour Minecraft 26.1 : passe devant les jars 3.2.2 (pas pour Forge, dont les modules refusent un paquet dans deux jars)
mkdir "$W/r"; L=build/lanceur_pc/data/libraries/org/lwjgl
unzip -qo "$O/lwjgl3-glfw.jar" org/lwjgl/glfw/GLFW.class -d "$W/r"; unzip -qo "$O/lwjgl-3.2.2.jar" org/lwjgl/system/MemoryUtil.class org/lwjgl/system/Platform.class -d "$W/r"
unzip -qo $L/lwjgl-stb/3.2.2/lwjgl-stb-3.2.2.jar org/lwjgl/stb/STBImageResize.class -d "$W/r"; unzip -qo $L/lwjgl-tinyfd/3.2.2/lwjgl-tinyfd-3.2.2.jar org/lwjgl/util/tinyfd/TinyFileDialogs.class -d "$W/r"
tools/jdk17/bin/javac $X -nowarn -d "$W/a" ps4/java_lwjgl3/Completer34.java; tools/jdk17/bin/java $X -cp "$W/a" Completer34 "$W/r"
$J/javac -encoding UTF-8 -d "$W/r" -cp "$O/lwjgl-3.2.2.jar:$O/lwjgl3-glfw.jar" $(find ps4/java_lwjgl34 ps4/java_lwjgl_sdl -name "*.java"); $J/jar cf "$O/lwjgl3-recent.jar" -C "$W/r" .
$J/jar cf "$O/ps4.jar" -C "$W" ps4; cp build/lwjgl-ps4.jar build/ps4-allegement.jar "$O/"; echo "OK : $O"
bash ps4/fils_java/construire.sh      # réserves de fils pour Java 17, 21 et 25
