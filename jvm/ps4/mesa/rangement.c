/* Textures mises de côté (Mesa). Des mods chargent d'avance des centaines de Mo d'images qu'on ne voit presque jamais (GIF entiers, animations) ;
 * la réserve se remplit et l'écran devient noir. Quand elle se remplit, une texture inutilisée depuis un moment est relue, compressée par un fil à part,
 * et sa place rendue. Dès que le jeu la lie de nouveau, elle est remise telle quelle : le jeu n'en sait rien.
 * Seules les images simples sont concernées : 2D, RGBA, un seul niveau, jamais cible de dessin. Tout est appelé par le fil qui tient le contexte. */
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "mesa.h"
#define NOMS 65536
#define UNITES 192
#define T2D 0xDE1
#define PETITE (256 * 1024)
enum { INCONNUE, SIMPLE, EN_COURS, RANGEE, JAMAIS };
typedef struct { void *z; uint32_t zn, vu, fmt; uint16_t w, h; uint8_t etat; } Tex;
static Tex *tex; static uint32_t image = 1, lie[UNITES]; static int unite;
static struct { volatile int etat; uint32_t t, vu; size_t n; uLongf zn; void *brut, *z; } lot;       /* 0 libre, 1 à compresser, 2 fait */
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t reveil = PTHREAD_COND_INITIALIZER;
static int rangees, remises; static size_t gagne, garde;
int ps4_images_mo(int *sur) __attribute__((weak));

/* les vraies fonctions */
#define F(r, n, a) static r (*v_##n) a;
F(void, glBindTexture, (int, unsigned)) F(void, glActiveTexture, (int)) F(void, glTexImage2D, (int, int, int, int, int, int, int, int, const void *)) F(void, glDeleteTextures, (int, const unsigned *))
F(void, glBindTextureUnit, (unsigned, unsigned)) F(void, glBindTextures, (unsigned, int, const unsigned *)) F(void, glGenerateMipmap, (int)) F(void, glGenerateTextureMipmap, (unsigned))
F(void, glTexStorage2D, (int, int, int, int, int)) F(void, glTextureStorage2D, (unsigned, int, int, int, int)) F(void, glFramebufferTexture2D, (int, int, int, unsigned, int)) F(void, glFramebufferTexture, (int, int, unsigned, int))
F(void, glNamedFramebufferTexture, (unsigned, int, unsigned, int)) F(void, glBindImageTexture, (unsigned, unsigned, int, unsigned char, int, int, int)) F(void, glTextureView, (unsigned, int, unsigned, int, unsigned, unsigned, unsigned, unsigned))
F(void, glTextureSubImage2D, (unsigned, int, int, int, int, int, int, int, const void *)) F(void, glGetTextureImage, (unsigned, int, int, int, int, void *)) F(void, glGetTextureLevelParameteriv, (unsigned, int, int, int *))
F(void, glCopyImageSubData, (unsigned, int, int, int, int, int, unsigned, int, int, int, int, int, int, int, int)) F(void, glClearTexImage, (unsigned, int, int, int, const void *)) F(void, glCompressedTexImage2D, (int, int, int, int, int, int, int, const void *))
F(void, glCopyTexImage2D, (int, int, int, int, int, int, int, int)) F(uint64_t, glGetTextureHandleARB, (unsigned)) F(uint64_t, glGetTextureSamplerHandleARB, (unsigned, unsigned))
F(void, glCopyTextureSubImage2D, (unsigned, int, int, int, int, int, int, int))
static void (*v_geti)(int, int *), (*v_store)(int, int), (*v_bb)(int, unsigned), (*v_lire)(int, int, int, int, void *);

