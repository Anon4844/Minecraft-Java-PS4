#!/usr/bin/env bash
# Compile JamVM et les bibliothèques natives du JDK 8 pour la PS4, en un seul
# exécutable : build/ps4_jvm/java.elf puis build/ps4_jvm/eboot.bin.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TC="$ROOT/tools/oo/OpenOrbis/PS4Toolchain"
BIN="$ROOT/tools/llvm/bin"
JDK="$ROOT/tools/jdk8u-bsd/jdk/src"
# MOTEUR=hotspot : HotSpot (JIT) à la place de JamVM, dans build/ps4_hotspot
# MOTEUR=hotspot17 : Java 17 (Minecraft 1.17 et plus), dans build/ps4_hotspot17
# MOTEUR=hotspot21 : Java 21 (Minecraft 1.20.5 et plus), dans build/ps4_hotspot21
# MOTEUR=hotspot25 : Java 25 (Minecraft après 1.21.11), dans build/ps4_hotspot25
MOTEUR="${MOTEUR:-jamvm}"; JV=
case "$MOTEUR" in hotspot17) JV=17; NUM=17.0.21.1; MAJ=21; CLS=61 ;; hotspot21) JV=21; NUM=21.0.13.1; MAJ=13; CLS=65 ;; hotspot25) JV=25; NUM=25.0.5.1; MAJ=5; CLS=69 ;; esac
case "$MOTEUR" in jamvm) OUT="$ROOT/build/ps4_jvm" ;; hotspot) OUT="$ROOT/build/ps4_hotspot" ;; hotspot17|hotspot21|hotspot25) OUT="$ROOT/build/ps4_$MOTEUR" ;; *) echo "MOTEUR inconnu"; exit 1 ;; esac
# PUBLIC=1 : variante à publier, sans wolfSSL ni wolfSSH (Mbed TLS et TweetNaCl), donc sans atelier SSH
[ "${PUBLIC:-}" != 1 ] || OUT="${OUT}_public"
OUT="${SORTIE:-$OUT}"    # SORTIE : autre dossier, si le premier sert
MOT=(); VMLIB=(); EXPORTS="Java_|L3_Java_|JNI_OnLoad_[a-z0-9]+$|JNI_OnLoad_lwjgl_[a-z]+$"
if [ "$MOTEUR" = hotspot ]; then
    bash "$ROOT/ps4/hotspot/build_hotspot.sh" || exit 1
    MOT=(-DMOTEUR_HOTSPOT -I"$ROOT/ps4/hotspot"); EXPORTS="$EXPORTS|ZIP_|Canonicalize$|JDK_GetVersionInfo0$|VerifyClass|NewStringPlatform$|GetStringPlatformChars$"
fi
if [ -n "$JV" ]; then
    bash "$ROOT/ps4/hotspot$JV/build_hotspot.sh" || exit 1
    MOT=(-DMOTEUR_HOTSPOT -DPS4_JAVA=$JV -I"$ROOT/ps4/hotspot"); EXPORTS="$EXPORTS|ZIP_|JIMAGE_|JDK_Canonicalize$|JNU_NewStringPlatform$|JNU_GetStringPlatformChars$|JNI_OnLoad_management_ext$|VerifyClass|jio_"
    HDR="$ROOT/build/ps4_jni_headers$JV"; GEN=gen_headers$JV.sh
else
    HDR="$ROOT/build/ps4_jni_headers"; GEN=gen_headers.sh
fi
[ -f "$HDR/.ok" ] || { bash "$ROOT/ps4/$GEN" "$HDR" && touch "$HDR/.ok"; } || exit 1
JOBS="${JOBS:-$(nproc)}"

