/* Clavier à l'écran : AZERTY, piloté à la manette, dessiné en rectangles par-dessus l'image. */
#include <stdint.h>
#include <string.h>
#include "jni.h"
#include "clavier.h"

uint64_t sceKernelGetProcessTime(void);

enum { HAUT = 0x10, DROITE = 0x20, BAS = 0x40, GAUCHE = 0x80, OPTIONS = 8, L2 = 0x100, R2 = 0x200, L1 = 0x400, R1 = 0x800,
       TRIANGLE = 0x1000, ROND = 0x2000, CROIX = 0x4000, CARRE = 0x8000, PAVE = 0x100000 };
enum { MAJ, PAGE, ESPACE, TAB, EFFACER, ENTREE };
#define COLS 10
#define LIGNES 5

static const int pages[2][LIGNES][COLS + 1] = {
    { L"1234567890", L"azertyuiop", L"qsdfghjklm", L"wxcvbnéèàç", L".,'-/!?:_@" },
    { L"1234567890", L"()[]{}<>\"|", L"+-*=%#&\\^~", L"âêîôûùëïüö", L";$€`.,?!'@" },
};
/* dernière ligne : première colonne et largeur de chaque grande touche */
static const struct { int col, large; } speciales[6] = { {0,2}, {2,1}, {3,3}, {6,1}, {7,1}, {8,2} };

typedef struct { int ouvert, maj, page, col, ligne; unsigned int avant; uint64_t repete; } Clavier;
static Clavier claviers[2] = { { .col = 0, .ligne = 1 }, { .col = 0, .ligne = 1 } };

void clavierOuvrir(int j, int ouvrir) {
    Clavier *k = &claviers[j & 1];
    if(ouvrir && !k->ouvert) { k->avant = ~0u; k->maj = 0; k->page = 0; }     /* rien avant un relâchement */
    k->ouvert = ouvrir;
}
int clavierOuvert(int j) { return claviers[j & 1].ouvert; }

/* lettre simple d'un caractère accentué, et son signe : 1 aigu, 2 grave, 3 circonflexe, 4 tréma, 5 cédille */
static int decomposer(int c, int *signe) {
    static const struct { int c, base, signe; } t[] = {
        {L'é','e',1},{L'è','e',2},{L'à','a',2},{L'ç','c',5},{L'ù','u',2},{L'â','a',3},{L'ê','e',3},{L'î','i',3},{L'ô','o',3},{L'û','u',3},
        {L'ë','e',4},{L'ï','i',4},{L'ü','u',4},{L'ö','o',4} };
    int i;
    *signe = 0;
    for(i = 0; i < (int)(sizeof(t) / sizeof(t[0])); i++) {
        if(c == t[i].c) { *signe = t[i].signe; return t[i].base; }
        if(c == t[i].c - 32) { *signe = t[i].signe; return t[i].base - 32; }     /* majuscule */
    }
    return c;
}
static int majuscule(int c) { return (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfc && c != 0xf7) ? c - 32 : c; }

static ClavierFrappe frappe(int code2, int code3, int car) { ClavierFrappe f = { code2, code3, car }; return f; }
static ClavierFrappe lettre(int c) {
    /* codes de LWJGL 2 des lettres a à z ; la disposition est déjà appliquée */
    static const unsigned char l2[26] = { 30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44 };
    if(c >= 'a' && c <= 'z') return frappe(l2[c - 'a'], c - 32, c);
    if(c >= 'A' && c <= 'Z') return frappe(l2[c - 'A'], c, c);
    if(c >= '1' && c <= '9') return frappe(2 + c - '1', c, c);
    if(c == '0') return frappe(11, c, c);
    if(c == '/') return frappe(53, 47, c);
    if(c == '.') return frappe(52, 46, c);
    if(c == ',') return frappe(51, 44, c);
    if(c == '-') return frappe(12, 45, c);
    return frappe(0, 0, c);
}

static void deplacer(Clavier *k, unsigned int b) {
    if(b & HAUT) k->ligne = (k->ligne + LIGNES) % (LIGNES + 1);
    if(b & BAS) k->ligne = (k->ligne + 1) % (LIGNES + 1);
    if(k->ligne < LIGNES) {
        if(b & GAUCHE) k->col = (k->col + COLS - 1) % COLS;
        if(b & DROITE) k->col = (k->col + 1) % COLS;
    } else if(b & (GAUCHE | DROITE)) {      /* d'une grande touche à l'autre */
        int i;
        for(i = 0; i < 5 && k->col >= speciales[i].col + speciales[i].large; i++) ;
        i = (i + (b & DROITE ? 1 : 5)) % 6;
        k->col = speciales[i].col;
    }
}

