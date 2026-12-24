#!/usr/bin/env bash
# Compile HotSpot 8 (C1 + C2) pour la PS4 : build/hotspot_ps4/libjvm.a
# Un fichier présent dans ps4/hotspot/vm/ remplace celui du même nom dans HotSpot.
# Seuls les fichiers modifiés sont recompilés (TOUT=1 pour tout refaire).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TC="$ROOT/tools/oo/OpenOrbis/PS4Toolchain"; BIN="$ROOT/tools/llvm/bin"
HS="$ROOT/tools/jdk8u-bsd/hotspot/src"; G="$ROOT/build/hotspot_gen"; V="$ROOT/build/hotspot_ps4/vm"
O="$ROOT/build/hotspot_ps4"; mkdir -p "$O/obj" "$O/log"
[ -s "$G/adfiles/ad_x86_64.cpp" ] || bash "$ROOT/ps4/hotspot/generer.sh" || exit 1
bash "$ROOT/ps4/hotspot/adapter.sh" || exit 1
FLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -O2 -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
       -fno-strict-aliasing -fno-delete-null-pointer-checks -fwrapv -w -funwind-tables
       -D__ORBIS__ -D_GNU_SOURCE -D_BSD_SOURCE -D_ALLBSD_SOURCE -DBSD -DAMD64 -D_LP64=1 -DVM_LITTLE_ENDIAN
       -DTARGET_OS_FAMILY_bsd -DTARGET_ARCH_x86 -DTARGET_ARCH_MODEL_x86_64 -DTARGET_OS_ARCH_bsd_x86
       -DTARGET_OS_ARCH_MODEL_bsd_x86_64 -DTARGET_COMPILER_gcc -DCOMPILER1 -DCOMPILER2 -DPRODUCT
       -DDONT_USE_PRECOMPILED_HEADER -DINCLUDE_JFR=0 -DINCLUDE_TRACE=0 -DINCLUDE_CDS=0
       '-DPACKAGE_PATH="/app0"' '-DHOTSPOT_RELEASE_VERSION="25.514-ps4"' '-DHOTSPOT_BUILD_TARGET="product"'
       '-DHOTSPOT_BUILD_USER="atelier"' '-DHOTSPOT_LIB_ARCH="amd64"' '-DHOTSPOT_VM_DISTRO="OpenJDK"'
       '-DJRE_RELEASE_VERSION="1.8.0_514-b01"' -isysroot "$TC"
       -I"$V" -I"$ROOT/ps4/hotspot" -I"$ROOT/ps4/hotspot/include" -I"$ROOT/ps4/include" -I"$G/jvmtifiles" -I"$G/adfiles" -I"$G" -I"$HS/share/vm" -I"$HS/share/vm/precompiled" -I"$HS/share/vm/prims"
       -I"$HS/cpu/x86/vm" -I"$HS/os_cpu/bsd_x86/vm" -I"$HS/os/bsd/vm" -I"$HS/os/posix/vm")
CXX=(-std=gnu++98 -fno-rtti -fno-exceptions -fcheck-new -isystem "$TC/include/c++/v1" -isystem "$TC/include"
     -include "$ROOT/ps4/hotspot/compat_hs.hpp")
# sources, comme vm.make : TIERED, sans JFR ni shark
{ find "$HS/share/vm" -type d \( -name adlc -o -name shark -o -name jfr \) -prune -o -type f -name '*.cpp' -print
  find "$HS/cpu/x86/vm" "$HS/os/bsd/vm" "$HS/os/posix/vm" "$HS/os_cpu/bsd_x86/vm" -name '*.cpp'
  echo "$HS/os_cpu/bsd_x86/vm/bsd_x86_64.s"; find "$G/adfiles" "$G/jvmtifiles" -name '*.cpp'; } \
 | grep -vE '/(jvmtiEnvRecommended|jvmtiEnvStub|bytecodeInterpreterWithChecks)\.cpp|os_perf_bsd\.cpp|x86_32|/zero/|filemap\.cpp|metaspaceShared[^/]*\.cpp|sharedPathsMiscInfo\.cpp|systemDictionaryShared\.cpp|classLoaderExt\.cpp|sharedClassUtil\.cpp|precompiled\.cpp' > "$O/sources"
# les remplacements, et nos fichiers en plus
awk -F/ -v V="$V" 'BEGIN{while(("ls \"" V "\"" | getline f)>0) if(f ~ /\.(cpp|s)$/) o[f]=1} {if($NF in o){print V "/" $NF; delete o[$NF]} else print} END{for(f in o) print V "/" f}' "$O/sources" > "$O/liste"
[ -z "${TOUT:-}" ] || rm -f "$O"/obj/*
export BIN O V; : > "$O/echecs"
un() {
    local src="$1" b o; shift; b="$(basename "$src")"; o="$O/obj/${b%.*}.o"
    [ "$o" -nt "$src" ] && [ -s "$o.d" ] && ! sed 's/\\ /\x01/g; s/^[^:]*://; s/\\$//' "$o.d" | tr ' ' '\n' | grep . | tr '\001' ' ' | grep -E "ps4/(hotspot|compat)" | while IFS= read -r d; do [ "$d" -nt "$o" ] && echo x; done | grep -q x && return
    "$BIN/clang++" "$@" -MMD -MF "$o.d" -c "$src" -o "$o" 2> "$O/log/$b.txt" || { rm -f "$o"; echo "$b" >> "$O/echecs"; }
}
N="${JOBS:-$(nproc)}"
while IFS= read -r f; do
    while [ "$(jobs -rp | wc -l)" -ge "$N" ]; do wait -n; done
    x=(); case "$f" in
        *.s) un "$f" "${FLAGS[@]}" -x assembler-with-cpp & continue ;;
        */sharedRuntimeTrig.cpp|*/sharedRuntimeTrans.cpp) x=(-O0) ;;
    esac
    un "$f" "${FLAGS[@]}" "${CXX[@]}" "${x[@]}" &
done < "$O/liste"; wait
if [ -s "$O/echecs" ]; then
    echo "ÉCHEC : $(wc -l < "$O/echecs") fichier(s) sur $(wc -l < "$O/liste")"
    while IFS= read -r b; do grep -h 'error:' "$O/log/$b.txt" | head -20; done < "$O/echecs" | sed 's|^.*/\([^/]*:[0-9]*:[0-9]*:\)|\1|' | sort | uniq -c | sort -rn | head -"${ERRS:-50}"
    exit 1
fi
rm -f "$O/libjvm.a"; (cd "$O/obj" && "$BIN/llvm-ar" rcs ../libjvm.a *.o); echo "OK : libjvm.a ($(wc -l < "$O/liste") fichiers, $(du -m "$O/libjvm.a" | cut -f1) Mo)"
