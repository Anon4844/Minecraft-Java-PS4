#!/usr/bin/env bash
# Assemble les shaders pour le GPU de la PS4 (GCN, gfx7) en tableaux C.
# Usage : build_shaders.sh SORTIE.h
set -eu
D="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; BIN="$D/../../tools/llvm/bin"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
: > "$1"
for s in vs ps; do
    "$BIN/llvm-mc" -triple=amdgcn--amdpal -mcpu=gfx700 -filetype=obj "$D/$s.s" -o "$W/$s.o"
    "$BIN/llvm-objcopy" -O binary -j .text "$W/$s.o" "$W/$s.bin"
    # ShadPS4 cherche la taille du code dans un en-tête « OrbShdr » placé après
    # lui, annoncé par la première instruction (s_mov_b32 vcc_hi, position).
    perl -e '
        my ($name, $file) = @ARGV; local $/; open F, "<:raw", $file; my $c = <F>;
        $c = pack("V2", 0xBEEB03FF, 0) . $c;
        $c .= pack("V", 0xBF800000) while length($c) % 8;
        my $len = length $c;
        substr($c, 4, 4) = pack("V", $len / 8 - 1);
        my $h = 14695981039346656037 & 0xffffffff; $h = ($h * 33 + $_) & 0x7fffffff for unpack("C*", $c);
        my $type = $name eq "ps" ? 1 : 2;
        $c .= "OrbShdr" . pack("CVCCCCVVV", 7, ($type << 2) | ($len << 8), 0, 0, 0, 0, $h, 0, $h);
        print "static const unsigned int shader_${name}[] = {", join(",", map { sprintf "0x%08x", $_ } unpack "V*", $c), "};\n";
    ' "$s" "$W/$s.bin" >> "$1"
done
