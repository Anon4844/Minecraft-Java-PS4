/* Dessin sur le GPU de la PS4 par sceGnm, sans aucun module Sony à fournir. */
#ifndef PS4_GFX_H
#define PS4_GFX_H
#include <stdint.h>

typedef struct { float x, y, z; uint8_t c[4]; float u, v, u2, v2; } GfxVertex;

/* primitives, numérotation du GPU */
enum { GFX_POINTS = 1, GFX_LINES, GFX_LINE_STRIP, GFX_TRIANGLES, GFX_TRIANGLE_FAN,
       GFX_TRIANGLE_STRIP, GFX_LINE_LOOP = 0x12, GFX_QUADS, GFX_QUAD_STRIP };

typedef struct {
    int tex[2];                 /* 0 = blanc */
    uint8_t linear[2], reduit[2], mip[2], clamp[2][2];
    uint8_t blend, src, dst, srca, dsta, eq;    /* facteurs et équation du GPU */
    uint8_t depth_test, depth_write, depth_func;    /* 0 jamais .. 3 <=, 7 toujours */
    uint8_t cull;               /* 1 faces avant, 2 arrière */
    uint8_t color_mask;         /* bits R V B A */
    float alpha_ref;            /* pixel abandonné si alpha <= alpha_ref ; -1 : jamais */
    float fog[4], fog_color[3]; /* voir ps.s ; {1,0,0,0} : pas de brouillard */
    float mix[4];               /* couleur mélangée et proportion */
    float offset_factor, offset_units;
    int vp[4];                  /* zone de dessin, origine en bas à gauche */
    int decoupe, sc[4];         /* rien n'est dessiné hors de sc, même origine */
} GfxState;

int gfxInit(int width, int height);
extern void (*gfxAvantJeu)(void);       /* appelé quand le jeu prend l'écran : l'écran de préparation s'arrête d'abord */
extern uint32_t *gfxFige;               /* sa dernière image, 1280x720 en BGRA : Mesa la montre en attendant celles du jeu */
void gfxDefaults(GfxState *s);
void gfxBegin(void);            /* début d'image, facultatif */
void gfxClear(const GfxState *s, const float rgba[4], float depth, int color, int zbuf);
int gfxDraw(const GfxState *s, int prim, const GfxVertex *v, int count, const float mvp[16]);
/* Réserve la place et renvoie où écrire count sommets, ou NULL. À faire suivre
 * de gfxDraw avec ce même pointeur. */
GfxVertex *gfxReserve(int count);
/* Sommets gardés d'une image à l'autre, à donner tels quels à gfxDraw. NULL : plus de place. */
GfxVertex *gfxFixedAlloc(int count);
void gfxFixedFree(GfxVertex *v);
int gfxEnd(void);
void gfxCeder(uint32_t *(*capturer)(int *w, int *h));   /* laisse l'écran à un autre pilote */

/* Dessin avec des shaders traduits par ps4/glsl. */
#include "../glsl/glsl.h"
typedef struct GfxProg GfxProg;
GfxProg *gfxProgCreate(const GlslProgramme *p);     /* NULL : plus de mémoire */
void gfxProgFree(GfxProg *g);
typedef struct { const void *adr; int pas, n, dfmt, nfmt, taille; } GfxAttr;    /* adr NULL : 0,0,0,1 ; dans la mémoire de gfxFixedAlloc */
typedef struct { int tex; uint8_t linear, clamp[2], reduit, mip; } GfxTexture;     /* reduit : lissée quand elle est rapetissée ; mip : niveaux réduits, 0 aucun, 1 le plus proche, 2 mélangés */
/* index NULL : sommets à la suite ; sinon numéros sur 16 bits, 32 si large = 1, 8 si large = 2 */
int gfxDrawProg(const GfxState *s, GfxProg *g, const GfxAttr *attr, const uint32_t *constantes, const GfxTexture *tex,
                int prim, int count, const void *index, int large);

int gfxTexCreate(int width, int height);
int gfxTexCreateN(int w, int h, int niveaux);    /* et ses versions réduites, chacune moitié de la précédente ; côtés puissances de deux, 64 au moins en largeur */
int gfxTexNiveaux(int tex);
uint32_t *gfxTexNiveau(int tex, int n, int *pitch);
uint32_t *gfxTexPixels(int tex, int *pitch);    /* RGBA, pas en pixels */
void gfxTexFree(int tex);
int gfxCopyToTex(int tex, int tx, int ty, int w, int h, int sx, int sy);
int gfxImages(void);            /* images montrées depuis le début */
/* Dernière image montrée ; ShadPS4 ne la recopie pas en mémoire. */
uint32_t *gfxCapture(int *w, int *h);
#endif
