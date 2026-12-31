#!/usr/bin/env bash
# JRE 17 réduit pour la PS4 (build/jre17) : classes officielles d'Eclipse Temurin, sans bibliothèques Linux.
# HotSpot vérifie seulement que quelques .so existent : elles sont vides, leur code est dans l'exécutable.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; J="$ROOT/tools/jdk17"; O="$ROOT/build/jre17"; T="$O.tmp"
rm -rf "$T"
"$J/bin/jlink" --module-path "$J/jmods" --output "$T" --include-locales=en,fr --no-header-files --no-man-pages --strip-java-debug-attributes ${COMPRESSE:+--compress=$COMPRESSE} \
    --add-modules java.base,java.compiler,java.datatransfer,java.desktop,java.instrument,java.logging,java.management,java.naming,java.net.http,java.prefs,java.rmi,java.scripting,java.security.jgss,java.security.sasl,java.sql,java.transaction.xa,java.xml,java.xml.crypto,jdk.management,jdk.net,jdk.unsupported,jdk.zipfs,jdk.crypto.ec,jdk.charsets,jdk.localedata,jdk.httpserver,jdk.naming.dns,jdk.dynalink,jdk.random
rm -rf "$T/bin" "$T/legal" "$T"/lib/{server,*.so,jexec,jspawnhelper,jrt-fs.jar,classlist}
mkdir -p "$T/lib/server"; for l in java zip jimage verify; do printf 'lie\n' > "$T/lib/lib$l.so"; done; printf 'lie\n' > "$T/lib/server/libjvm.so"
rm -rf "$O"; mv "$T" "$O"; du -sh "$O" | cut -f1; ls "$O" "$O/lib" | tr '\n' ' '; echo
