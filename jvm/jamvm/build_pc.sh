#!/usr/bin/env bash
# Compile JamVM (tools/jamvm) pour le PC et l'installe comme VM alternative du
# JDK 8 local : tools/jdk8/bin/java -XXaltjvm=jamvm ...
# Remplace autogen.sh/configure : automake et libtool ne sont pas requis.
# MODE=direct (défaut) : aucun code généré à l'exécution, comme sur une PS4
#                        sans mémoire exécutable.
# MODE=inline          : recopie de code machine à l'exécution (plus rapide).
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MODE="${MODE:-direct}"
OUT="$ROOT/build/jamvm_pc_$MODE"
# Les patchs s'appliquent à une copie : tools/jamvm reste identique à l'amont.
SRC="$OUT/src"
rm -rf "$OUT"; mkdir -p "$SRC"
cp -r "$ROOT/tools/jamvm/src/." "$SRC/"
for p in "$ROOT"/jamvm/patches/*.patch; do
    (cd "$OUT" && GIT_CEILING_DIRECTORIES="$ROOT/build" git apply "$p")
done
CC="${CC:-gcc}"
ZDEV="${ZLIB_DEV:-$(ls -d /nix/store/*-zlib-1*-dev 2>/dev/null | head -1)}"
ZLIB="${ZLIB_LIB:-}"
if [ -z "$ZLIB" ] && [ -n "$ZDEV" ]; then
    ZLIB="$(cat "$ZDEV"/nix-support/propagated-build-inputs 2>/dev/null | tr ' ' '\n' | grep zlib | head -1)/lib"
fi

mkdir -p "$OUT/gen"
cat > "$OUT/gen/config.h" <<'H'
#define THREADED 1
#define DIRECT 1
#define INSTALL_DIR "/usr/local/jamvm"
#define HAVE_SYS_TIME_H 1
#define HAVE_UNISTD_H 1
#define HAVE_ENDIAN_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_LOCALE_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_FENV_H 1
#define HAVE_ALLOCA 1
#define HAVE_MMAP 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_STRTOL 1
#define HAVE_SETLOCALE 1
#define HAVE_LC_MESSAGES 1
#define HAVE_TLS 1
#define HAVE_LIBRT 1
#define OPENJDK_VERSION 8
#define JSR292 1
#define JSR308 1
#define JSR335 1
#define JSR901 1
#define PACKAGE "jamvm"
#define VERSION "2.0.1-devel"
#define VERSION_MAJOR 2
#define VERSION_MINOR 0
#define VERSION_MICRO 1
H
if [ "$MODE" = inline ]; then
    printf '#define INLINING 1\n#define RUNTIME_RELOC_CHECKS 1\n' >> "$OUT/gen/config.h"
fi
cp "$SRC/arch/x86_64.h" "$OUT/gen/arch.h"
for h in classlib classlib-defs classlib-excep classlib-symbol; do
    cp "$SRC/classlib/openjdk/$h.h" "$OUT/gen/$h.h"
done

FLAGS=(-std=gnu99 -O2 -g -fPIC -fcommon -fno-strict-aliasing -w -DHAVE_CONFIG_H
       -I"$OUT/gen" -I"$SRC" -I"$SRC/interp" -I"$SRC/interp/engine")
[ -n "$ZDEV" ] && FLAGS+=(-I"$ZDEV/include")

objs=(); pids=()
for f in "$ROOT/jamvm/compat.c" "$SRC"/*.c "$SRC"/interp/{direct,inlining}.c \
         "$SRC"/interp/engine/{interp,interp2,relocatability}.c \
         "$SRC"/classlib/openjdk/*.c "$SRC"/os/linux/os.c \
         "$SRC"/os/linux/x86_64/{init.c,dll_md.c,callNative.S}; do
    o="$OUT/$(printf '%s' "${f#"$ROOT"/}" | tr '/.' '__').o"
    objs+=("$o")
    extra=(); case "$f" in */engine/*) extra=(-fno-reorder-blocks) ;; esac
    "$CC" "${FLAGS[@]}" "${extra[@]}" -c "$f" -o "$o" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done

# libjava.so réclame "libjvm.so" : sans ce soname, elle ne se charge pas.
"$CC" -shared -Wl,-soname,libjvm.so -o "$OUT/libjvm.so" "${objs[@]}" \
    ${ZLIB:+-L"$ZLIB" -Wl,-rpath,"$ZLIB"} -lz -lpthread -ldl -lm -lrt
VM="jamvm"; [ "$MODE" = inline ] && VM="jamvm-inline"
DEST="$ROOT/tools/jdk8/jre/lib/amd64/$VM"
mkdir -p "$DEST"; cp "$OUT/libjvm.so" "$DEST/libjvm.so"
echo "OK : java -XXaltjvm=$VM"
