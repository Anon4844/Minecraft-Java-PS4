#!/usr/bin/env bash
# Génère les en-têtes JNI du JDK (build/ps4_jni_headers) : ceux que les sources
# natives incluent, pour les classes présentes dans rt.jar.
set -eu
export LC_ALL=C   # même ordre pour sort et join
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT="${1:-$ROOT/build/ps4_jni_headers}"
RT="$ROOT/tools/jdk8/jre/lib/rt.jar"
mkdir -p "$OUT"
TMP="$(mktemp -d "$ROOT/build/hdr.XXXX")"; trap 'rm -rf "$TMP"' EXIT
grep -rhoE '#include[[:space:]]+"(java|sun|jdk)_[A-Za-z0-9_]+\.h"' \
    "$ROOT"/tools/jdk8u-bsd/jdk/src/{share,solaris}/native | grep -oE '(java|sun|jdk)_[A-Za-z0-9_]+' | sort -u > "$TMP/want"
unzip -Z1 "$RT" '*.class' | sed 's/\.class$//' | awk '{h=$0; gsub(/[\/$]/,"_",h); print h, $0}' | sort > "$TMP/have"
join "$TMP/want" "$TMP/have" | cut -d' ' -f2 | tr '/' '.' > "$TMP/classes"
xargs -d '\n' "$ROOT/tools/jdk8/bin/javah" -d "$OUT" -bootclasspath "$RT" < "$TMP/classes"
