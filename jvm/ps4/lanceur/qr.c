#include <stdlib.h>
#include <string.h>
#include "qr.h"

typedef struct { int c; unsigned char *m, fixe[QR_MAX * QR_MAX]; } Qr;
static void poser(Qr *q, int x, int y, int noir) { q->m[y * q->c + x] = noir; q->fixe[y * q->c + x] = 1; }
/* Produit dans le corps à 256 éléments de Reed-Solomon (polynôme 0x11D). */
static int fois(int a, int b) { int r = 0, i; for(i = 7; i >= 0; i--) { r = (r << 1) ^ ((r >> 7) * 0x11D); r ^= ((b >> i) & 1) * a; } return r; }
static void correction(const unsigned char *d, int nd, unsigned char *e, int ne) {
    unsigned char g[30] = { 0 };
    int i, j, racine = 1;
    g[ne - 1] = 1;
    for(i = 0; i < ne; i++) {       /* polynôme générateur */
        for(j = 0; j < ne; j++) { g[j] = fois(g[j], racine); if(j + 1 < ne) g[j] ^= g[j + 1]; }
        racine = fois(racine, 2);
    }
    memset(e, 0, ne);
    for(i = 0; i < nd; i++) {
        int f = d[i] ^ e[0];
        memmove(e, e + 1, ne - 1); e[ne - 1] = 0;
        for(j = 0; j < ne; j++) e[j] ^= fois(g[j], f);
    }
}
static void viseur(Qr *q, int cx, int cy) {      /* un des trois grands carrés, et sa bordure blanche */
    int x, y;
    for(y = -4; y <= 4; y++) for(x = -4; x <= 4; x++) {
        int d = abs(x) > abs(y) ? abs(x) : abs(y);
        if(cx + x >= 0 && cx + x < q->c && cy + y >= 0 && cy + y < q->c) poser(q, cx + x, cy + y, d != 2 && d != 4);
    }
}
static void format(Qr *q, int masque) {
    int r = masque, i, b, c = q->c;       /* niveau M : 00 */
    for(i = 0; i < 10; i++) r = (r << 1) ^ ((r >> 9) * 0x537);
    b = (masque << 10 | r) ^ 0x5412;
#define BIT(n) ((b >> (n)) & 1)
    for(i = 0; i <= 5; i++) poser(q, 8, i, BIT(i));
    poser(q, 8, 7, BIT(6)); poser(q, 8, 8, BIT(7)); poser(q, 7, 8, BIT(8));
    for(i = 9; i < 15; i++) poser(q, 14 - i, 8, BIT(i));
    for(i = 0; i < 8; i++) poser(q, c - 1 - i, 8, BIT(i));
    for(i = 8; i < 15; i++) poser(q, 8, c - 15 + i, BIT(i));
    poser(q, 8, c - 8, 1);
#undef BIT
}
static void masquer(Qr *q, int k) {
    int x, y;
    for(y = 0; y < q->c; y++) for(x = 0; x < q->c; x++) {
        int v = k == 0 ? (x + y) % 2 : k == 1 ? y % 2 : k == 2 ? x % 3 : k == 3 ? (x + y) % 3 : k == 4 ? (x / 3 + y / 2) % 2
              : k == 5 ? x * y % 2 + x * y % 3 : k == 6 ? (x * y % 2 + x * y % 3) % 2 : ((x + y) % 2 + x * y % 3) % 2;
        if(v == 0 && !q->fixe[y * q->c + x]) q->m[y * q->c + x] ^= 1;
    }
}
/* Les quatre règles de la norme : suites, pavés, faux viseurs, équilibre du noir. */
static int penalite(const Qr *q) {
    int x, y, s, p = 0, noirs = 0, c = q->c;
    for(s = 0; s < 2; s++) for(y = 0; y < c; y++) {
        int suite = 0, avant = -1, fenetre = 0;
        for(x = 0; x < c; x++) {
            int v = q->m[s ? x * c + y : y * c + x];
            suite = v == avant ? suite + 1 : 1; avant = v;
            if(suite == 5) p += 3; else if(suite > 5) p++;
            fenetre = (fenetre << 1 | v) & 0x7FF;
            if(x >= 10 && (fenetre == 0x5D0 || fenetre == 0x05D)) p += 40;
        }
    }
    for(y = 0; y < c; y++) for(x = 0; x < c; x++) {
        const unsigned char *m = q->m + y * c + x;
        noirs += *m;
        if(x + 1 < c && y + 1 < c && m[0] == m[1] && m[0] == m[c] && m[0] == m[c + 1]) p += 3;
    }
    return p + abs(noirs * 20 - c * c * 10) / (c * c) * 10;
}
int qrFaire(const char *texte, unsigned char m[QR_MAX * QR_MAX]) {
    static const int donnees[] = { 16, 28, 44, 64 }, corr[] = { 10, 16, 26, 18 }, blocs[] = { 1, 1, 1, 2 };
    unsigned char d[64] = { 0 }, e[2][26], tout[100];
    Qr q;
    int n = strlen(texte), v, i, j, k = 0, x, y, bit = 0, nd, nb, parBloc, meilleur = 0, moins = 1 << 30;
    for(v = 0; v < 4 && n > donnees[v] - 2; v++) ;
    if(v == 4) return 0;
    nd = donnees[v]; nb = blocs[v]; parBloc = nd / nb;
    d[0] = 0x40 | n >> 4; d[1] = n << 4;                                   /* mode octets, longueur */
    for(i = 0; i < n; i++) { d[i + 1] |= (unsigned char)texte[i] >> 4; d[i + 2] = (unsigned char)texte[i] << 4; }
    for(i = n + 2; i < nd; i++) d[i] = (i - n - 2) & 1 ? 0x11 : 0xEC;       /* remplissage */
    for(j = 0; j < nb; j++) correction(d + j * parBloc, parBloc, e[j], corr[v]);
    for(i = 0; i < parBloc; i++) for(j = 0; j < nb; j++) tout[k++] = d[j * parBloc + i];       /* blocs entrelacés */
    for(i = 0; i < corr[v]; i++) for(j = 0; j < nb; j++) tout[k++] = e[j][i];

    memset(&q, 0, sizeof(q)); q.c = 21 + 4 * v; q.m = m;
    memset(m, 0, QR_MAX * QR_MAX);
    for(i = 0; i < q.c; i++) { poser(&q, 6, i, !(i & 1)); poser(&q, i, 6, !(i & 1)); }
    viseur(&q, 3, 3); viseur(&q, q.c - 4, 3); viseur(&q, 3, q.c - 4);
    if(v > 0) for(y = -2; y <= 2; y++) for(x = -2; x <= 2; x++) poser(&q, q.c - 7 + x, q.c - 7 + y, abs(x) == 2 || abs(y) == 2 || (!x && !y));
    format(&q, 0);
    for(x = q.c - 1; x > 0; x -= 2) {            /* deux colonnes à la fois, en zigzag depuis la droite */
        if(x == 6) x = 5;
        for(i = 0; i < q.c; i++) for(j = 0; j < 2; j++) {
            y = (x + 1) & 2 ? i : q.c - 1 - i;
            if(!q.fixe[y * q.c + x - j] && bit < k * 8) { m[y * q.c + x - j] = (tout[bit / 8] >> (7 - bit % 8)) & 1; bit++; }
        }
    }
    for(i = 0; i < 8; i++) {
        masquer(&q, i); format(&q, i);
        if((j = penalite(&q)) < moins) { moins = j; meilleur = i; }
        masquer(&q, i);
    }
    masquer(&q, meilleur); format(&q, meilleur);
    return q.c;
}
