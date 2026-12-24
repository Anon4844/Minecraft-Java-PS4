#!/usr/bin/env bash
# Construit le payload « SSH permanent » : build/payload/ssh.bin (à envoyer au BinLoader de GoldHEN).
# Options : BLOQUANT=1 (serveur dans le fil de BinLoader), CLE=fichier.pub, SORTIE=dossier.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
P="$ROOT/ps4/payload"; OUT="${SORTIE:-$ROOT/build/payload}"
TC="$ROOT/tools/oo/OpenOrbis/PS4Toolchain"; BIN="$ROOT/tools/llvm/bin"
CLE="${CLE:-$ROOT/secret_ssh/cle.pub}"
JOBS="${JOBS:-4}"
rm -rf "$OUT/gen" "$OUT/obj"; mkdir -p "$OUT/gen" "$OUT/obj"

[ "$(cut -d' ' -f1 "$CLE")" = ssh-ed25519 ] || { echo "cle publique attendue : ssh-ed25519"; exit 1; }
{ echo "static const unsigned char cle_autorisee[] = {"
  cut -d" " -f2 "$CLE" | base64 -d | od -An -v -tu1 | sed "s/  */,/g; s/^,//; s/\$/,/"; echo "};"; } > "$OUT/gen/cle_autorisee.h"

CF=(--target=x86_64-pc-freebsd12-elf -fPIC -fvisibility=hidden -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
    -ffunction-sections -fdata-sections -O2 -std=gnu99 -fno-strict-aliasing -w -Werror=implicit-function-declaration
    -D__ORBIS__ -D_GNU_SOURCE -D_BSD_SOURCE -isysroot "$TC" -I"$ROOT/ps4/include" -isystem "$TC/include" -include "$ROOT/ps4/compat.h"
    -DWOLFSSL_USER_SETTINGS -I"$P" -I"$ROOT/tools/wolfssl" -I"$ROOT/tools/wolfssh" -I"$OUT/gen" ${BLOQUANT:+-DBLOQUANT} ${EXTRA:-})
# shellcheck source=sources.sh
. "$P/sources.sh"
pids=()
for f in "${SOURCES[@]}" "$P/systeme_ps4.c"; do
    while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do wait -n; done
    nice "$BIN/clang" "${CF[@]}" -c "$f" -o "$OUT/obj/$(basename "$f" .c).o" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done

# libkernel d'abord : tout ce qu'elle offre est importé, musl (libc.a) ne complète qu'en calcul pur
"$BIN/ld.lld" -m elf_x86_64 -pie -Bsymbolic --no-dynamic-linker --hash-style=sysv --gc-sections ${WHY:+"--why-extract=$OUT/why.txt"} -z now -z norelro \
    --script "$P/image.ld" -Map "$OUT/carte.txt" "$OUT"/obj/*.o "$TC/lib/libkernel.so" "$TC/lib/libc.a" -o "$OUT/serveur.elf"
"$BIN/llvm-strip" "$OUT/serveur.elf" -o "$OUT/serveur.strip.elf"

# Garde-fous : musl ne doit apporter ni appel système, ni accès au fil d'exécution (fs:)
"$BIN/llvm-objdump" -d --no-show-raw-insn "$OUT/serveur.elf" | awk '/^[0-9a-f]+ <.*>:$/{f=$2} /%fs:|\tsyscall/{print f}' | sort -u > "$OUT/interdits.txt"
# (__lockfile : jamais atteint, vsnprintf travaille sur un FILE sans verrou, lock = -1)
if grep -vxE '<(liberer|ps4Seed|__lockfile)>:' "$OUT/interdits.txt"; then echo "ECHEC : ces fonctions touchent au noyau ou au fil d'execution"; exit 1; fi

"$BIN/clang" --target=x86_64-pc-freebsd12-elf -fPIE -ffreestanding -fno-builtin -fno-stack-protector -fno-jump-tables -mno-sse \
    -fno-asynchronous-unwind-tables -fvisibility=hidden -Os -Wall -nostdinc -isystem "$TC/include" -c "$P/depart.c" -o "$OUT/depart.o"
"$BIN/clang" --target=x86_64-pc-freebsd12-elf -DIMAGE="\"$OUT/serveur.strip.elf\"" -c "$P/image.S" -o "$OUT/image.o"
"$BIN/ld.lld" -m elf_x86_64 --script "$P/depart.ld" "$OUT/depart.o" "$OUT/image.o" -o "$OUT/ssh.elf"
"$BIN/llvm-objcopy" -O binary "$OUT/ssh.elf" "$OUT/ssh.bin"
"$BIN/llvm-nm" -u "$OUT/serveur.elf" | awk '{print $NF}' | LC_ALL=C sort > "$OUT/imports.txt"
"$BIN/llvm-nm" -D --defined-only "$TC/lib/libkernel.so" | awk '{print $NF}' | LC_ALL=C sort -u > "$OUT/obj/libkernel.txt"
if LC_ALL=C comm -23 "$OUT/imports.txt" "$OUT/obj/libkernel.txt" | grep .; then echo "ECHEC : imports hors libkernel"; exit 1; fi
K=$(cut -d" " -f2 "$CLE" | base64 -d | od -An -v -tx1 | tr -d " \n")
case "$(od -An -v -tx1 "$OUT/ssh.bin" | tr -d " \n")" in *"$K"*) ;; *) echo "ECHEC : cle publique absente du payload"; exit 1 ;; esac
echo "OK : $OUT/ssh.bin ($(wc -c < "$OUT/ssh.bin") octets, $(wc -l < "$OUT/imports.txt") fonctions de libkernel)"