int clavierLire(int j, unsigned int boutons, ClavierFrappe f[CLAVIER_MAX]) {
    Clavier *k = &claviers[j & 1];
    uint64_t t = sceKernelGetProcessTime();
    unsigned int neufs, rep = HAUT | BAS | GAUCHE | DROITE | CARRE | L1 | R1 | CROIX, b;
    int n = 0, i;
    if(!k->ouvert) return 0;
    neufs = boutons & ~k->avant; k->avant = boutons;
    b = neufs;
    if(neufs & rep) k->repete = t + 400000;
    else if((boutons & rep) && t >= k->repete) { b |= boutons & rep & ~CROIX; k->repete = t + 90000; }
    deplacer(k, b);
    if(b & L2) k->maj = !k->maj;
    if(b & CROIX) {
        if(k->ligne < LIGNES) {
            int c = pages[k->page][k->ligne][k->col];
            f[n++] = lettre(k->maj ? majuscule(c) : c);
        } else {
            for(i = 0; i < 5 && k->col >= speciales[i].col + speciales[i].large; i++) ;
            if(i == MAJ) k->maj = !k->maj;
            else if(i == PAGE) k->page = !k->page;
            else if(i == ESPACE) f[n++] = frappe(57, 32, ' ');
            else if(i == TAB) f[n++] = frappe(15, 258, 9);
            else if(i == EFFACER) f[n++] = frappe(14, 259, 8);
            else b |= R2;
        }
    }
    if(b & CARRE) f[n++] = frappe(14, 259, 8);
    if(b & TRIANGLE) f[n++] = frappe(57, 32, ' ');
    if(b & L1) f[n++] = frappe(203, 263, 0);            /* curseur du champ */
    if(b & R1) f[n++] = frappe(205, 262, 0);
    if(neufs & (R2 | OPTIONS) || (b & R2 & ~boutons)) { f[n++] = frappe(28, 257, 13); k->ouvert = 0; }
    else if(neufs & (ROND | PAVE)) k->ouvert = 0;
    return n;
}

