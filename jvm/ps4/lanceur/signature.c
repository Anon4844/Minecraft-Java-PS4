/* Vérification Ed25519 par TweetNaCl (domaine public, tools/tweetnacl, non modifié). */
#include <stdlib.h>
#include <string.h>
#include <tweetnacl.h>
#include "signature.h"

/* Réclamée par tweetnacl.c pour fabriquer des clés, ce que le launcher ne fait jamais. */
void randombytes(unsigned char *o, unsigned long long n) { (void)o; (void)n; abort(); }

/* RFC 8032, 5.1.7 : S doit être inférieur à l'ordre du groupe, ce que TweetNaCl ne contrôle pas. */
static int reduit(const unsigned char *s) {
    static const unsigned char ordre[32] = { 0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
                                             0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10 };
    int i;
    for(i = 31; i >= 0; i--) if(s[i] != ordre[i]) return s[i] < ordre[i];
    return 0;
}
int signatureValable(const unsigned char cle[32], const void *message, size_t n, const unsigned char signature[64]) {
    unsigned char *signe, *clair;
    unsigned long long k;
    int ok = 0;
    if(n > 1 << 20 || !reduit(signature + 32)) return 0;
    signe = malloc(n + 64); clair = malloc(n + 64);
    if(signe != NULL && clair != NULL) {
        memcpy(signe, signature, 64); if(n > 0) memcpy(signe + 64, message, n);
        ok = crypto_sign_open(clair, &k, signe, n + 64, cle) == 0;
    }
    free(signe); free(clair);
    return ok;
}
