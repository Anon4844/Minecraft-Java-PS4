#!/usr/bin/env bash
# Compare la sortie de build/interp à la sortie de référence (tests/expected/)
# pour les programmes qui utilisent des classes du JDK.
# Ne construit pas l'interpréteur : build/interp doit déjà exister.
# Codes de sortie : 0 tout passe, 1 au moins un échec, 2 prérequis manquant.
set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)" || exit 2
cd "$ROOT" || exit 2

INTERP="$ROOT/build/interp"
JAVAC="$ROOT/tools/jdk21/bin/javac"
GEN_DIR="$ROOT/tests/classes_gen"
EXP_DIR="$ROOT/tests/expected"
PROGRAMS=(Jdk1 Jdk2 Jdk3)

die() { echo "ERREUR : $1" >&2; exit 2; }

[ -x "$INTERP" ] || die "build/interp absent : construire l'interpréteur d'abord (voir README.md)"
[ -x "$JAVAC" ] || die "javac absent : $JAVAC"
for p in "${PROGRAMS[@]}"; do
    [ -f "tests/java/$p.java" ] || die "source absente : tests/java/$p.java"
    [ -f "$EXP_DIR/$p.out" ] || die "référence absente : tests/expected/$p.out"
done

TMP="$(mktemp -d)" || die "mktemp a échoué"
trap 'rm -rf "$TMP"' EXIT

mkdir -p "$GEN_DIR"
sources=()
for p in "${PROGRAMS[@]}"; do sources+=("tests/java/$p.java"); done
"$JAVAC" -Xlint:-options -encoding UTF-8 --release 8 -d "$GEN_DIR" "${sources[@]}" \
    || die "échec de javac"

fail=0
for p in "${PROGRAMS[@]}"; do
    timeout 30 "$INTERP" "$GEN_DIR/$p.class" > "$TMP/$p.out" 2> "$TMP/$p.err"
    code=$?
    if [ "$code" -eq 0 ] && cmp -s "$TMP/$p.out" "$EXP_DIR/$p.out"; then
        echo "[PASS] $p"
        continue
    fi
    fail=$((fail + 1))
    echo "[FAIL] $p (code de sortie $code)"
    [ "$code" -eq 124 ] && echo "    délai de 30 s dépassé"
    sed 's/^/    stderr | /' "$TMP/$p.err"
    diff -u --label "attendu" --label "obtenu" "$EXP_DIR/$p.out" "$TMP/$p.out" \
        | sed 's/^/    /'
done

echo "----------------------------------------"
echo "Résumé : $((${#PROGRAMS[@]} - fail)) PASS, $fail FAIL"
if [ "$fail" -gt 0 ]; then
    echo "ÉCHEC : build/interp n'exécute pas correctement ces programmes JDK." >&2
    echo "Tant que le lecteur jimage n'est pas branché, les classes du JDK" >&2
    echo "ne sont pas chargées et cet échec est attendu (voir stderr ci-dessus)." >&2
    exit 1
fi
exit 0