/* ---- dessin ---- */
/* police 5 x 7, par colonnes, bit 0 en haut : caractères 32 à 126 */
static const unsigned char police[95][5] = {
    {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},
    {0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},{0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
    {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},
    {0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},{8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},{0,0x7F,0x41,0x41,0},{2,4,8,0x10,0x20},{0,0x41,0x41,0x7F,0},{4,2,1,2,4},{0x40,0x40,0x40,0x40,0x40},
    {0,1,2,4,0},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{8,0x7E,9,1,2},{0x0C,0x52,0x52,0x52,0x3E},
    {0x7F,8,4,4,0x78},{0,0x44,0x7D,0x40,0},{0x20,0x40,0x44,0x3D,0},{0x7F,0x10,0x28,0x44,0},{0,0x41,0x7F,0x40,0},{0x7C,4,0x18,4,0x78},{0x7C,8,4,4,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,8},{8,0x14,0x14,0x18,0x7C},{0x7C,8,4,4,8},{0x48,0x54,0x54,0x54,0x20},{4,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},{0,8,0x36,0x41,0},{0,0,0x7F,0,0},{0,0x41,0x36,8,0},{8,4,8,0x10,8} };

typedef struct { ClavierRect rect; void *ctx; } Toile;
static void caractere(const Toile *t, int x, int y, int e, int c, unsigned int rgb) {
    static const unsigned char euro[5] = { 0x14, 0x3E, 0x55, 0x55, 0x41 };
    static const char signes[5][2][6] = { { "...#.", "..#.." }, { ".#...", "..#.." }, { "..#..", ".#.#." }, { ".....", ".#.#." }, { "", "" } };
    const unsigned char *g;
    int signe, i, j, base = decomposer(c, &signe);
    if(c == L'€') g = euro;
    else if(base < 32 || base > 126) return;
    else g = police[base - 32];
    for(j = 0; j < 7; j++) {        /* les points voisins d'une ligne font un seul rectangle */
        if(signe && signe < 5 && base == 'i' && j < 2) continue;
        for(i = 0; i < 5; i++) if(g[i] >> j & 1) {
            int d = i;
            while(i + 1 < 5 && (g[i + 1] >> j & 1)) i++;
            t->rect(t->ctx, x + d * e, y + j * e, (i - d + 1) * e, e, rgb);
        }
    }
    if(signe == 5) { t->rect(t->ctx, x + 2 * e, y + 7 * e, e, e, rgb); t->rect(t->ctx, x + e, y + 8 * e, e * 2, e, rgb); }
    else if(signe) {        /* au-dessus : plus haut sur une majuscule */
        int haut = base >= 'A' && base <= 'Z' ? y - 3 * e : y;
        for(j = 0; j < 2; j++) for(i = 0; i < 5; i++) if(signes[signe - 1][j][i] == '#') t->rect(t->ctx, x + i * e, haut + j * e, e, e, rgb);
    }
}
/* no_builtin : sinon le compilateur en fait un wcslen, faux avec la bibliothèque de la console */
__attribute__((no_builtin("wcslen"))) static int longueur(const int *s) { int n = 0; while(s[n]) n++; return n; }
static void texte(const Toile *t, int cx, int cy, int e, const int *s, unsigned int rgb) {     /* centré */
    int n = longueur(s), x = cx - (n * 6 - 1) * e / 2;
    for(; *s; s++, x += 6 * e) caractere(t, x, cy - 7 * e / 2, e, *s, rgb);
}
void clavierTexte(ClavierRect rect, void *ctx, int cx, int cy, int e, const char *u, unsigned int rgb) {
    Toile t = { rect, ctx };
    int s[64], n = 0;
    for(; *u && n < 63; u++) { int c = (unsigned char)*u; if(c >= 0xC0 && (u[1] & 0xC0) == 0x80) c = (c & 31) << 6 | (*++u & 63); s[n++] = c; }
    s[n] = 0; texte(&t, cx, cy, e, s, rgb);
}
static void case_(const Toile *t, int x, int y, int w, int h, int choisie, int active) {
    if(choisie) t->rect(t->ctx, x - 3, y - 3, w + 6, h + 6, 0xFFD83D);
    t->rect(t->ctx, x, y, w, h, choisie ? 0x6A6A78 : active ? 0x3C6FB0 : 0x45454F);
}

void clavierDessiner(int j, int w, int h, ClavierRect rect, void *ctx) {
    Clavier *k = &claviers[j & 1];
    Toile t = { rect, ctx };
    const int cw = w >= 1000 ? 76 : 61, ch = 44, aide = 40;
    int x0 = (w - cw * COLS) / 2, haut = ch * (LIGNES + 1) + aide + 12,
        y0 = h - 50 - haut, i, l;        /* au-dessus de la ligne de saisie de la discussion */
    if(!k->ouvert) return;
    rect(ctx, x0 - 8, y0 - 2, cw * COLS + 16, haut + 4, 0x9A9AA8);
    rect(ctx, x0 - 6, y0, cw * COLS + 12, haut, 0x1B1B22);
    y0 += 8;
    for(l = 0; l < LIGNES; l++) for(i = 0; i < COLS; i++) {
        int x = x0 + i * cw + 3, y = y0 + l * ch + 3, c = pages[k->page][l][i], seul[2] = { k->maj ? majuscule(c) : c, 0 };
        case_(&t, x, y, cw - 6, ch - 6, k->ligne == l && k->col == i, 0);
        texte(&t, x + (cw - 6) / 2, y + (ch - 6) / 2 + (seul[0] >= 0xC0 && seul[0] < 0xE0 ? 3 : 0), 3, seul, 0xFFFFFF);
    }
    for(i = 0; i < 6; i++) {
        static const int *noms[6] = { (const int *)L"Maj", (const int *)L"#+=", (const int *)L"Espace", (const int *)L"Tab", (const int *)L"Eff", (const int *)L"Entrée" };
        int x = x0 + speciales[i].col * cw + 3, y = y0 + LIGNES * ch + 3, large = speciales[i].large * cw - 6;
        case_(&t, x, y, large, ch - 6, k->ligne == LIGNES && k->col >= speciales[i].col && k->col < speciales[i].col + speciales[i].large,
              (i == MAJ && k->maj) || (i == PAGE && k->page));
        texte(&t, x + large / 2, y + (ch - 6) / 2, 2, i == PAGE && k->page ? (const int *)L"abc" : noms[i], 0xFFFFFF);
    }
    texte(&t, w / 2, y0 + (LIGNES + 1) * ch + 8, 2, (const int *)L"Carré effacer  Triangle espace  L2 maj", 0xC8C8D0);
    texte(&t, w / 2, y0 + (LIGNES + 1) * ch + 28, 2, (const int *)L"L1/R1 curseur  R2 valider  Rond fermer", 0xC8C8D0);
}

/* op : 0 fermer, 1 ouvrir, 2 lire. Renvoie nombre de frappes * 2 + ouvert ; out : code, -, caractère */
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Manette_nClavier(JNIEnv *e, jclass c, jint j, jint op, jint boutons, jintArray out) {
    ClavierFrappe f[CLAVIER_MAX];
    int n = 0;
    if(op < 2) clavierOuvrir(j, op);
    else n = clavierLire(j, boutons, f);
    if(n) (*e)->SetIntArrayRegion(e, out, 0, n * 3, (const jint *)f);
    return n * 2 + clavierOuvert(j);
}
