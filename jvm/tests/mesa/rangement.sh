#!/usr/bin/env bash
# Le rangement des textures, sur le pilote OpenGL de ce PC, sans fenêtre.
cd "$(dirname "$0")/../.."; E="$(ls -d /nix/store/*libglvnd-*/lib 2>/dev/null | head -1)"; I=tools/mesa/src/include; Z=tools/jdk21u-bsd/src/java.base/share/native/libzip/zlib; O=build/essai_rangement; mkdir -p $O
[ -e $O/deflate.o ] || (cd $O && gcc -O2 -w -DHAVE_UNISTD_H -c ../../$Z/{zadler32,compress,zcrc32,deflate,inffast,inflate,inftrees,trees,uncompr,zutil}.c)
gcc -g -O1 -fsanitize=address,undefined -DATTENTE=200 -Wall -I$I -I$Z -o $O/essai tests/mesa/rangement.c ps4/mesa/rangement.c $O/*.o "$E/libEGL.so.1" -lpthread 2>&1 | grep -E 'error|warning' | head
ASAN_OPTIONS=detect_leaks=0 LD_LIBRARY_PATH="$E:/run/opengl-driver/lib" timeout 60 $O/essai
