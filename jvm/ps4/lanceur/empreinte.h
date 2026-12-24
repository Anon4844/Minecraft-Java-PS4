/* SHA-1 (fichiers de Mojang et Modrinth) et SHA-256 (mises à jour) : wolfCrypt, ou Mbed TLS dans la variante PUBLIC. */
#ifndef EMPREINTE_H
#define EMPREINTE_H
#ifdef PUBLIC
#include <mbedtls/sha1.h>
#include <mbedtls/sha256.h>
typedef mbedtls_sha1_context Sha1;
typedef mbedtls_sha256_context Sha256;
static inline void sha1Debut(Sha1 *s) { mbedtls_sha1_init(s); mbedtls_sha1_starts(s); }
static inline void sha1Ajouter(Sha1 *s, const void *d, size_t n) { mbedtls_sha1_update(s, d, n); }
static inline void sha1Fin(Sha1 *s, unsigned char *h) { mbedtls_sha1_finish(s, h); mbedtls_sha1_free(s); }
static inline void sha256Debut(Sha256 *s) { mbedtls_sha256_init(s); mbedtls_sha256_starts(s, 0); }
static inline void sha256Ajouter(Sha256 *s, const void *d, size_t n) { mbedtls_sha256_update(s, d, n); }
static inline void sha256Fin(Sha256 *s, unsigned char *h) { mbedtls_sha256_finish(s, h); mbedtls_sha256_free(s); }
#else
#include <wolfssl/wolfcrypt/settings.h>
#include <wolfssl/wolfcrypt/sha.h>
#include <wolfssl/wolfcrypt/sha256.h>
typedef wc_Sha Sha1;
typedef wc_Sha256 Sha256;
static inline void sha1Debut(Sha1 *s) { wc_InitSha(s); }
static inline void sha1Ajouter(Sha1 *s, const void *d, size_t n) { wc_ShaUpdate(s, d, n); }
static inline void sha1Fin(Sha1 *s, unsigned char *h) { wc_ShaFinal(s, h); }
static inline void sha256Debut(Sha256 *s) { wc_InitSha256(s); }
static inline void sha256Ajouter(Sha256 *s, const void *d, size_t n) { wc_Sha256Update(s, d, n); }
static inline void sha256Fin(Sha256 *s, unsigned char *h) { wc_Sha256Final(s, h); }
#endif
#endif