rm -rf "$OUT"; mkdir -p "$OUT/gen" "$OUT/jamvm" "$OUT/jdk" "$OUT/obj" "$OUT/log"
cp -r "$ROOT/tools/jamvm/src" "$OUT/jamvm/src"
for p in "$ROOT"/jamvm/patches/*.patch; do
    (cd "$OUT/jamvm" && GIT_CEILING_DIRECTORIES="$ROOT/build" git apply "$p")
done
SRC="$OUT/jamvm/src"

cat > "$OUT/gen/config.h" <<'H'
#define THREADED 1
#define DIRECT 1
#define INSTALL_DIR "/app0/jre"
#define HAVE_SYS_TIME_H 1
#define HAVE_UNISTD_H 1
#define HAVE_ENDIAN_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_LOCALE_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_FENV_H 1
#define HAVE_ALLOCA 1
#define HAVE_MMAP 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_STRTOL 1
#define HAVE_LIBRT 1
#define OPENJDK_VERSION 8
#define JSR292 1
#define JSR308 1
#define JSR335 1
#define JSR901 1
#define PACKAGE "jamvm"
#define VERSION "2.0.1-devel"
#define VERSION_MAJOR 2
#define VERSION_MINOR 0
#define VERSION_MICRO 1
H
cp "$SRC/arch/x86_64.h" "$OUT/gen/arch.h"
for h in classlib classlib-defs classlib-excep classlib-symbol; do
    cp "$SRC/classlib/openjdk/$h.h" "$OUT/gen/$h.h"
done

BASE=(--target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -std=gnu99
      -fcommon -fno-strict-aliasing -w -Wno-incompatible-function-pointer-types
      -Wno-int-conversion -Werror=implicit-function-declaration
      -D__ORBIS__ -D_GNU_SOURCE -D_BSD_SOURCE
      -isysroot "$TC" -I"$ROOT/ps4/include" -isystem "$TC/include"
      -include "$ROOT/ps4/compat.h")
VM=("${BASE[@]}" -DHAVE_CONFIG_H -I"$OUT/gen" -I"$SRC" -I"$SRC/interp"
    -I"$SRC/interp/engine" -I"$JDK/share/native/java/util/zip/zlib")
NAT=("${BASE[@]}" -D_ALLBSD_SOURCE -D_LITTLE_ENDIAN -DVM_LITTLE_ENDIAN -Djmm_interface=jdk_jmm_interface -DARCHPROPNAME='"amd64"'
     -DJDK_MAJOR_VERSION='"1"' -DJDK_MINOR_VERSION='"8"'
     -DJDK_MICRO_VERSION='"0"' -DJDK_UPDATE_VERSION='"514"'
     -DJDK_BUILD_NUMBER='"b01"' -DRELEASE='"1.8.0_514"' -I"$HDR"
     -I"$JDK/share/javavm/export" -I"$JDK/solaris/javavm/export"
     -I"$JDK/share/native/common" -I"$JDK/solaris/native/common"
     -I"$JDK/share/native/java/lang" -I"$JDK/solaris/native/java/lang"
     -I"$JDK/share/native/java/lang/fdlibm/include"
     -I"$JDK/share/native/java/io" -I"$JDK/solaris/native/java/io"
     -I"$JDK/share/native/java/net" -I"$JDK/solaris/native/java/net"
     -I"$JDK/solaris/native/java/util"
     -I"$JDK/share/native/java/util/zip" -I"$JDK/share/native/java/util/zip/zlib"
     -I"$JDK/share/native/sun/management" -I"$JDK/share/native/sun/nio/ch"
     -I"$JDK/solaris/native/sun/nio/ch" -DHEADLESS=true -D__MEDIALIB_OLD_NAMES -D__USE_J2D_NAMES
     -I"$JDK/share/native/sun/awt/image" -I"$JDK/share/native/sun/awt/image/cvutils"
     -I"$JDK/share/native/sun/awt/debug" -I"$JDK/share/native/sun/awt/medialib"
     -I"$JDK/share/native/sun/java2d" -I"$JDK/share/native/sun/java2d/loops"
     -I"$JDK/share/native/sun/java2d/pipe" -I"$JDK/share/native/sun/font"
     -I"$JDK/solaris/native/sun/awt" -I"$JDK/solaris/native/sun/java2d")

LISTE="$ROOT/ps4/natives.list"; ZLIB="$JDK/share/native/java/util/zip/zlib"; PROPRES=()
if [ -n "$JV" ]; then
    JDK="$ROOT/tools/jdk${JV}u-bsd/src"; LISTE="$ROOT/ps4/natives$JV.list"; ZLIB="$JDK/java.base/share/native/libzip/zlib"; PROPRES=("$ROOT/ps4/jdk${JV}_ps4.c")
    JB="$JDK/java.base"; JA="$JDK/java.desktop"
    NAT=("${BASE[@]}" -D_ALLBSD_SOURCE -D_LITTLE_ENDIAN -DVM_LITTLE_ENDIAN -D_LP64=1 -DARCHPROPNAME='"amd64"' -DPS4_JAVA=$JV -DHEADLESS=true
         -DVERSION_FEATURE=$JV -DVERSION_INTERIM=0 -DVERSION_UPDATE=$MAJ -DVERSION_PATCH=1 -DVERSION_BUILD=2 -DVERSION_NUMBER="\"$NUM\"" -DVERSION_STRING="\"$NUM\""
         -DVERSION_SHORT="\"$NUM\"" -DVERSION_SPECIFICATION="\"$JV\"" -DVERSION_DATE='"2026-11-17"' -DVERSION_PRE='""' -DVERSION_OPT='"ps4"' -DVENDOR_VERSION_STRING='""'
         -DVERSION_CLASSFILE_MAJOR=$CLS -DVERSION_CLASSFILE_MINOR=0 -DVENDOR='"atelier"' -DVENDOR_URL='""' -DVENDOR_URL_BUG='""' -DVENDOR_URL_VM_BUG='""'
         -I"$ROOT/build/hotspot${JV}_ps4/vm" -I"$HDR" -I"$ROOT/build/hotspot${JV}_gen/jvmtifiles" -I"$JDK/hotspot/share/include" -I"$JDK/hotspot/os/posix/include"
         -I"$JB/share/native/include" -I"$JB/unix/native/include")
    NAT+=(-include "$ROOT/ps4/hotspot$JV/protos.h")
    for d in "$JB"/share/native/{libfdlibm,libjava,libjimage,libnet,libnio,libnio/ch,libzip,libzip/zlib} "$JB"/unix/native/{libjava,libnet,libnio,libnio/ch,libnio/fs} \
             "$JDK/java.management/share/native/libmanagement" "$JDK/jdk.management/share/native/libmanagement_ext" "$JA"/share/native/common/awt/{debug,utility} "$JA/share/native/common/font" "$JA/share/native/libmlib_image" "$JA/share/native/common/awt/medialib" \
             "$JA/share/native/include" "$JA"/share/native/libawt/{awt/image,awt/image/cvutils,awt/medialib,java2d,java2d/loops,java2d/pipe} "$JA"/unix/native/{common/awt,include,libawt/java2d}; do NAT+=(-I"$d"); done
fi

FAILED="$OUT/failed"; : > "$FAILED"
# compile GROUPE SOURCE OPTIONS... (en parallèle, au plus JOBS à la fois)
compile() {
    local group="$1" src="$2" o; shift 2
    o="${src#"$ROOT"/}"; o="$(printf '%s' "$o" | tr '/. ' '___')"
    while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do wait -n || true; done
    ( "$BIN/clang" "$@" -c "$src" -o "$OUT/obj/$group-$o.o" 2> "$OUT/log/$o.txt" \
        || echo "$src|$OUT/log/$o.txt" >> "$FAILED" ) &
}

if [ "$MOTEUR" = jamvm ]; then
for f in "$SRC"/*.c "$SRC"/interp/{direct,inlining}.c \
         "$SRC"/interp/engine/{interp,interp2,relocatability}.c \
         "$SRC"/classlib/openjdk/*.c \
         "$SRC"/os/bsd/x86_64/{init.c,dll_md.c,callNative.S} \
         "$ROOT/jamvm/compat.c"; do
    extra=(); case "$f" in */engine/*) extra=(-fno-reorder-blocks) ;; esac
    compile vm "$f" "${VM[@]}" "${extra[@]}"
done
else
    compile vm "$ROOT/ps4/hotspot/systeme.c" "${BASE[@]}" "${MOT[@]}" ${GARDE:-}
fi
while IFS= read -r pat; do
    case "$pat" in ''|'#'*) continue ;; esac
    IFS=; for f in "$JDK"/$pat; do unset IFS
        case "$f" in */libjava/jio.c) continue ;;
            */libmanagement_ext/*) compile jdk "$f" "${NAT[@]}" -Djmm_interface=ext_jmm_interface -Djmm_version=ext_jmm_version -Djvm=ext_jvm -Dthrow_internal_error=ext_internal_error -DJNI_OnLoad="JNI_OnLoad_impl_$(basename "$f" .c)"; continue ;;
            */sun/security/ec/impl/*.c) compile jdk "$f" "${NAT[@]}" -I"$JDK/share/native/sun/security/ec" -DMP_API_COMPATIBLE -DNSS_ECC_MORE_THAN_SUITE_B; continue ;;
            *.cpp) compile jdk "$f" "${NAT[@]}" -std=gnu++14 -fno-rtti -fno-exceptions -fno-threadsafe-statics -isystem "$TC/include/c++/v1" -isystem "$TC/include"; continue ;;
            */nio/ch/Net.c|*/libnio/ch/Net.c) f="$ROOT/ps4/net_options.c" ;;
            */UnixNativeDispatcher.c) sed -f "$ROOT/ps4/nio_ps4.sed" "$f" > "$OUT/gen/UnixNativeDispatcher.c"; f="$OUT/gen/UnixNativeDispatcher.c" ;; esac
        # Un JNI_OnLoad par bibliothèque : noms distincts, voir jni_onload.c
        compile jdk "$f" "${NAT[@]}" -DJNI_OnLoad="JNI_OnLoad_impl_$(basename "$f" .c)"
    done
