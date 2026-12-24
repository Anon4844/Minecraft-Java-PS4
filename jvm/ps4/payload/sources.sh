# Sources communes au payload et à son essai sur PC (ROOT et P définis par l'appelant).
W="$ROOT/tools/wolfssl/wolfcrypt/src"
SOURCES=("$W"/{aes,asn,chacha,chacha20_poly1305,poly1305,rsa,coding,curve25519,ed25519,ecc,error,fe_operations,ge_operations,hash,hmac,kdf,logging,memory,random,sha,sha256,sha512,signature,sp_int,wc_encrypt,wc_port,wolfmath,cpuid}.c
         "$ROOT"/tools/wolfssh/src/{internal,io,keygen,log,ossh,port,ssh,wolfsftp}.c "$P"/{serveur,commandes,memoire}.c)
