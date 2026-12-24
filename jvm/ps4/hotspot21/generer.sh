#!/usr/bin/env bash
# Fichiers de HotSpot 21 produits sur le PC : JVMTI (XSLT) et règles de C2 (adlc).
# Sortie : build/hotspot21_gen/{jvmtifiles,adfiles}
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
HS="$ROOT/tools/jdk21u-bsd/src/hotspot"; G="$ROOT/build/hotspot21_gen"; J="$ROOT/tools/jdk21/bin"
P="$HS/share/prims"; T="$G/jvmtifiles"; A="$G/adfiles"
rm -rf "$G"; mkdir -p "$T" "$A/obj" "$G/outils"
"$J/javac" -nowarn -d "$G/outils" "$P/jvmtiGen.java" 2> /dev/null
gen() { local out="$1" xsl="$2"; shift 2; "$J/java" -cp "$G/outils" jvmtiGen -IN "$P/jvmti.xml" -XSL "$P/$xsl" -OUT "$T/$out" -PARAM majorversion 21 "$@"; }
gen jvmtiEnter.cpp jvmtiEnter.xsl -PARAM interface jvmti &
gen jvmtiEnterTrace.cpp jvmtiEnter.xsl -PARAM interface jvmti -PARAM trace Trace &
gen jvmtiEnv.hpp jvmtiHpp.xsl &
gen jvmti.h jvmtiH.xsl &
# JFR n'est pas compilé, mais ses en-têtes sont demandés
JF="$ROOT/tools/jdk21u-bsd/make/src/classes/build/tools/jfr/GenerateJfrFiles.java"; mkdir -p "$G/jfrfiles"
( "$J/javac" -nowarn -d "$G/outils" "$JF" 2> /dev/null; "$J/java" -cp "$G/outils" build.tools.jfr.GenerateJfrFiles --mode headers --xml "$HS/share/jfr/metadata/metadata.xml" --xsd "$HS/share/jfr/metadata/metadata.xsd" --output "$G/jfrfiles" ) &
# adlc : programme du PC qui traduit la description du processeur en C++
D=(-D_ALLBSD_SOURCE -D_GNU_SOURCE -DAMD64 -D_LP64=1 -DTARGET_ARCH_x86 -DTARGET_COMPILER_gcc -DINCLUDE_SUFFIX_CPU=_x86 -DINCLUDE_SUFFIX_OS=_bsd -DINCLUDE_SUFFIX_COMPILER=_gcc
   -DTARGET_ARCH_NORMALIZE_FILE_NAME -DCOMPILER2 -DCOMPILER1 -DASSERT)
for f in "$HS"/share/adlc/*.cpp "$HS/share/opto/opcodes.cpp"; do
    g++ -std=gnu++14 -w -fpermissive -O1 "${D[@]}" -I"$HS/share/adlc" -I"$HS/share" -c "$f" -o "$A/obj/$(basename "$f" .cpp).o" &
done
wait
g++ "$A"/obj/*.o -o "$A/adlc"
# comme GensrcAdlc.gmk ; sans les ramasse-miettes Z et Shenandoah
C="$HS/cpu/x86"; : > "$A/tout.ad"
for f in "$C/x86_64.ad" "$C/x86.ad" "$HS/os_cpu/bsd_x86/bsd_x86_64.ad"; do [ ! -f "$f" ] || cat "$f" >> "$A/tout.ad"; done
(cd "$A" && ./adlc -q -T -D_ALLBSD_SOURCE=1 -D_GNU_SOURCE=1 -DAMD64=1 -D_LP64=1 -g tout.ad -cad_x86.cpp -had_x86.hpp -adfa_x86.cpp -vadGlobals_x86.hpp)
rm -rf "$A/obj"; ls "$T" "$A" | tr '\n' ' '; echo
