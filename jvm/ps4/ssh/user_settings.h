/* wolfSSL et wolfSSH : le strict nécessaire pour un serveur SSH moderne. */
#ifndef USER_SETTINGS_H
#define USER_SETTINGS_H
/* client HTTPS du launcher */
#define NO_WOLFSSL_SERVER
#define WOLFSSL_TLS13
#define HAVE_TLS_EXTENSIONS
#define HAVE_SUPPORTED_CURVES
#define HAVE_SNI
#define HAVE_HKDF
#define WC_RSA_PSS
#define WC_RSA_BLINDING
#define HAVE_EXTENDED_MASTER
#define NO_SESSION_CACHE
#define WOLFSSL_ALT_NAMES
#define HAVE_CHACHA
#define HAVE_POLY1305
#define SP_INT_BITS 4096
#define WOLFSSL_WOLFSSH
#define WOLFSSH_SFTP
#define WOLFSSH_KEYGEN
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
#define NO_OLD_TLS
#define HAVE_ECC
#define HAVE_ECC384
#define HAVE_ECC521
#define WOLFSSL_ALT_CERT_CHAINS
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
#define WOLFSSL_SP_MATH_ALL
#define TFM_TIMING_RESISTANT
#define ECC_TIMING_RESISTANT
#define WC_NO_HARDEN_CURVE25519_BLINDING_WARN
#define HAVE_HASHDRBG
#define WOLFSSL_NO_GETPID
int ps4Seed(unsigned char *out, unsigned int n);
#define CUSTOM_RAND_GENERATE_SEED ps4Seed
#endif
