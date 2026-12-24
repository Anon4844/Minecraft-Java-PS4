#!/usr/bin/env bash
# Compare HotSpot et JamVM (déjà compilée par jamvm/build_pc.sh) sur l'
# initialisation de Minecraft 1.8.9 et sur une mesure de vitesse.
# Les VM passent l'une après l'autre pour que les temps soient comparables.
set -u
cd "$(dirname "${BASH_SOURCE[0]}")/../.." || exit 2
JAVA=tools/jdk8/bin/java
OUT=build/mc189
rm -rf "$OUT/classes"; mkdir -p "$OUT/classes"
tools/jdk8/bin/javac -encoding UTF-8 -d "$OUT/classes" \
    tests/mc189/Bench.java tests/mc189/outils/BootTest.java || exit 2
CP="$OUT/classes:tools/mc189/client.jar:$(ls tools/mc189/lib/*.jar | tr '\n' ':')"
fail=0
for t in Bench outils.BootTest; do
    for vm in hotspot jamvm jamvm-inline; do
        opt=(); [ "$vm" = hotspot ] || opt=("-XXaltjvm=$vm")
        # -Xms : sans lui, JamVM prend 1/64 de la RAM, parfois plus que -Xmx.
        timeout 30 "$JAVA" "${opt[@]}" -Xms64m -Xmx512m -cp "$CP" "$t" \
            > "$OUT/$t.$vm.out" 2> "$OUT/$t.$vm.err"
        rc=$?
        if [ "$rc" -eq 0 ] && cmp -s "$OUT/$t.hotspot.out" "$OUT/$t.$vm.out"; then
            echo "[PASS] $t $vm"
        else
            echo "[FAIL] $t $vm (code $rc)"; fail=1
        fi
        head -20 "$OUT/$t.$vm.out" "$OUT/$t.$vm.err" | sed 's/^/    /'
    done
done
exit "$fail"