done < "$LISTE"
bash "$ROOT/ps4/gfx/build_shaders.sh" "$OUT/gen/shaders.h"
bash "$ROOT/ps4/gl/gen_jni.sh" "$ROOT/tools/mc189/lib/lwjgl-2.9.4-nightly-20150209.jar" "$OUT/gen/lwjgl_gl.c"
for f in "$ROOT"/ps4/{jni_onload,jna_ps4,jdk_ps4,net_ps4,main,heure}.c "${PROPRES[@]}" "$ROOT"/ps4/gfx/{gfx,gfx_jni}.c "$ROOT"/ps4/gl/{gl,lwjgl_jni,pad_jni,clavier,ime,roue}.c "$ROOT"/ps4/glsl/{lecture,calcul,gcn}.c "$ROOT"/ps4/son/{son,salle,son_ps4}.c "$OUT/gen/lwjgl_gl.c"; do
    [ -e "$f" ] && compile jdk "$f" "${NAT[@]}" "${MOT[@]}" ${EXTRA:-} -I"$OUT/gen" -I"$ROOT/ps4/gl"
done
# LWJGL 3 (Minecraft 1.14 et plus) : liens officiels, et notre fenêtre, notre son, notre OpenGL
bash "$ROOT/ps4/lwjgl3/generer.sh" "$OUT/gen"
L3M="$ROOT/tools/lwjgl3/lwjgl3/modules/lwjgl"
L3=("${NAT[@]}" -fgnu89-inline -DLWJGL_LINUX -Djvm=l3_jvm -Dpthread_key_create=l3_cle_creer -Dpthread_key_delete=l3_cle_oter -Dpthread_getspecific=l3_cle_lire -Dpthread_setspecific=l3_cle_ecrire -DJNI_OnLoad=JNI_OnLoad_impl_lwjgl3 -DJNI_OnUnload=JNI_OnUnload_impl_lwjgl3 -I"$L3M/core/src/main/c" -I"$L3M/core/src/main/c/linux" -I"$L3M/core/src/main/c/dyncall" -I"$L3M/opengl/src/main/c" -I"$L3M/stb/src/main/c" -I"$ROOT/ps4/lwjgl3")
for f in "$L3M"/core/src/main/c/*.c "$L3M"/core/src/generated/c/org_lwjgl_system_{JNI,MemoryAccessJNI,dyncall_DynCallback,jni_JNINativeInterface,libc_LibCErrno,libc_LibCStdlib,libc_LibCString}.c "$L3M"/stb/src/generated/c/*.c "$OUT"/gen/l3/*.c "$OUT/gen/lwjgl3_table.c" "$ROOT"/ps4/lwjgl3/{rappels,rappels_un,rappels_deux,fenetre,duo,audio,ecran_gl,shaders_gl,nanovg}.c; do
    [ "${f##*/}" = org_lwjgl_system_Callback.c ] && continue      # deux fois, une par joueur : rappels_un.c et rappels_deux.c
    [ "${f##*/}" = org_lwjgl_stb_STBImage.c ] && { mkdir -p "$OUT/gen/stb"; python3 "$ROOT/ps4/lwjgl3/images_geantes.py" "$f" "$OUT/gen/stb/org_lwjgl_stb_STBImage.c"; f="$OUT/gen/stb/org_lwjgl_stb_STBImage.c"; }
    compile jdk "$f" "${L3[@]}"
