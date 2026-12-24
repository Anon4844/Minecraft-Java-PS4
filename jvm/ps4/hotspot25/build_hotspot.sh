#!/usr/bin/env bash
# Compile HotSpot 25 (C1 + C2, ramasse-miettes série) pour la PS4 : build/hotspot25_ps4/libjvm.a
# Un fichier de build/hotspot25_ps4/vm (adapter.sh) remplace celui du même nom dans HotSpot.
# Seuls les fichiers modifiés sont recompilés (TOUT=1 pour tout refaire).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TC="$ROOT/tools/oo/OpenOrbis/PS4Toolchain"; BIN="$ROOT/tools/llvm/bin"
HS="$ROOT/tools/jdk25u-bsd/src/hotspot"; G="$ROOT/build/hotspot25_gen"; JB="$ROOT/tools/jdk25u-bsd/src/java.base"
O="$ROOT/build/hotspot25_ps4"; V="$O/vm"; mkdir -p "$O/obj" "$O/log" "$V"
[ -s "$G/adfiles/ad_x86.cpp" ] || bash "$ROOT/ps4/hotspot25/generer.sh" || exit 1
[ ! -f "$ROOT/ps4/hotspot25/adapter.sh" ] || bash "$ROOT/ps4/hotspot25/adapter.sh" || exit 1
FLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
       -fno-strict-aliasing -fno-delete-null-pointer-checks -fwrapv -w -funwind-tables -DPS4_JAVA=25
       -D__ORBIS__ -D_GNU_SOURCE -D_BSD_SOURCE -D_ALLBSD_SOURCE -DBSD -DAMD64 -D_LP64=1 -DVM_LITTLE_ENDIAN 
       -DTARGET_ARCH_x86 -DTARGET_COMPILER_gcc -DINCLUDE_SUFFIX_OS=_bsd -DINCLUDE_SUFFIX_CPU=_x86 -DINCLUDE_SUFFIX_COMPILER=_gcc
       -DCOMPILER1 -DCOMPILER2 -DPRODUCT -DSUPPORTS_CLOCK_MONOTONIC
       -DINCLUDE_JFR=0 -DINCLUDE_CDS=0 -DINCLUDE_JVMCI=0 -DINCLUDE_G1GC=0 -DINCLUDE_PARALLELGC=0 -DINCLUDE_EPSILONGC=0 -DINCLUDE_ZGC=0 -DINCLUDE_JVMCI=0
       -DINCLUDE_SHENANDOAHGC=0 -DINCLUDE_VM_STRUCTS=0 -DINCLUDE_JNI_CHECK=0
       '-DHOTSPOT_LIB_ARCH="amd64"' '-DHOTSPOT_VERSION_STRING="25.0.5.1-ps4"' '-DDEBUG_LEVEL="release"' '-DHOTSPOT_BUILD_USER="atelier"' '-DHOTSPOT_VM_DISTRO="OpenJDK"' '-DJVM_VARIANT="server"' '-DCPU="amd64"'
       '-DHOTSPOT_BUILD_TIME=""' -DVERSION_FEATURE=25 -DVERSION_INTERIM=0 -DVERSION_UPDATE=5 -DVERSION_BUILD=2 '-DVERSION_STRING="25.0.5.1"' '-DVERSION_NUMBER="25.0.5.1"'
       '-DVERSION_SPECIFICATION="25"' '-DVERSION_DATE="2026-11-17"' '-DVENDOR_VERSION_STRING=""' '-DVERSION_CLASSFILE_MAJOR=69' '-DVERSION_CLASSFILE_MINOR=0' -DVERSION_PATCH=1 '-DVERSION_OPT="ps4"' '-DVERSION_PRE=""' '-DVERSION_SHORT="25.0.5.1"' '-DVENDOR="atelier"' '-DVENDOR_URL=""' '-DVENDOR_URL_BUG=""'
       -isysroot "$TC"
       -I"$V" -I"$ROOT/ps4/hotspot" -I"$ROOT/ps4/hotspot/include" -I"$ROOT/ps4/include" -I"$G" -I"$G/jvmtifiles" -I"$G/adfiles" -I"$HS/share" -I"$HS/share/precompiled" -I"$HS/share/include" -I"$HS/share/prims"
       -I"$HS/cpu/x86" -I"$HS/os_cpu/bsd_x86" -I"$HS/os/bsd" -I"$HS/os/posix" -I"$HS/os/posix/include"
       -I"$JB/share/native/libjimage" -I"$JB/share/native/include" -I"$JB/unix/native/include")