static Tex *de(unsigned t) { return tex && t && t < NOMS ? &tex[t] : NULL; }
static void oublier(Tex *x) { if(x->z) { garde -= x->zn; rangees--; free(x->z); } x->z = NULL; x->etat = INCONNUE; }
/* nos lectures et écritures ne doivent rien au réglage du jeu, et le lui rendent */
static const short modes[2][4] = { { 0x0CF5, 0x0CF2, 0x0CF3, 0x0CF4 }, { 0x0D05, 0x0D02, 0x0D03, 0x0D04 } };
static void reglerPixels(int lire, int *s) { int i; for(i = 0; i < 4; i++) { v_geti(modes[lire][i], &s[i]); v_store(modes[lire][i], i ? 0 : 4); } v_geti(lire ? 0x88ED : 0x88EF, &s[4]); if(s[4]) v_bb(lire ? 0x88EB : 0x88EC, 0); }
static void rendrePixels(int lire, const int *s) { int i; for(i = 0; i < 4; i++) v_store(modes[lire][i], s[i]); if(s[4]) v_bb(lire ? 0x88EB : 0x88EC, s[4]); }
/* t est liée à l'unité active */
static void remettre(unsigned t, Tex *x) {
    uLongf n = (uLongf)x->w * x->h * 4; void *p = malloc(n); int s[5];
    (void)t;
    if(p != NULL && uncompress(p, &n, x->z, x->zn) == Z_OK) { reglerPixels(0, s); v_glTexImage2D(T2D, 0, x->fmt, x->w, x->h, 0, 0x1908, 0x1401, p); rendrePixels(0, s); }
    else printf("mesa: texture rangee perdue\n");
    free(p); oublier(x); x->etat = SIMPLE; remises++;
}
/* une texture citée par son nom : la remettre d'abord ; jamais : ne plus y toucher ensuite */
static void citer(unsigned t, int jamais) {
    Tex *x = de(t);
    if(x == NULL) return;
    x->vu = image;
    if(x->etat == RANGEE) { int b = 0; v_geti(0x8069, &b); v_glBindTexture(T2D, t); remettre(t, x); v_glBindTexture(T2D, b); }
    if(x->etat == EN_COURS) x->etat = SIMPLE;
    if(jamais) x->etat = JAMAIS;
}
static unsigned liee(int cible) { return cible == T2D && unite < UNITES ? lie[unite] : 0; }

static void r_glActiveTexture(int u) { unite = u - 0x84C0; if((unsigned)unite >= UNITES) unite = UNITES - 1; v_glActiveTexture(u); }
static void r_glBindTexture(int cible, unsigned t) {
    v_glBindTexture(cible, t);
    if(cible != T2D) return;
    lie[unite] = t;
    { Tex *x = de(t); if(x) { x->vu = image; if(x->etat == RANGEE) remettre(t, x); else if(x->etat == EN_COURS) x->etat = SIMPLE; } }
}
static void r_glBindTextureUnit(unsigned u, unsigned t) { citer(t, 0); if(u < UNITES) lie[u] = t; v_glBindTextureUnit(u, t); }       /* une texture d'une autre sorte n'est jamais rangée : la noter ici est sans effet */
static void r_glBindTextures(unsigned a, int n, const unsigned *t) { int i; for(i = 0; i < n; i++) { unsigned q = t ? t[i] : 0; citer(q, 0); if(a + i < UNITES) lie[a + i] = q; } v_glBindTextures(a, n, t); }
static void r_glTexImage2D(int cible, int niv, int fmt, int w, int h, int bord, int f, int ty, const void *p) {
    Tex *x = de(liee(cible));
    if(x != NULL) {
        if(niv != 0 || (fmt != 0x8058 && fmt != 0x1908)) x->etat = x->etat == INCONNUE || x->etat == SIMPLE || x->etat == EN_COURS ? JAMAIS : x->etat;
        else if(x->etat != JAMAIS) { oublier(x); x->fmt = fmt; x->vu = image; if(w > 0 && h > 0 && w < 65536 && h < 65536 && (int64_t)w * h * 4 >= PETITE) { x->w = w; x->h = h; x->etat = SIMPLE; } }
    }
    v_glTexImage2D(cible, niv, fmt, w, h, bord, f, ty, p);
}
static void r_glDeleteTextures(int n, const unsigned *t) {
    int i, u;
    for(i = 0; i < n && t; i++) { Tex *x = de(t[i]); if(x) { oublier(x); x->vu = image; } if(t[i]) for(u = 0; u < UNITES; u++) if(lie[u] == t[i]) lie[u] = 0; }
    v_glDeleteTextures(n, t);
}
#define LIEE_JAMAIS(n, p, a) static void r_##n p { citer(liee(c), 1); v_##n a; }
#define CITEE(n, p, a, j) static void r_##n p { citer(t, j); v_##n a; }
LIEE_JAMAIS(glGenerateMipmap, (int c), (c))
LIEE_JAMAIS(glTexStorage2D, (int c, int n, int f, int w, int h), (c, n, f, w, h))
LIEE_JAMAIS(glCompressedTexImage2D, (int c, int n, int f, int w, int h, int b, int l, const void *p), (c, n, f, w, h, b, l, p))
LIEE_JAMAIS(glCopyTexImage2D, (int c, int n, int f, int x, int y, int w, int h, int b), (c, n, f, x, y, w, h, b))
CITEE(glGenerateTextureMipmap, (unsigned t), (t), 1)
CITEE(glTextureStorage2D, (unsigned t, int n, int f, int w, int h), (t, n, f, w, h), 1)
CITEE(glFramebufferTexture2D, (int a, int b, int c, unsigned t, int n), (a, b, c, t, n), 1)
CITEE(glFramebufferTexture, (int a, int b, unsigned t, int n), (a, b, t, n), 1)
CITEE(glNamedFramebufferTexture, (unsigned f, int b, unsigned t, int n), (f, b, t, n), 1)
CITEE(glBindImageTexture, (unsigned u, unsigned t, int n, unsigned char l, int c, int a, int f), (u, t, n, l, c, a, f), 1)
CITEE(glTextureView, (unsigned q, int c, unsigned t, int f, unsigned a, unsigned b, unsigned d, unsigned e), (q, c, t, f, a, b, d, e), 1)
CITEE(glTextureSubImage2D, (unsigned t, int n, int x, int y, int w, int h, int f, int y2, const void *p), (t, n, x, y, w, h, f, y2, p), 0)
CITEE(glGetTextureImage, (unsigned t, int n, int f, int y, int l, void *p), (t, n, f, y, l, p), 0)
CITEE(glGetTextureLevelParameteriv, (unsigned t, int n, int q, int *p), (t, n, q, p), 0)
CITEE(glClearTexImage, (unsigned t, int n, int f, int y, const void *p), (t, n, f, y, p), 0)
CITEE(glCopyTextureSubImage2D, (unsigned t, int n, int a, int b, int x, int y, int w, int h), (t, n, a, b, x, y, w, h), 0)
static uint64_t r_glGetTextureHandleARB(unsigned t) { citer(t, 1); return v_glGetTextureHandleARB(t); }
static uint64_t r_glGetTextureSamplerHandleARB(unsigned t, unsigned s) { citer(t, 1); return v_glGetTextureSamplerHandleARB(t, s); }
static void r_glCopyImageSubData(unsigned a, int ca, int na, int xa, int ya, int za, unsigned b, int cb, int nb, int xb, int yb, int zb, int w, int h, int d) { citer(a, 0); citer(b, 0); v_glCopyImageSubData(a, ca, na, xa, ya, za, b, cb, nb, xb, yb, zb, w, h, d); }

