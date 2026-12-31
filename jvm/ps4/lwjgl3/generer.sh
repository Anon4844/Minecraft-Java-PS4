#!/usr/bin/env bash
# LWJGL 3 pour PS4 : le code Java officiel ne change pas. Ce script prépare
#   SORTIE/l3/*.c          les liens natifs d'OpenGL, renommés L3_ (LWJGL 2 a des classes de même nom)
#   SORTIE/lwjgl3_table.c  la table nom -> fonction que LWJGL 3 croit lire dans libGL, libglfw et libopenal
# Usage : generer.sh SORTIE
set -eu
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="$D/../.."; M="$R/tools/lwjgl3/lwjgl3/modules/lwjgl"; J="$R/build/lwjgl3/jars"
mkdir -p "$1/l3"
for f in "$M"/opengl/src/generated/c/org_lwjgl_opengl_{GL[1-4]*,ARB*,EXT*,KHR*}.c; do
    case "$f" in *Win32*|*CLEvent*|*X11*) continue ;; esac
    sed 's/\bJava_org_lwjgl_opengl_/L3_Java_org_lwjgl_opengl_/; s/\bJavaCritical_org/L3_JavaCritical_org/g' "$f" > "$1/l3/$(basename "$f")"
done
{   # noms exigés : OpenGL 2.1 et tampons d'image ; tout GLFW et OpenAL
    G="$M/opengl/src/generated/java/org/lwjgl/opengl"
    for c in GL11 GL12 GL13 GL14 GL15 GL20 GL21 GL30 GL31 GL32 ARBFramebufferObject; do for f in "$G/$c.java" "$G/${c}C.java"; do [ ! -f "$f" ] || grep -ohE 'caps\.gl[A-Z]\w+' "$f" || true; done; done | sed 's/caps\.//'
    "$R/tools/jdk8/bin/javap" -p -c -cp "$J/lwjgl.jar:$J/lwjgl-glfw.jar:$J/lwjgl-openal.jar" 'org.lwjgl.glfw.GLFW$Functions' org.lwjgl.openal.ALCapabilities org.lwjgl.openal.ALCCapabilities | grep -oE 'String (glfw|alc?[A-Z])\w+' | cut -d' ' -f2
    grep -ohE '\bgl_[A-Z]\w+' "$D/../gl/gl.h" | sed 's/gl_/gl/'
    grep -ohE '^L3\([^,]+,\s*gl\w+' "$D/ecran_gl.c" "$D/shaders_gl.c" | grep -oE 'gl\w+$'      # et tout ce qui est écrit pour LWJGL 3 seul (OpenGL 3.3 : échantillonneurs)
} | LC_ALL=C sort -u > "$1/lwjgl3_noms.txt"
perl -e '
    my ($noms, $gl, @src) = @ARGV; my %a;
    open F, $gl; while(<F>) { $a{"gl$1"} = "gl_$1" while /\bgl_([A-Z]\w+)\s*\(/g; } close F;
    for my $s (@src) { open F, $s; while(<F>) { $a{$1} = "l3_$1" if /^L3\([^,]+,\s*(\w+)\)/; } close F; }
    for my $o (qw(Effect Filter AuxiliaryEffectSlot)) { $a{$_} = "l3_$_" for "alGen${o}s", "alDelete${o}s", "alIs$o", map { ("al$o$_", "alGet$o$_") } qw(i iv f fv); }      # audio.c, écrites par une macro
    open F, $noms; chomp(my @n = <F>); my @manque = grep { !$a{$_} } @n;
    print "/* Écrit par generer.sh */\n#include <stdint.h>\ntypedef struct { const char *nom; void *f; } L3Nom;\nint glUnsupported(const char *);\n";
    print "extern void $_(void);\n" for map { $a{$_} } grep { $a{$_} } @n;
    print "static int64_t rien_$_(void) { glUnsupported(\"$_\"); return 0; }\n" for @manque;
    print "const L3Nom l3_table[] = {\n", (map { "    { \"$_\", (void *)" . ($a{$_} || "rien_$_") . " },\n" } @n), "};\nconst int l3_table_n = ", scalar @n, ";\n";
    printf STDERR "LWJGL 3 : %d fonctions, dont %d absentes\n", scalar @n, scalar @manque;
' "$1/lwjgl3_noms.txt" "$D/../gl/gl.h" "$D/fenetre.c" "$D/audio.c" "$D/ecran_gl.c" "$D/shaders_gl.c" > "$1/lwjgl3_table.c"
