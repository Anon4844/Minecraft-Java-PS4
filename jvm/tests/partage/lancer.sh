#!/usr/bin/env bash
# Essais PC du partage de compatibilité, sous ASan et UBSan, sans réseau -> build/essai_partage/
# ZXING=chemin de libZXing.so pour relire les codes QR (sinon cherchée dans /nix/store).
set -eu; cd "$(dirname "$0")/../.."
O=build/essai_partage; mkdir -p "$O"; rm -rf "$O/racine"; mkdir -p "$O/racine/meta"
ZXING="${ZXING:-$(ls /nix/store/*zxing-cpp-3*/lib/libZXing.so 2>/dev/null | head -1 || true)}"
F=(-O1 -g -Wall -Wextra -Wno-format-truncation -D_GNU_SOURCE -Ips4/lanceur)
cc "${F[@]}" -fsanitize=address,undefined -fno-sanitize-recover=all tests/partage/essai.c ps4/lanceur/{partage,json}.c -ldl -o "$O/essai"
# fuites cherchées sans ZXing, qui ne libère pas ses objets dans cet essai
"$O/essai" "$O/racine" "" > /dev/null
rm -rf "$O/racine"; mkdir -p "$O/racine/meta"
ASAN_OPTIONS=detect_leaks=0 "$O/essai" "$O/racine" "$ZXING"
perl tests/partage/agregation.pl build/github_partage/.github/scripts/rassembler.pl "$O" "$O/racine/lignes.txt"
rm -rf "$O/racine"; mkdir -p "$O/racine/meta"
"$O/essai" "$O/racine" "" "$O/compat.json" | tail -2
