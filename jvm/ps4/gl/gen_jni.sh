#!/usr/bin/env bash
# Écrit le lien entre les méthodes natives de LWJGL et gl.c.
# Une fonction absente de gl.c le signale une fois et ne fait rien.
# Usage : gen_jni.sh lwjgl.jar SORTIE.c
set -eu
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
C=""; for k in GL11 GL12 GL13 GL14 GL15 GL20 ARBMultitexture EXTBlendFuncSeparate ARBShaderObjects ARBVertexShader; do C="$C org.lwjgl.opengl.$k"; done
{
    echo '#include "jni.h"'; echo '#include "gl.h"'
    "$D/../../tools/jdk8/bin/javap" -p -cp "$1" $C | perl -e '
        my %have = map { $_ => 1 } split " ", `grep -oE "gl_[A-Za-z0-9]+" "$ARGV[0]"`;
        my ($cls, %n, @all);
        while(<STDIN>) {
            $cls = $1 if /class org\.lwjgl\.opengl\.(\w+)/;
            next unless /native (\S+) (ngl(\w+))\((.*?)\)/;
            push @all, [$cls, $1, $2, $3, $4]; $n{"$cls.$2"}++;
        }
        for (@all) {
            my ($c, $ret, $name, $gl, $args) = @$_;
            next if $gl eq "GetString" || $n{"$c.$name"} > 1;
            my @t = split /, /, $args; pop @t;      # adresse de la fonction
            my $i = 0; my $ref = $ret =~ /[.\[]/;
            my $p = join "", map { my $j = /[.\[]/ ? "jobject" : "j$_"; ", $j a" . $i++ } @t;
            my $jr = $ret eq "void" ? "void" : $ref ? "jobject" : "j$ret";
            (my $f = $gl) =~ s/(ARB|EXT)$//;
            print "JNIEXPORT $jr JNICALL Java_org_lwjgl_opengl_${c}_$name(JNIEnv *e, jclass c$p, jlong fp) { ";
            if($have{"gl_$f"}) { print $ret eq "void" ? "" : "return ", "gl_$f(", join(", ", map { "a$_" } 0 .. $i - 1), "); }\n"; }
            else { print "glUnsupported(\"gl$gl\"); ", $ret eq "void" ? "" : "return 0; ", "}\n"; }
        }' "$D/gl.h"
} > "$2"
