#!/usr/bin/env bash
# En-têtes JNI du JDK 21 (build/ps4_jni_headers21) : javah n'existe plus, et les sources natives n'ont besoin que des
# constantes des classes. On les lit avec javap.
set -eu
export LC_ALL=C
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; OUT="${1:-$ROOT/build/ps4_jni_headers21}"; J="$ROOT/tools/jdk21"; S="$ROOT/tools/jdk21u-bsd/src"
mkdir -p "$OUT"; TMP="$(mktemp -d "$ROOT/build/hdr.XXXX")"; trap 'rm -rf "$TMP"' EXIT
find "$S" -path '*/native/*' \( -name '*.c' -o -name '*.h' -o -name '*.cpp' \) -print0 | xargs -0 grep -hoE '#[[:space:]]*include[[:space:]]+"(java|sun|jdk|com)_[A-Za-z0-9_]+\.h"' | grep -oE '(java|sun|jdk|com)_[A-Za-z0-9_]+' | sort -u > "$TMP/want"
"$J/bin/jimage" list "$J/lib/modules" \
    | awk '/^Module: /{m=$2; next} /^    [^ ].*\.class$/{p=$1; gsub("/",".",p); print m, p}' | sed -n 's/\.class$//p' | awk '{h=$2; gsub(/[.$]/,"_",h); print h, $1, $2}' | sort > "$TMP/have"
join "$TMP/want" "$TMP/have" > "$TMP/classes"
while read -r h m c; do : > "$OUT/$h.h"; done < "$TMP/classes"
for m in $(cut -d' ' -f2 "$TMP/classes" | sort -u); do
    awk -v m="$m" '$2==m{print $3}' "$TMP/classes" | xargs -d '\n' "$J/bin/javap" --module "$m" -p -constants > "$TMP/javap"
    awk -v O="$OUT" '
      /^([a-z]+ )*(class|interface|enum) .*\{$/ { for(i=1;i<=NF;i++) if($i=="class"||$i=="interface"||$i=="enum"){c=$(i+1); break} sub(/<.*/,"",c); gsub(/[.$]/,"_",c); f=O "/" c ".h"; print "#include \"jni.h\"" > f; next }
      /static final (int|long|short|byte|boolean) [A-Za-z0-9_$]+ = / { t=$0; sub(/.*static final /,"",t); split(t,a," "); v=t; sub(/^[^=]*= /,"",v); sub(/;$/,"",v); sub(/l$/,"LL",v)
        if(v=="true")v=1; if(v=="false")v=0; if(v=="-2147483648")v="(-2147483647-1)"; if(v=="-9223372036854775808LL")v="(-9223372036854775807LL-1)"
        if(a[1]=="float"||a[1]=="double") sub(/d$/,"",v); n=a[2]; gsub(/\$/,"_",n); print "#undef " c "_" n "\n#define " c "_" n " " v > f }' "$TMP/javap"
done
echo "$(ls "$OUT" | wc -l) en-tetes, manquants : $(join -v1 "$TMP/want" "$TMP/have" | tr '\n' ' ' | cut -c1-300)"