done
bash "$ROOT/ps4/lanceur/racines.sh" "$OUT/gen/racines.h"
if [ "${PUBLIC:-}" = 1 ]; then
    WS=("${BASE[@]}" -DPUBLIC ${EXTRA:-} -DMBEDTLS_USER_CONFIG_FILE='"mbed_config.h"' -I"$ROOT/ps4/lanceur" -I"$ROOT/ps4/gfx" -I"$ROOT/ps4/ssh" -I"$ROOT/tools/mbedtls/include" -I"$ROOT/tools/mbedtls/library" -I"$ROOT/tools/tweetnacl" -I"$OUT/gen" -I"$ROOT/build/lanceur_jars")
    CHIFFRE=("$ROOT"/tools/mbedtls/library/*.c "$ROOT/tools/tweetnacl/tweetnacl.c" "$ROOT"/ps4/lanceur/{hasard,signature}.c)
    ATELIER=("$ROOT/ps4/ssh/commandes.c")
else
# Atelier SSH : wolfSSL et wolfSSH réduits (user_settings.h), et la clé autorisée
{ echo "static const unsigned char cle_autorisee[] = {"
  cut -d" " -f2 "$ROOT/secret_ssh/cle.pub" | base64 -d | od -An -v -tu1 | sed "s/  */,/g; s/^,//; s/\$/,/"; echo "};"; } > "$OUT/gen/cle_autorisee.h"
    WS=("${BASE[@]}" -DWOLFSSL_USER_SETTINGS -I"$ROOT/ps4/lanceur" -I"$ROOT/ps4/gfx" -I"$ROOT/ps4/ssh" -I"$ROOT/tools/wolfssl" -I"$ROOT/tools/wolfssh" -I"$OUT/gen" -I"$ROOT/build/lanceur_jars")
    CHIFFRE=("$ROOT"/tools/wolfssl/wolfcrypt/src/{aes,asn,chacha,chacha20_poly1305,poly1305,rsa,coding,curve25519,ed25519,ecc,error,fe_operations,ge_operations,hash,hmac,kdf,logging,memory,random,sha,sha256,sha512,signature,sp_int,wc_encrypt,wc_port,wolfmath,cpuid}.c \
             "$ROOT"/tools/wolfssh/src/{internal,io,keygen,log,ossh,port,ssh,wolfsftp}.c "$ROOT"/tools/wolfssl/src/{internal,keys,ssl,tls,tls13,wolfio}.c)
    ATELIER=("$ROOT"/ps4/ssh/{ssh_ps4,commandes,jpeg}.c)
fi
for f in "${CHIFFRE[@]}" "$ROOT"/ps4/lanceur/{json,https,coeur,compte,github,ecran,texte,images,greffon,maj,langues,rapport,qr,stockage,partage,options_jeu,reglages,fils_java}.c "${ATELIER[@]}"; do
    compile ssh "$f" -I"$ZLIB" "${WS[@]}" "${MOT[@]}"
done
# Images du launcher (tous les moteurs) : libwebp, décodeur seul (BSD), et stb_image (domaine public)
for f in "$ROOT/ps4/lanceur/decode.c" "$ROOT"/tools/libwebp/src/{dec,demux,dsp,utils}/*.c; do
    case "$f" in */dsp/*enc*|*/dsp/cost*|*/dsp/ssim*|*/utils/bit_writer*|*/utils/huffman_encode*|*/utils/quant_levels_utils.c) continue ;; esac
    compile ssh "$f" "${BASE[@]}" -DPS4_IMAGES -I"$ROOT/tools/libwebp" -I"$ROOT/tools/libwebp/src" -I"$ROOT/tools/stb"