#define R(n) { #n, (void *)r_##n, (void **)&v_##n }
static const struct { const char *nom; void *nous; void **vraie; } prises[] = { R(glBindTexture), R(glActiveTexture), R(glTexImage2D), R(glDeleteTextures), R(glBindTextureUnit), R(glBindTextures), R(glGenerateMipmap), R(glGenerateTextureMipmap), R(glTexStorage2D),
    R(glTextureStorage2D), R(glFramebufferTexture2D), R(glFramebufferTexture), R(glNamedFramebufferTexture), R(glBindImageTexture), R(glTextureView), R(glTextureSubImage2D), R(glGetTextureImage), R(glGetTextureLevelParameteriv), R(glCopyImageSubData),
    R(glClearTexImage), R(glCompressedTexImage2D), R(glCopyTexImage2D), R(glGetTextureHandleARB), R(glGetTextureSamplerHandleARB), R(glCopyTextureSubImage2D) };
#define NPRISES (int)(sizeof(prises) / sizeof(*prises))

static void *compresseur(void *rien) {
    for(;;) {
        pthread_mutex_lock(&verrou);
        while(lot.etat != 1) pthread_cond_wait(&reveil, &verrou);
        pthread_mutex_unlock(&verrou);
        lot.zn = compressBound(lot.n);
        if((lot.z = malloc(lot.zn)) != NULL && compress2(lot.z, &lot.zn, lot.brut, lot.n, 1) != Z_OK) { free(lot.z); lot.z = NULL; }
        if(lot.z != NULL) { void *p = realloc(lot.z, lot.zn); if(p) lot.z = p; }
        free(lot.brut); lot.brut = NULL;
        __sync_synchronize(); lot.etat = 2;
    }
    return NULL;
}
/* La fonction à donner au jeu : la nôtre quand elle doit savoir ce que deviennent les textures. */
void *rangementFonction(const char *nom) {
    int i;
    void *vraie = mesaFonction(nom);
    static int pret;
    if(!pret) {
        pthread_t f; const char *e = getenv("PS4_RANGEMENT");
        pret = 1;
        if((e && *e == '0') || !ps4_images_mo || (tex = calloc(NOMS, sizeof(*tex))) == NULL) { pret = -1; return vraie; }
        for(i = 0; i < NPRISES; i++) *prises[i].vraie = mesaFonction(prises[i].nom);
        v_geti = mesaFonction("glGetIntegerv"); v_store = mesaFonction("glPixelStorei"); v_bb = mesaFonction("glBindBuffer"); v_lire = mesaFonction("glGetTexImage");
        if(!v_glTexImage2D || !v_lire || pthread_create(&f, NULL, compresseur, NULL) != 0) { free(tex); tex = NULL; pret = -1; return vraie; }
        pthread_detach(f);
    }
    if(pret < 0 || vraie == NULL) return vraie;
    for(i = 0; i < NPRISES; i++) if(strcmp(nom, prises[i].nom) == 0) return *prises[i].vraie ? prises[i].nous : vraie;
    return vraie;
}
/* Une fois par image. attente : nombre d'images sans servir avant d'être rangée. */
void rangementImage(void) {
    #ifndef ATTENTE
#define ATTENTE 600
#endif
    static uint32_t prochaine; static int dit; int sur = 0, mo, i, u;
    if(tex == NULL) return;
    image++;
    if(lot.etat == 2) {
        Tex *x = de(lot.t);
        if(x->etat == EN_COURS && x->vu == lot.vu && lot.z != NULL && lot.zn < lot.n / 5 * 3) {
            int la = 0; v_geti(0x8069, &la); v_glBindTexture(T2D, lot.t); { int s[5]; reglerPixels(0, s); v_glTexImage2D(T2D, 0, x->fmt, 1, 1, 0, 0x1908, 0x1401, NULL); rendrePixels(0, s); } v_glBindTexture(T2D, la);
            x->z = lot.z; x->zn = lot.zn; x->etat = RANGEE; lot.z = NULL; rangees++; garde += x->zn; gagne += lot.n;
        } else { if(x->etat == EN_COURS) x->etat = lot.z != NULL && lot.zn >= lot.n / 5 * 3 ? JAMAIS : SIMPLE; free(lot.z); lot.z = NULL; }
        lot.etat = 0;
        if(rangees >= dit + 32 || (dit == 0 && rangees > 0)) { dit = rangees; printf("mesa: %d textures inutilisees rangees, %d Mo liberes en tout, %d Mo gardes, %d remises\n", rangees, (int)(gagne >> 20), (int)(garde >> 20), remises); }
    }
    if(lot.etat != 0 || image < prochaine) return;
    prochaine = image + 4;
    mo = ps4_images_mo(&sur);
    if(sur <= 0 || mo * 100 < sur * 50) { prochaine = image + 60; return; }
    {
        Tex *m = NULL; uint32_t mt = 0; int garde_u = unite, s[5], b;
        for(i = 1; i < NOMS; i++) { Tex *x = &tex[i]; if(x->etat == SIMPLE && image - x->vu > ATTENTE && (m == NULL || x->w * x->h > m->w * m->h)) { for(u = 0; u < UNITES && lie[u] != (uint32_t)i; u++) ; if(u == UNITES) { m = x; mt = i; } else x->vu = image; } }
        if(m == NULL) { prochaine = image + 120; return; }
        /* le jeu a pu la lier sans passer par nous (glPopAttrib) : on demande à chaque unité */
        for(u = 0; u < 16; u++) { v_glActiveTexture(0x84C0 + u); v_geti(0x8069, &b); if((uint32_t)b == mt) break; }
        v_glActiveTexture(0x84C0 + garde_u);
        if(u < 16) { m->vu = image; return; }
        lot.n = (size_t)m->w * m->h * 4;
        if((lot.brut = malloc(lot.n)) == NULL) { prochaine = image + 600; return; }
        v_geti(0x8069, &b); v_glBindTexture(T2D, mt); reglerPixels(1, s); v_lire(T2D, 0, 0x1908, 0x1401, lot.brut); rendrePixels(1, s); v_glBindTexture(T2D, b);
        m->etat = EN_COURS; lot.t = mt; lot.vu = m->vu;
        pthread_mutex_lock(&verrou); lot.etat = 1; pthread_cond_signal(&reveil); pthread_mutex_unlock(&verrou);
    }
}
