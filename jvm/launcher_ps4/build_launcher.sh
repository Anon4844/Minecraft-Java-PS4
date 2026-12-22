#!/usr/bin/env bash
# Compile le launcher PS4 (interpréteur + Hello.class embarqué), crée un eboot "fake"
# et le lance dans ShadPS4. Test d'émulateur uniquement : pas de PKG, rien pour une console.
set -euo pipefail

JVM="$(cd "$(dirname "$0")/.." && pwd)"
TC="$JVM/tools/oo/OpenOrbis/PS4Toolchain"
CLANG="$JVM/tools/llvm/bin/clang"
LLD="$JVM/tools/llvm/bin/ld.lld"
FSELF="$TC/bin/linux/create-fself"
SHADPS4="$JVM/tools/shadps4/cache/appimage-run/ad66a0d148e6737142f63316ea645ad4c7307666f41a2e859624f15f4f705774/usr/bin/shadps4"
OUT="$JVM/build/ps4_launcher"

for f in "$CLANG" "$LLD" "$FSELF" "$SHADPS4"; do
    [ -e "$f" ] || { echo "outil absent : $f" >&2; exit 1; }
done

rm -rf "$OUT" && mkdir -p "$OUT/game"
cd "$JVM"

CFLAGS=(--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -std=c99 -Wall -Wextra -Werror
        -isysroot "$TC" -isystem "$TC/include")

# 1. Compilation des trois unités
for src in src/classfile.c src/interp.c launcher_ps4/main_ps4.c; do
    "$CLANG" "${CFLAGS[@]}" "$src" -o "$OUT/$(basename "$src" .c).o"
done

# 2. Édition de liens en ELF
"$LLD" -m elf_x86_64 -pie --script "$TC/link.x" --eh-frame-hdr -L"$TC/lib" \
    "$TC/lib/crt1.o" "$OUT"/classfile.o "$OUT"/interp.o "$OUT"/main_ps4.o \
    -lc -lkernel -o "$OUT/launcher.elf"

# 3. ELF -> eboot.bin "fake"
OO_PS4_TOOLCHAIN="$TC" "$FSELF" -in "$OUT/launcher.elf" -out "$OUT/launcher.oelf" \
    -eboot "$OUT/game/eboot.bin" -ptype fake -library-path "$TC/lib" >/dev/null

# 4. Lancement dans ShadPS4 (cache confiné au projet)
set +e
XDG_CACHE_HOME="$JVM/tools/shadps4/cache" timeout 90 "$SHADPS4" "$OUT/game" > "$OUT/shadps4_run.log" 2>&1
RC=$?
set -e
echo "ShadPS4 code de sortie : $RC (journal : $OUT/shadps4_run.log)"
grep -a -E "launcher:|Bonjour" "$OUT/shadps4_run.log" || { echo "sortie absente" >&2; exit 1; }
