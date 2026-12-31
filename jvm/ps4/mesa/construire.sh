#!/usr/bin/env bash
# Construit Mesa (OpenGL radeonsi, portage Orbis sous MIT) en archives statiques pour la PS4 : pilote de secours.
# Rien n'est installé : Python, Meson, Ninja, Flex et Bison sont pris en lecture seule dans /nix/store.
# Usage : construire.sh [compat|config|tout]     sorties : build/mesa/
set -euo pipefail
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"; T="$R/tools/mesa"; O="$R/build/mesa"; W="${TMPDIR:-/tmp}/mesa-outils"
export OO_PS4_TOOLCHAIN="$R/tools/oo/OpenOrbis/PS4Toolchain"
n() { ls -d /nix/store/*-$1 2>/dev/null | grep -v '\.drv$' | head -1; }
PY="$(n 'python3-3.14.*')"
export PYTHONPATH="$(for m in mako markupsafe pyyaml packaging; do printf '%s/lib/python3.14/site-packages:' "$(n "python3.14-$m-*[0-9]")"; done)" PYTHONDONTWRITEBYTECODE=1
export PATH="$R/tools/llvm/bin:$PY/bin:$(n 'meson-1*[0-9]')/bin:$(n 'ninja-1*[0-9]')/bin:$(n 'flex-2*[0-9]')/bin:$(n 'bison-3*[0-9]')/bin:$(n 'gnum4-1*[0-9]')/bin:$PATH"
mkdir -p "$O"
# les correctifs du portage, une seule fois
if [ ! -e "$T/src/.correctifs" ]; then
    for p in "$T"/src/orbis-port/patches/*.patch; do git -C "$T/src" apply "$p" || { echo "refusé : $p"; exit 1; }; done; touch "$T/src/.correctifs"
fi
# nos retouches : capture d'écran ; pas de variable par fil avec une valeur de départ (notre chargeur n'en veut pas)
P="$T/src/src/egl/drivers/dri2/platform_orbis.c"; grep -q orbis_gl_ecran "$P" || cat "$R/ps4/mesa/capture.c.txt" >> "$P"
# taille de texture permise : le quart du tas annoncé la bornait à 4096 points, trop peu pour les planches des gros modpacks
P="$T/src/src/gallium/drivers/radeonsi/gfx/si_gfx_screen.c"; sed -i "s|caps->max_texture_mb = sscreen->info.max_heap_size_kb / 1024 / 4;|caps->max_texture_mb = 512;   /* PS4 : 8192 x 8192 avec ses niveaux */|" "$P"
P="$T/src/src/mesa/glapi/shared-glapi/core.c"; grep -q 'ps4_sans_valeur' "$P" || perl -0pi -e 's/(__THREAD_INITIAL_EXEC struct _glapi_table \*_mesa_glapi_tls_Dispatch)\s*=[^;]*;/$1; \/* ps4_sans_valeur *\//; s/return _mesa_glapi_tls_Dispatch;/return _mesa_glapi_tls_Dispatch ? _mesa_glapi_tls_Dispatch : (struct _glapi_table *) table_noop_array;/' "$P"
perl "$R/ps4/mesa/garlic.pl" "$T/src/src/amd/common/ac_orbis_drm.c" || { echo "refusé : garlic.pl"; exit 1; }
# réserve : une image de plus est refusée (le jeu continue sans elle) avant que le pilote n'ait plus de quoi travailler, ce qui arrêtait tout
P="$T/src/src/gallium/drivers/radeonsi/si_texture.c"; grep -q ps4_reserve "$P" || perl -0pi -e 's/(   tex = CALLOC_STRUCT_CL\(si_texture\);\n   if \(!tex\)\n      goto error;\n)/   \/* ps4_reserve *\/\n   if (!plane0 && !imported_buf && alloc_size > 65536) {\n      extern int ps4_images_pleines(uint64_t);\n      if (ps4_images_pleines(alloc_size))\n         return NULL;\n   }\n\n$1/ or die "motif absent"' "$P"
python3 "$R/ps4/mesa/reserve.py" "$T/src" "$R/ps4/mesa/reserve.c.txt" || exit 1
[ -e "$T/compat/build/liborbis-compat.a" ] && [ "${1:-}" != compat ] || bash "$T/compat/build.sh" --no-check > "$O/compat.txt" 2>&1 || { tail -20 "$O/compat.txt"; exit 1; }
[ "${1:-}" != compat ] || exit 0
mkdir -p "$O/cross/lib/pkgconfig"
sed -e "s|@OO_PS4_TOOLCHAIN@|$OO_PS4_TOOLCHAIN|g; s|@ORBIS_CROSS@|$O/cross|g; s|@ORBIS_COMPAT@|$T/compat|g; s|@ORBIS_KIT@|$T/kit|g" \
    -e "s|@ORBIS_CC@|clang|; s|@ORBIS_CXX@|clang++|; s|@ORBIS_AR@|llvm-ar|; s|@ORBIS_STRIP@|llvm-strip|" "$T/kit/cmake/orbis.ini.in" > "$O/cross/n.ini"
cmp -s "$O/cross/n.ini" "$O/cross/orbis.ini" || cp "$O/cross/n.ini" "$O/cross/orbis.ini"
export PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$O/cross/lib/pkgconfig"
[ -e "$O/obj/build.ninja" ] || meson setup "$O/obj" "$T/src" --cross-file "$O/cross/orbis.ini" -Ddefault_library=static -Dwrap_mode=nodownload \
    -Dzstd=disabled -Dzlib=disabled -Dshader-cache=disabled -Dvalgrind=disabled -Dlmsensors=disabled -Dlibunwind=disabled -Dvulkan-drivers= -Dgallium-drivers=radeonsi -Damd-use-llvm=false -Dllvm=disabled \
    -Dopengl=true -Dgles1=disabled -Dgles2=disabled -Degl=enabled -Dglx=disabled -Dgbm=disabled -Dglvnd=disabled -Dvideo-codecs= -Dxmlconfig=disabled -Dbuildtype=release -Dplatforms=orbis \
    -Dradeonsi-build-id="$(cat "$T"/src/orbis-port/patches/*.patch | sha1sum | cut -c1-40)" > "$O/config.txt" 2>&1 || { tail -25 "$O/config.txt"; exit 1; }
[ "${1:-}" != config ] || exit 0
if command -v ninja > /dev/null; then
nice ninja -C "$O/obj" -j "${JOBS:-16}" -k 0 > "$O/ninja.txt" 2>&1 || { grep -a 'error:\|FAILED' "$O/ninja.txt" | sort | uniq -c | sort -rn | head -30 | cut -c1-240; exit 1; }
tail -1 "$O/ninja.txt"
else python3 "$R/ps4/mesa/sans_ninja.py" "$O/obj"; fi
# un seul objet, dont seules nos entrées sont visibles : aucun conflit de noms avec Java ni avec nos bibliothèques
NOMS="eglGetDisplay eglInitialize eglQueryString eglBindAPI eglChooseConfig eglCreateContext eglCreateWindowSurface eglMakeCurrent eglGetProcAddress eglGetError eglSwapBuffers orbis_gl_ecran ps4_images_mo"
S="$OO_PS4_TOOLCHAIN"
clang --target=x86_64-pc-freebsd12-elf -isysroot "$S" -fPIC -O2 -std=gnu11 -D__PS4__ -DPS4 -D__ORBIS__ -D_BSD_SOURCE=1 -DHAVE_PTHREAD -DHAVE_STRUCT_TIMESPEC -isystem "$T/compat/include" -isystem "$S/include" \
    -I"$T/src/include" -I"$T/src/src" -I"$T/src/src/vulkan/wsi" -c "$T/src/src/vulkan/wsi/wsi_orbis.c" -o "$O/wsi.o"
ld.lld -r -m elf_x86_64 -o "$O/tout.o" $(printf -- '-u %s ' $NOMS) "$O/wsi.o" --start-group "$O"/obj/src/egl/libEGL.a "$O"/obj/src/gallium/targets/dri/libgallium-*.a "$T/compat/build/liborbis-compat.a" --end-group
llvm-objcopy $(printf -- '--keep-global-symbol=%s ' $NOMS) --redefine-sym pthread_key_create=mesa_cle_creer --redefine-sym pthread_key_delete=mesa_cle_oter \
    --redefine-sym pthread_getspecific=mesa_cle_lire --redefine-sym pthread_setspecific=mesa_cle_ecrire "$O/tout.o" "$O/mesa.o"
echo "OK : $O/mesa.o"
