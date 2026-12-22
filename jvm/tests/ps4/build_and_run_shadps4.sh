#!/usr/bin/env bash
# Compile le test ELF PS4, produit un eboot.bin "fake" (non signé) et le lance dans ShadPS4.
# Ne produit PAS de PKG et ne prépare rien pour une console : c'est un test d'émulateur uniquement.
# Tout est lu et écrit dans le dossier jvm/ (outils dans tools/, sorties dans build/ps4/).
set -euo pipefail

JVM="$(cd "$(dirname "$0")/../.." && pwd)"
TC="$JVM/tools/oo/OpenOrbis/PS4Toolchain"
CLANG="$JVM/tools/llvm/bin/clang"
LLD="$JVM/tools/llvm/bin/ld.lld"
FSELF="$TC/bin/linux/create-fself"
SHADPS4="$JVM/tools/shadps4/cache/appimage-run/ad66a0d148e6737142f63316ea645ad4c7307666f41a2e859624f15f4f705774/usr/bin/shadps4"
OUT="$JVM/build/ps4"

for f in "$CLANG" "$LLD" "$FSELF" "$SHADPS4"; do
    [ -e "$f" ] || { echo "outil absent : $f" >&2; exit 1; }
done

mkdir -p "$OUT/game"
cd "$JVM"

# 1. Compilation et édition de liens en ELF
"$CLANG" --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c \
    -isysroot "$TC" -isystem "$TC/include" \
    tests/ps4/hello_ps4.c -o "$OUT/hello_ps4.o"
"$LLD" -m elf_x86_64 -pie --script "$TC/link.x" --eh-frame-hdr -L"$TC/lib" \
    "$TC/lib/crt1.o" "$OUT/hello_ps4.o" -lc -lkernel -o "$OUT/hello_ps4.elf"

# 2. ELF -> eboot.bin "fake" (format attendu par l'émulateur)
OO_PS4_TOOLCHAIN="$TC" "$FSELF" -in "$OUT/hello_ps4.elf" -out "$OUT/hello_ps4.oelf" \
    -eboot "$OUT/game/eboot.bin" -ptype fake -library-path "$TC/lib"

# 3. Lancement dans ShadPS4 (cache confiné au projet)
set +e
XDG_CACHE_HOME="$JVM/tools/shadps4/cache" timeout 60 "$SHADPS4" "$OUT/game" > "$OUT/shadps4_run.log" 2>&1
RC=$?
set -e
echo "ShadPS4 code de sortie : $RC (journal : $OUT/shadps4_run.log)"
grep -a "hello from ELF PS4 test" "$OUT/shadps4_run.log" && echo "SORTIE ATTENDUE : OK" || { echo "SORTIE ATTENDUE : absente" >&2; exit 1; }