done
wait
report() {   # erreurs groupées, sans les chemins
    echo "ÉCHEC : $(wc -l < "$FAILED") fichier(s)"
    cut -d'|' -f2 "$FAILED" | while IFS= read -r l; do grep -h 'error:' "$l"; done \
        | sed 's|^.*/\([^/]*:[0-9]*:[0-9]*:\)|\1|' | sort | uniq -c | head -"${ERRS:-60}"
    exit 1
}
[ ! -s "$FAILED" ] || report

# Table des fonctions JNI, triée comme strcmp pour la recherche dichotomique
"$BIN/llvm-nm" --defined-only "$OUT"/obj/jdk-*.o \
    | awk -v e="^($EXPORTS)" '$2=="T" && $3 ~ e {print $3}' \
    | LC_ALL=C sort -u > "$OUT/gen/jni.txt"
{
    echo 'typedef struct { const char *name; void *func; } JniEntry;'
    echo 'extern const JniEntry jni_table[]; extern const int jni_table_count;'
} > "$OUT/gen/jni_table.h"
{
    echo '#include "jni_table.h"'
    sed 's/.*/extern void &(void);/' "$OUT/gen/jni.txt"
    echo 'const JniEntry jni_table[] = {'
    sed 's/.*/    {"&", (void *)&},/' "$OUT/gen/jni.txt"
    echo '};'
    echo 'const int jni_table_count = sizeof(jni_table) / sizeof(jni_table[0]);'
} > "$OUT/gen/jni_table.c"
# Bibliothèques Linux des mods : la table des fonctions de la libc, et ce qui diffère de Linux
bash "$ROOT/ps4/linux/generer.sh" "$OUT/gen/linux_table.c"
for f in "$OUT/gen/jni_table.c" "$OUT/gen/linux_table.c" "$ROOT/ps4/os_ps4.c" "$ROOT/ps4/fichiers_ps4.c" "$ROOT"/ps4/linux/{charger,linux,java}.c; do
    compile vm "$f" "${VM[@]}" "${MOT[@]}" $([ "${PUBLIC:-}" = 1 ] || echo -DNATIF)
