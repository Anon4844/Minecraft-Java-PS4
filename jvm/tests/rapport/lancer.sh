#!/usr/bin/env bash
# Essais PC du rapport de plantage et du code QR, sous ASan et UBSan, sans réseau. Le QR est relu par ZXing
# si une bibliothèque est déjà là (ZXING=chemin de libZXing.so, sinon cherchée dans /nix/store).
set -eu; cd "$(dirname "$0")/../.."
O=build/essai_rapport; mkdir -p "$O"; rm -rf "$O/racine"; mkdir -p "$O/racine"
ZXING="${ZXING:-$(ls /nix/store/*zxing-cpp-3*/lib/libZXing.so 2>/dev/null | head -1 || true)}"
cc -O1 -g -Wall -Wno-format-truncation -fsanitize=address,undefined -fno-sanitize-recover=all -D_GNU_SOURCE \
    -DRAPPORT_USB="\"$PWD/$O/racine/usb\"" -Ips4/lanceur tests/rapport/essai.c ps4/lanceur/{rapport,qr,json}.c -ldl -o "$O/essai"
UBSAN_OPTIONS=print_stacktrace=1 timeout 60 "$O/essai" "$PWD/$O/racine" "$ZXING"
