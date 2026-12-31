#!/usr/bin/env bash
# Version PC du coeur, mêmes réglages de chiffrement que la console -> build/lanceur_pc/lanceur
# PUBLIC=1 : ceux de la variante publique (Mbed TLS) -> build/lanceur_pc_public/lanceur
set -eu; cd "$(dirname "$0")/../.."; W=tools/wolfssl; M=tools/mbedtls
if [ "${PUBLIC:-}" = 1 ]; then
    O="${O:-build/lanceur_pc_public}"; LIB="$O/mbed.a"; TEMOIN=ps4/lanceur/mbed_config.h
    C=(-DPUBLIC -DMBEDTLS_USER_CONFIG_FILE='"mbed_config.h"' -I"$M/include" -I"$M/library"); S=("$M"/library/*.c)
else
    O="${O:-build/lanceur_pc}"; LIB="$O/wolf.a"; TEMOIN=ps4/ssh/user_settings.h
    C=(-DWOLFSSL_USER_SETTINGS -Ips4/ssh -I"$W")
    S=("$W"/wolfcrypt/src/{aes,asn,chacha,chacha20_poly1305,coding,curve25519,ed25519,ecc,error,fe_operations,ge_operations,hash,hmac,kdf,logging,memory,poly1305,random,rsa,sha,sha256,sha512,signature,sp_int,wc_encrypt,wc_port,wolfmath}.c "$W"/src/{internal,keys,ssl,tls,tls13,wolfio}.c)
fi
mkdir -p "$O/o"; bash ps4/lanceur/racines.sh "$O/racines.h"
Z=tools/jdk8u-bsd/jdk/src/share/native/java/util/zip/zlib      # celle du JDK, comme sur la console
F=(-I"$Z" -O2 -g -D_GNU_SOURCE "${C[@]}" -Ips4/lanceur -Ibuild/lanceur_jars -I"$O")
if [ ! -e "$LIB" ] || [ "$TEMOIN" -nt "$LIB" ]; then
    rm -f "$O"/o/*.o "$LIB"
    for f in "${S[@]}"; do
        while [ "$(jobs -rp | wc -l)" -ge "${JOBS:-12}" ]; do wait -n || true; done
        gcc "${F[@]}" -w -c "$f" -o "$O/o/$(basename "$f" .c).o" &
    done; wait; ar rcs "$LIB" "$O"/o/*.o
fi
gcc "${F[@]}" -Wall ps4/lanceur/{json,https,coeur,compte,github,texte,langues,partage,greffon,reglages,fils_java,pc}.c "$Z"/{zadler32,zcrc32,inflate,inffast,inftrees,zutil}.c "$LIB" -lpthread -lm -o "$O/lanceur.neuf"; mv "$O/lanceur.neuf" "$O/lanceur"; echo "OK : $O/lanceur"
