/* wolfCrypt et wolfSSH seuls, serveur SSH moderne (dérivé de ps4/ssh/user_settings.h, sans TLS). */
#ifndef USER_SETTINGS_H
#define USER_SETTINGS_H
#define WOLFCRYPT_ONLY
#define WOLFSSL_WOLFSSH
#define WOLFSSH_SFTP
#define WOLFSSH_KEYGEN
#define NO_WOLFSSH_CLIENT
#define SP_INT_BITS 4096
#define WOLFSSL_SP_MATH_ALL
#define HAVE_HKDF
#define WC_RSA_PSS
#define WC_RSA_BLINDING
#define HAVE_CHACHA
#define HAVE_POLY1305
#define NO_PWDBASED
#define NO_PKCS12
#define NO_PKCS8_ENC
#define NO_MAIN_DRIVER
#define NO_DSA
#define NO_DH
#define NO_PSK
#define NO_MD4
#define NO_MD5
#define NO_RC4
#define NO_DES3
#define HAVE_ECC
#define HAVE_ECC384
#define HAVE_ECC521
#define HAVE_ED25519
#define HAVE_CURVE25519
#define WOLFSSL_ED25519_STREAMING_VERIFY
#define WOLFSSL_KEY_GEN
#define WOLFSSL_ASN_TEMPLATE
#define WOLFSSL_SHA224
#define WOLFSSL_SHA384
#define WOLFSSL_SHA512
#define HAVE_AESGCM
#define GCM_TABLE_4BIT
#define WOLFSSL_AES_COUNTER
#define WOLFSSL_AES_DIRECT
#define TFM_TIMING_RESISTANT
#define ECC_TIMING_RESISTANT
#define WC_NO_HARDEN_CURVE25519_BLINDING_WARN
#define HAVE_HASHDRBG
#define WOLFSSL_NO_GETPID
#define WOLFSSL_NO_ATOMICS
int ps4Seed(unsigned char *out, unsigned int n);
#define CUSTOM_RAND_GENERATE_SEED ps4Seed
#endif
