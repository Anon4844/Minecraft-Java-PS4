/* Traducteur GLSL -> code de la puce graphique de la PS4 (GCN, gfx7), assez petit pour tourner sur la console.
 * lecture.c : texte -> arbre ; calcul.c : arbre -> suite de calculs scalaires, fonctions et boucles déroulées ;
 * gcn.c : calculs -> code machine. Un seul fil à la fois. */
#ifndef PS4_GLSL_H
#define PS4_GLSL_H
#include <stdint.h>
enum { G_VOID, G_BOOL, G_INT, G_UINT, G_FLOAT, G_SAMPLER };
enum { GLSL_VS, GLSL_PS };
#define GLSL_MAXU 128
#define GLSL_MAXS 15
#define GLSL_MAXA 16
#define GLSL_NOM 64

typedef struct { char nom[GLSL_NOM]; int base, cols, rows, n; int pos; } GlslUniforme;  /* pos : mot dans les constantes, ou numéro de texture ; n : 0 si pas un tableau */
typedef struct { char nom[GLSL_NOM]; int pos, entier; } GlslAttribut;
typedef struct { uint32_t *code; int mots, vgpr, sgpr; } GlslCode;      /* code : malloc */
typedef struct {
    GlslUniforme u[GLSL_MAXU]; int nu, mots_u, ns;
    GlslAttribut a[GLSL_MAXA]; int na;
    GlslCode vs, ps;
    int nparam;                 /* valeurs passées d'un étage à l'autre, par 4 */
    uint32_t plat;              /* celles qui ne sont pas interpolées */
    int coord;                  /* le pixel shader lit gl_FragCoord : uniforme "gl_FragCoord" = hauteur et sens */
    int abandon;                /* il peut abandonner des pixels */
} GlslProgramme;
/* Table lue par les deux étages (adresse dans s[0:1]), en mots de 32 bits : */
#define GLSL_T_CONST 0                      /* V# des constantes */
#define GLSL_T_ATTR(i) (4 + 4 * (i))        /* V# d'un attribut */
#define GLSL_T_TEX(i) (68 + 12 * (i))       /* T# (8) puis S# (4) */
#define GLSL_T_MOTS 248

typedef struct { const char *nom; int pos; } GlslLien;     /* place imposée à un attribut */
/* 0 : bon. Sinon la raison est dans log. */
int glslVerifier(int etage, const char *src, char *log, int n);
int glslLier(const char *vs, const char *ps, const GlslLien *liens, int nliens, GlslProgramme *p, char *log, int n);
void glslLiberer(GlslProgramme *p);
#endif