done
wait
[ ! -s "$FAILED" ] || report

[ "$MOTEUR" = jamvm ] || VMLIB=(--whole-archive "$ROOT/build/${MOTEUR}_ps4/libjvm.a" --no-whole-archive -lc++ -lc++abi)
lier() {     # sortie, objets en plus
"$BIN/ld.lld" -m elf_x86_64 -pie $([ "${PUBLIC:-}" = 1 ] || echo --wrap=scePthreadCreate) --wrap=pthread_set_name_np --wrap=fopen --wrap=read --wrap=pread --wrap=readv --wrap=lseek --wrap=fstat --wrap=dup2 --wrap=mmap --wrap=munmap --wrap=realloc --wrap=__mmap --wrap=__munmap --wrap=sceGnmSubmitCommandBuffers --wrap=stat --wrap=lstat --wrap=mkdir --wrap=rmdir --wrap=unlink --wrap=chmod --wrap=truncate --wrap=rename --wrap=close --wrap=open --wrap=pthread_create --wrap=poll --wrap=exit --wrap=abort --wrap=ioctl --wrap=_write --wrap=write --wrap=_writev --wrap=pipe --wrap=getsockname --wrap=getrlimit --wrap=fcntl --wrap=access --wrap=getaddrinfo --wrap=getnameinfo --wrap=clock_gettime --wrap=pthread_cond_timedwait --wrap=pthread_mutex_timedlock --wrap=sceKernelGettimeofday --script "$TC/link.x" --eh-frame-hdr \
    --error-limit=0 -L"$TC/lib" "$TC/lib/crt1.o" "$OUT"/obj/*.o "${@:2}" \
    "${VMLIB[@]}" -lc -lkernel -lSceNet -lSceNetCtl -lSceSystemService -lScePad -lSceUserService -lSceVideoOut -lSceAudioOut -lSceGnmDriver -o "$1" 2> "$OUT/log/link.txt" \
    || { grep -oE 'undefined symbol: .*|duplicate symbol: .*|error: .*' "$OUT/log/link.txt" | sort | uniq -c; exit 1; }
    # le dossier du projet, que le compilateur écrit dans les messages d'erreur, est remplacé par des « / » en même nombre
    ROOT="$ROOT" perl -0777 -pi -e 's{\Q$ENV{ROOT}\E/}{"atelier" . "/" x (length($ENV{ROOT}) - 6)}ge' "$1"
}
# Le chargeur garde de la place pour les variables par thread d'une mise à jour ;
# la mise à jour elle-même (nouveau.elf, à envoyer dans /data/mcps4) n'en a pas besoin.
"$BIN/clang" "${WS[@]}" -c "$ROOT/ps4/ssh/chargeur.c" -o "$OUT/chargeur.o" && lier "$OUT/java.elf" "$OUT/chargeur.o"
"$BIN/clang" "${WS[@]}" -DTLS_RESERVE=16 -c "$ROOT/ps4/ssh/chargeur.c" -o "$OUT/chargeur_maj.o" && lier "$OUT/nouveau.elf" "$OUT/chargeur_maj.o"
(cd "$OUT" && OO_PS4_TOOLCHAIN="$TC" "$TC/bin/linux/create-fself" -in java.elf -out java.oelf -eboot eboot.bin -ptype fake \
    -library-path "$TC/lib") > "$OUT/log/fself.txt" || { cat "$OUT/log/fself.txt"; exit 1; }
echo "OK : $OUT/eboot.bin ($(wc -l < "$OUT/gen/jni.txt") fonctions JNI)"
# Le même moteur avec le pilote Mesa à la place de notre OpenGL (ps4/mesa/construire.sh) : nouveau_mesa.elf
if [ -n "$JV" ] && [ -e "$ROOT/build/mesa/mesa.o" ]; then
    mkdir -p "$OUT/mesa"; : > "$FAILED"; cp "$OUT"/obj/*.o "$OUT/mesa/"; mv "$OUT/obj" "$OUT/obj_gnm"; mv "$OUT/mesa" "$OUT/obj"
    compile jdk "$ROOT/ps4/lwjgl3/fenetre.c" "${L3[@]}" -DPS4_MESA; compile jdk "$ROOT/ps4/lwjgl3/duo.c" "${L3[@]}" -DPS4_MESA; compile jdk "$ROOT/ps4/lwjgl3/rappels.c" "${L3[@]}" -DPS4_MESA
    compile ssh "$ROOT/ps4/ssh/commandes.c" -I"$ZLIB" "${WS[@]}" "${MOT[@]}" -DPS4_MESA
    compile jdk "$ROOT/ps4/mesa/egl_ps4.c" "${BASE[@]}" -std=gnu11 -DEGL_NO_X11 -DMESA_EGL_NO_X11_HEADERS -I"$ROOT/tools/mesa/src/include"
    compile jdk "$ROOT/ps4/mesa/rangement.c" "${BASE[@]}" -std=gnu11 -I"$ZLIB"
    wait; [ ! -s "$FAILED" ] || report
    lier "$OUT/nouveau_mesa.elf" "$OUT/chargeur_maj.o" "$ROOT/build/mesa/mesa.o"
    echo "OK : nouveau_mesa.elf"
fi
