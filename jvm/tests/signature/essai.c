/* Vecteurs du RFC 8032 (rfc8032.txt) par ps4/lanceur/signature.c : tous acceptés, et refusés dès qu'un bit change.
 * « essai cle message signature » : 0 si la signature (fichiers bruts) est valable. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "signature.h"

static size_t hexa(const char *s, unsigned char *o) {
    size_t i; unsigned v;
    if(*s == '-') return 0;
    for(i = 0; s[2 * i] && sscanf(s + 2 * i, "%2x", &v) == 1; i++) o[i] = v;
    return i;
}
static size_t lire(const char *f, unsigned char *o, size_t max) {
    FILE *d = fopen(f, "rb"); size_t n = d ? fread(o, 1, max, d) : 0;
    if(d) fclose(d);
    return n;
}
int main(int c, char **a) {
    static unsigned char cle[32], m[1 << 16], sig[64];
    static char l[1 << 13], nom[32], hc[80], hm[1 << 12], hs[140];
    static const unsigned char ordre[32] = { 0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58, 0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
                                             0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10 };
    int fautes = 0, vus = 0;
    FILE *f;
    if(c == 4) {
        size_t n = lire(a[2], m, sizeof(m));
        return lire(a[1], cle, 32) == 32 && lire(a[3], sig, 64) == 64 && signatureValable(cle, m, n, sig) ? 0 : 1;
    }
    if(c != 2 || (f = fopen(a[1], "r")) == NULL) return 2;
    while(fgets(l, sizeof(l), f) != NULL) {
        size_t n, i; int b, acceptes = 0, essais = 0, ok, malleable, k, r;
        if(l[0] == '#' || sscanf(l, "%31s %79s %4095s %139s", nom, hc, hm, hs) != 4) continue;
        hexa(hc, cle); n = hexa(hm, m); hexa(hs, sig);
        ok = signatureValable(cle, m, n, sig);
        for(i = 0; i < 64; i++) for(b = 0; b < 8; b++) { sig[i] ^= 1 << b; acceptes += signatureValable(cle, m, n, sig); sig[i] ^= 1 << b; essais++; }
        for(i = 0; i < 32; i++) { cle[i] ^= 1; acceptes += signatureValable(cle, m, n, sig); cle[i] ^= 1; essais++; }
        for(i = 0; i < n; i += 1 + n / 64) { m[i] ^= 0x80; acceptes += signatureValable(cle, m, n, sig); m[i] ^= 0x80; essais++; }
        m[n] = 0; acceptes += signatureValable(cle, m, n + 1, sig); essais++;                             /* allongé */
        if(n) { acceptes += signatureValable(cle, m, n - 1, sig); essais++; }                             /* raccourci */
        for(k = r = 0; k < 32; k++) { r += sig[32 + k] + ordre[k]; sig[32 + k] = r; r >>= 8; }            /* S + L : à refuser */
        malleable = signatureValable(cle, m, n, sig);
        printf("%s %s (%zu octets) : vecteur %s, %d altérations acceptées sur %d, S+L %s\n", ok && !acceptes && !malleable ? "ok   " : "FAUTE",
               nom, n, ok ? "accepté" : "refusé", acceptes, essais, malleable ? "accepté" : "refusé");
        fautes += !ok || acceptes || malleable; vus++;
    }
    fclose(f);
    printf("%d vecteurs, %d faute(s)\n", vus, fautes);
    return fautes || vus != 5;
}