CXX=(-std=gnu++14 -fno-rtti -fno-exceptions -fno-threadsafe-statics -fcheck-new -isystem "$TC/include/c++/v1" -isystem "$TC/include"
     -include "$ROOT/ps4/hotspot/compat_hs.hpp")
# sources, comme JvmFeatures.gmk : sans CDS ni code préparé à l'avance (AOT), JFR, JVMCI, ni les autres ramasse-miettes
{ find "$HS/share" -type d \( -name adlc -o -name jfr -o -name jvmci -o -name cds -o -name g1 -o -name parallel -o -name epsilon -o -name x -o -name z -o -name shenandoah -o -name zero -o -name precompiled \) -prune -o -type f -name '*.cpp' -print
  find "$HS/cpu/x86" "$HS/os/bsd" "$HS/os/posix" "$HS/os_cpu/bsd_x86" -type d \( -name g1 -o -name parallel -o -name epsilon -o -name x -o -name z -o -name shenandoah \) -prune -o -type f \( -name '*.cpp' -o -name '*_64.S' \) -print
  find "$G/adfiles" "$G/jvmtifiles" -name '*.cpp'; } \
 | grep -vE '/(classLoaderDataShared|classLoaderExt|systemDictionaryShared|aotCodeCache|trainingData|vmStructs|jniCheck|compilerEvent|jvmciCodeInstaller_x86|decoder_machO|bytecodeInterpreterWithChecks|jvmtiEnvRecommended|jvmtiEnvStub|safefetch_sigjmp|os_perf_bsd|decoder_bsd)\.cpp|x86_32|/zero/|_zero\.cpp' > "$O/sources"
awk -F/ -v V="$V" 'BEGIN{while(("ls \"" V "\"" | getline f)>0) if(f ~ /\.(cpp|S)$/) o[f]=1} {if($NF in o){print V "/" $NF; delete o[$NF]} else print} END{for(f in o) print V "/" f}' "$O/sources" > "$O/liste"
[ -z "${TOUT:-}" ] || rm -f "$O"/obj/*
export BIN O V; : > "$O/echecs"
un() {
    local src="$1" b o; shift; b="$(basename "$src")"; o="$O/obj/${b%.*}.o"
    [ "$o" -nt "$src" ] && [ -s "$o.d" ] && ! sed 's/\\ /\x01/g; s/^[^:]*://; s/\\$//' "$o.d" | tr ' ' '\n' | grep . | tr '\001' ' ' | grep -E "ps4/(hotspot|compat)|hotspot25_ps4/vm" | while IFS= read -r d; do [ "$d" -nt "$o" ] && echo x; done | grep -q x && return
    "$BIN/clang++" "$@" -MMD -MF "$o.d" -c "$src" -o "$o" 2> "$O/log/$b.txt" || { rm -f "$o"; echo "$b" >> "$O/echecs"; }
}
N="${JOBS:-$(nproc)}"
while IFS= read -r f; do
    while [ "$(jobs -rp | wc -l)" -ge "$N" ]; do wait -n; done
    x=(); case "$f" in
        *.S) un "$f" "${FLAGS[@]}" -x assembler-with-cpp & continue ;;
        */sharedRuntimeTrig.cpp|*/sharedRuntimeTrans.cpp) x=(-O0) ;;
    esac
    un "$f" "${FLAGS[@]}" "${CXX[@]}" "${x[@]}" &
done < "$O/liste"; wait
sort "$O/liste" | awk -F/ '{print $NF}' | sort | uniq -d | sed 's/^/doublon : /'
if [ -s "$O/echecs" ]; then
    echo "ÉCHEC : $(wc -l < "$O/echecs") fichier(s) sur $(wc -l < "$O/liste")"
    while IFS= read -r b; do grep -h 'error:' "$O/log/$b.txt" | head -20; done < "$O/echecs" | sed 's|^.*/\([^/]*:[0-9]*:[0-9]*:\)|\1|' | sort | uniq -c | sort -rn | head -"${ERRS:-50}"
    exit 1
fi
rm -f "$O/libjvm.a"; (cd "$O/obj" && "$BIN/llvm-ar" rcs ../libjvm.a *.o); echo "OK : libjvm.a ($(wc -l < "$O/liste") fichiers, $(du -m "$O/libjvm.a" | cut -f1) Mo)"
