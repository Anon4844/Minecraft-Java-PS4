#!/usr/bin/env bash
# Fichiers de HotSpot produits sur le PC : JVMTI (XSLT) et règles de C2 (adlc).
# Sortie : build/hotspot_gen/{jvmtifiles,adfiles}
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
HS="$ROOT/tools/jdk8u-bsd/hotspot/src"; G="$ROOT/build/hotspot_gen"; J="$ROOT/tools/jdk8/bin"
P="$HS/share/vm/prims"; T="$G/jvmtifiles"; A="$G/adfiles"
rm -rf "$G"; mkdir -p "$T" "$A/obj" "$G/jfrfiles"
"$J/javac" -nowarn -d "$T" "$P/jvmtiGen.java"
gen() { local out="$1" in="$2" xsl="$3"; shift 3; "$J/java" -cp "$T" jvmtiGen -IN "$in" -XSL "$xsl" -OUT "$T/$out" "$@"; }
gen jvmtiEnter.cpp "$P/jvmti.xml" "$P/jvmtiEnter.xsl" -PARAM interface jvmti &
gen jvmtiEnterTrace.cpp "$P/jvmti.xml" "$P/jvmtiEnter.xsl" -PARAM interface jvmti -PARAM trace Trace &
gen jvmtiEnv.hpp "$P/jvmti.xml" "$P/jvmtiHpp.xsl" &
gen jvmti.h "$P/jvmti.xml" "$P/jvmtiH.xsl" &
F="$HS/share/vm/jfr"; mkdir -p "$G/outils"
"$J/javac" -nowarn -d "$G/outils" "$F/GenerateJfrFiles.java"
"$J/java" -cp "$G/outils" build.tools.jfr.GenerateJfrFiles "$F/metadata/metadata.xml" "$F/metadata/metadata.xsd" "$G/jfrfiles"
# adlc : programme du PC qui traduit la description du processeur en C++
D=(-DBSD -D_ALLBSD_SOURCE -D_GNU_SOURCE -DAMD64 -DTARGET_OS_FAMILY_bsd -DTARGET_ARCH_x86 -DTARGET_ARCH_MODEL_x86_64
   -DTARGET_OS_ARCH_bsd_x86 -DTARGET_OS_ARCH_MODEL_bsd_x86_64 -DTARGET_COMPILER_gcc -DCOMPILER2 -DCOMPILER1 -DASSERT -D_LP64=1)
for f in "$HS"/share/vm/adlc/*.cpp "$HS/share/vm/opto/opcodes.cpp"; do
    g++ -std=gnu++98 -w -fpermissive -O1 "${D[@]}" -I"$HS/share/vm/adlc" -I"$HS/share/vm" -c "$f" -o "$A/obj/$(basename "$f" .cpp).o" &
done
wait
g++ "$A"/obj/*.o -o "$A/adlc"
cat "$HS/cpu/x86/vm/x86_64.ad" "$HS/cpu/x86/vm/x86.ad" > "$A/bsd_x86_64.ad"
(cd "$A" && ./adlc -DAMD64 -DBSD -D_LP64 -q -T -g bsd_x86_64.ad -cad_x86_64.cpp -had_x86_64.hpp -adfa_x86_64.cpp -vadGlobals_x86_64.hpp)
rm -rf "$A/obj"
ls "$T" "$A" | tr '\n' ' '; echo
