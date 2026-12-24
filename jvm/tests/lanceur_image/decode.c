/* Décodeurs et réduction du texte sous AddressSanitizer : les fichiers donnés, puis tronqués et abîmés au hasard (graine fixe). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "decode.h"
#include "texte.h"
static int essai(const unsigned char *d, size_t n, int bl, int bh) {
    unsigned char *c = malloc(n ? n : 1), *p;     /* taille exacte : tout débordement de lecture se voit */
    int l = 0, h = 0, ok;
    if(n) memcpy(c, d, n);
    p = imageDecoder(c, n, bl, bh, &l, &h);
    ok = p != NULL;
    if(ok && (l < 1 || h < 1 || l > bl || h > bh)) { printf("FAUTE : %d x %d hors de la boîte\n", l, h); exit(1); }
    if(ok) { volatile unsigned s = 0; size_t i; for(i = 0; i < (size_t)l * h * 4; i++) s += p[i]; }
    free(p); free(c);
    return ok;
}
static unsigned alea(void) { static unsigned g = 2463534242u; g ^= g << 13; g ^= g >> 17; g ^= g << 5; return g; }
int main(int c, char **a) {
    static unsigned char d[8 << 20], m[8 << 20];
    int i, k, j;
    for(i = 1; i < c; i++) {
        FILE *f = fopen(a[i], "rb");
        size_t n = f ? fread(d, 1, sizeof(d), f) : 0;
        int entier, reussis = 0;
        const char *nom = strrchr(a[i], '/');
        if(f) fclose(f);
        entier = essai(d, n, 128, 128); essai(d, n, 640, 360); essai(d, n, 1, 1);
        for(k = 0; k <= 64; k++) reussis += essai(d, n * k / 64 ? n * k / 64 - 1 : 0, 128, 128);
        for(k = 0; k < 600 && n > 16; k++) {
            memcpy(m, d, n);
            for(j = 1 + alea() % 8; j > 0; j--) m[k % 2 ? alea() % n : alea() % (n < 64 ? n : 64)] ^= 1 << alea() % 8;
            essai(m, k % 3 ? n : alea() % n, 128, 128);
        }
        printf("%-22s %7zu octets : %s, %d/65 coupures acceptées\n", nom ? nom + 1 : a[i], n, entier ? "décodée" : "refusée", reussis);
    }
    {   /* texte : morceaux de Markdown et de HTML collés au hasard */
        static const char *const t[] = { "<", ">", "</", "<!--", "-->", "![", "](", ")", "[", "]", "#", "*", "`", "```", "\n", "|", "&", ";", "&#x", "p", "li", "style", "a", " ", "é", "\xF0\x9F", "\x80", "\xC3", "http://", "> ", "- ", "1. ", "\\" };
        for(k = 0; k < 20000; k++) {
            char s[600], *p, *r;
            int n = 0, max = 16 + alea() % 500;
            s[0] = 0;
            for(j = alea() % 60; j > 0 && n < 500; j--) n += snprintf(s + n, sizeof(s) - n, "%s", t[alea() % (sizeof(t) / sizeof(t[0]))]);
            p = strdup(s);
            r = texteReduire(p, max);
            if(r == NULL || (int)strlen(r) >= max) { printf("FAUTE : texte trop long\n"); return 1; }
            free(r); texteNettoyer(p); free(p);
        }
        printf("texte : 20000 mélanges\n");
    }
    return 0;
}
