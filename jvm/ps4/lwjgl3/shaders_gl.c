/* OpenGL 3.2 pour Minecraft 1.17 et suivants : shaders, tableaux de sommets, dessin par numéros.
 * Avant la 1.17 le jeu se passe de shaders : leur compilation y échoue proprement, comme toujours (gl_trois = 0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../gfx/gfx.h"
#include "lwjgl3.h"
#include "duo.h"

/* ---- objets ---- */
#define NOBJ 4096
typedef struct {
    char genre;                         /* 1 shader, 2 programme */
    int type, bon, vs, ps, nliens;
    char *src, *log;
    GlslLien liens[GLSL_MAXA]; char noms[GLSL_MAXA][GLSL_NOM];
    GlslProgramme p; GfxProg *g;
    uint32_t *u; int unite[GLSL_MAXS];
} Objet;
static Objet *obj[NOBJ];
DUO
static int prog;                        /* programme en cours */
DUO_FIN
int gl3Programme(void) { return prog; }
static Objet *lire(int n, int genre) { return n > 0 && n < NOBJ && obj[n] && obj[n]->genre == genre ? obj[n] : NULL; }
static int nouveau(int genre) {
    int i;
    for(i = 1; i < NOBJ && obj[i]; i++) ;
    if(i == NOBJ || (obj[i] = calloc(1, sizeof(Objet))) == NULL) { glUnsupported("trop de shaders"); return 0; }
    obj[i]->genre = genre;
    return i;
}
static void vider(Objet *o) { gfxProgFree(o->g); o->g = NULL; glslLiberer(&o->p); free(o->u); o->u = NULL; o->bon = 0; }

L3(int, glCreateShader)(int type) { int n = nouveau(1); if(n) obj[n]->type = type; return n; }
L3(int, glCreateProgram)(void) { return nouveau(2); }
L3(void, glDeleteShader)(int n) { Objet *o = lire(n, 1); if(o) { free(o->src); free(o->log); free(o); obj[n] = NULL; } }
L3(void, glDeleteProgram)(int n) { Objet *o = lire(n, 2); if(o) { vider(o); free(o->log); free(o); obj[n] = NULL; if(prog == n) prog = 0; } }
L3(uint8_t, glIsShader)(int n) { return lire(n, 1) != NULL; }
L3(uint8_t, glIsProgram)(int n) { return lire(n, 2) != NULL; }
L3(void, glShaderSource)(int n, int nb, int64_t textes, int64_t tailles) {
    Objet *o = lire(n, 1);
    const char *const *t = (const char *const *)textes; const int *l = (const int *)tailles;
    size_t tot = 1; int i;
    if(o == NULL) return;
#define LONG(i) (l && l[i] >= 0 ? (size_t)l[i] : strlen(t[i]))
    for(i = 0; i < nb; i++) tot += LONG(i);
    free(o->src);
    if((o->src = malloc(tot)) == NULL) return;
    for(tot = 0, i = 0; i < nb; i++) { memcpy(o->src + tot, t[i], LONG(i)); tot += LONG(i); }
    o->src[tot] = 0;
}
/* Shader que le traducteur ne sait pas faire : noté pour pouvoir passer à un autre pilote. */
int gl_refus;       /* si le jeu s'arrête pour cela, il repart avec Mesa (secoursMesa, commandes.c) */
static void refus(const char *quoi, const char *log) {
    gl_refus = 1;
    FILE *f = fopen("/data/mcps4/shaders_refuses.txt", "a");
    printf("gl: %s non traduit : %.300s\n", quoi, log);
    if(f) { fprintf(f, "%s : %s\n", quoi, log); fclose(f); }
}
#define TLOG 1024
/* Shader juste, mais trop gros pour le traducteur (celui de la transparence « Fabuleuse », que le jeu compile toujours depuis
 * 1.21.2 sans forcément s'en servir) : à la place, l'image principale telle quelle. 0 si c'est fait. */
static int mot(const char *s, const char *debut, char *nom) {
    const char *p = strstr(s, debut);
    return p != NULL && sscanf(p + strlen(debut), " %63[A-Za-z0-9_]", nom) == 1;
}
static int simplifier(Objet *o) {
    char im[64], pos[64], sort[64], *p, *n;
    size_t t;
    if(o->type != 0x8B30 || strstr(o->log, "trop complexe") == NULL || (p = strstr(o->src, "void main(")) == NULL) return -1;
    if(!mot(o->src, "uniform sampler2D ", im) || !mot(o->src, "in vec2 ", pos) || !mot(o->src, "out vec4 ", sort)) return -1;
    t = strlen(o->src) + 300;
    if((n = malloc(t)) == NULL) return -1;
    snprintf(n, t, "%.*svoid main() { %s = texture(%s, %s); }\n", (int)(p - o->src), o->src, sort, im, pos);
    if(glslVerifier(GLSL_PS, n, o->log, TLOG) != 0) { free(n); return -1; }
    free(o->src); o->src = n;
    printf("gl: shader trop gros remplace par l'image de %s\n", im);
    return 0;
}
L3(void, glCompileShader)(int n) {
    Objet *o = lire(n, 1);
    if(o == NULL || !gl_trois) return;
    if(o->log == NULL && (o->log = malloc(TLOG)) == NULL) return;
    o->bon = o->src && (o->type == 0x8B31 || o->type == 0x8B30) && glslVerifier(o->type == 0x8B31 ? GLSL_VS : GLSL_PS, o->src, o->log, TLOG) == 0;
    { static int essai = -1; if(essai < 0) essai = access("/data/mcps4/refuser_shaders", 0) == 0; if(essai) { o->bon = 0; strcpy(o->log, "refus d'essai"); } }
    if(!o->bon && o->src && simplifier(o) == 0) o->bon = 1;
    if(!o->bon) refus("shader", o->log);
}
L3(void, glAttachShader)(int n, int s) { Objet *o = lire(n, 2), *h = lire(s, 1); if(o && h) { if(h->type == 0x8B31) o->vs = s; else o->ps = s; } }
L3(void, glDetachShader)(int n, int s) { Objet *o = lire(n, 2); if(o) { if(o->vs == s) o->vs = 0; if(o->ps == s) o->ps = 0; } }
L3(void, glBindAttribLocation)(int n, int pos, int64_t nom) {
    Objet *o = lire(n, 2); int i;
    if(o == NULL || pos < 0 || pos >= GLSL_MAXA || strlen((char *)nom) >= GLSL_NOM) return;
    for(i = 0; i < o->nliens && strcmp(o->noms[i], (char *)nom); i++) ;
    if(i == GLSL_MAXA) return;
    if(i == o->nliens) o->nliens++;
    strcpy(o->noms[i], (char *)nom); o->liens[i].nom = o->noms[i]; o->liens[i].pos = pos;
}
L3(void, glBindFragDataLocation)(int n, int pos, int64_t nom) { }
L3(void, glLinkProgram)(int n) {
    Objet *o = lire(n, 2), *v, *f;
    if(o == NULL || !gl_trois) return;
    vider(o); v = lire(o->vs, 1); f = lire(o->ps, 1);
    if(o->log == NULL && (o->log = malloc(TLOG)) == NULL) return;
    strcpy(o->log, "vertex ou fragment shader absent");
    if(v == NULL || f == NULL || !v->src || !f->src) return;
    if(glslLier(v->src, f->src, o->liens, o->nliens, &o->p, o->log, TLOG) != 0) { refus("programme", o->log); return; }
    memset(o->unite, 0, sizeof(o->unite));
    o->u = calloc(o->p.mots_u + 4, 4);
    if(o->u == NULL || (o->g = gfxProgCreate(&o->p)) == NULL) { strcpy(o->log, "memoire pleine"); return; }
    free(o->p.vs.code); free(o->p.ps.code); o->p.vs.code = o->p.ps.code = NULL;      /* déjà copiés */
    o->bon = 1;
}
L3(void, glValidateProgram)(int n) { }
L3(void, glUseProgram)(int n) { prog = lire(n, 2) ? n : 0; }
static int longueur(const Objet *o) { return o && o->log && o->log[0] ? (int)strlen(o->log) + 1 : 0; }
L3(void, glGetShaderiv)(int n, int q, int64_t out) {
    Objet *o = lire(n, 1);
    *(int *)out = o == NULL ? 0 : q == 0x8B81 ? o->bon : q == 0x8B84 ? longueur(o) : q == 0x8B4F ? o->type : q == 0x8B88 ? (o->src ? (int)strlen(o->src) + 1 : 0) : 0;
}
L3(void, glGetProgramiv)(int n, int q, int64_t out) {
    Objet *o = lire(n, 2);
    *(int *)out = o == NULL ? 0 : q == 0x8B82 || q == 0x8B83 ? o->bon : q == 0x8B84 ? longueur(o) : q == 0x8B86 ? o->p.nu : q == 0x8B89 ? o->p.na : q == 0x8B85 ? (o->vs != 0) + (o->ps != 0) : q == 0x8B87 || q == 0x8B8A ? GLSL_NOM : 0;
}
static void journal(const Objet *o, int max, int64_t n, int64_t texte) {
    int l = o && o->log ? (int)strlen(o->log) : 0;
    if(l > max - 1) l = max - 1;
    if(l < 0) l = 0;
    if(max > 0 && texte) { if(l) memcpy((char *)texte, o->log, l); ((char *)texte)[l] = 0; }
    if(n) *(int *)n = l;
}
L3(void, glGetShaderInfoLog)(int s, int max, int64_t n, int64_t texte) { journal(lire(s, 1), max, n, texte); }
L3(void, glGetProgramInfoLog)(int s, int max, int64_t n, int64_t texte) { journal(lire(s, 2), max, n, texte); }

/* ---- uniformes : place = numéro << 8 | rang dans le tableau ---- */
L3(int, glGetUniformLocation)(int n, int64_t nom) {
    Objet *o = lire(n, 2); const char *s = (const char *)nom, *c = strchr(s, '['); size_t l = c ? (size_t)(c - s) : strlen(s); int i, r = c ? atoi(c + 1) : 0;
    if(o == NULL || !o->bon || !strcmp(s, "gl_FragCoord")) return -1;
    for(i = 0; i < o->p.nu; i++) if(!strncmp(o->p.u[i].nom, s, l) && o->p.u[i].nom[l] == 0) return r < (o->p.u[i].n ? o->p.u[i].n : 1) ? i << 8 | r : -1;
    return -1;
}
L3(int, glGetAttribLocation)(int n, int64_t nom) {
    Objet *o = lire(n, 2); int i;
    if(o && o->bon) for(i = 0; i < o->p.na; i++) if(!strcmp(o->p.a[i].nom, (char *)nom)) return o->p.a[i].pos;
    return -1;
}
static int typeGL(int base, int cols, int rows) {
    if(base == G_SAMPLER) return 0x8B5E;
    if(cols > 1) return cols == rows ? 0x8B5A + cols - 2 : 0x8B65;
    if(rows == 1) return base == G_FLOAT ? 0x1406 : base == G_INT ? 0x1404 : base == G_UINT ? 0x1405 : 0x8B56;
    return (base == G_FLOAT ? 0x8B50 : base == G_INT ? 0x8B53 : base == G_UINT ? 0x8DC6 : 0x8B57) + rows - 2;
}
static void decrire(const char *nom, int t, int nb, int max, int64_t l, int64_t taille, int64_t type, int64_t sortie) {
    if(taille) *(int *)taille = nb;
    if(type) *(int *)type = t;
    if(max > 0 && sortie) { snprintf((char *)sortie, max, "%s", nom); if(l) *(int *)l = (int)strlen((char *)sortie); }
}
L3(void, glGetActiveUniform)(int n, int i, int max, int64_t l, int64_t taille, int64_t type, int64_t nom) {
    Objet *o = lire(n, 2);
    if(o && i >= 0 && i < o->p.nu) { GlslUniforme *u = &o->p.u[i]; decrire(u->nom, typeGL(u->base, u->cols, u->rows), u->n ? u->n : 1, max, l, taille, type, nom); }
}
L3(void, glGetActiveAttrib)(int n, int i, int max, int64_t l, int64_t taille, int64_t type, int64_t nom) {
    Objet *o = lire(n, 2);
    if(o && i >= 0 && i < o->p.na) decrire(o->p.a[i].nom, o->p.a[i].entier ? 0x8B55 : 0x8B52, 1, max, l, taille, type, nom);
}
/* entier : les valeurs données sont des entiers ; t : matrice par lignes */
static void poser(int place, int nb, int cols, int rows, const void *v, int entier, int t) {
    Objet *o = lire(prog, 2);
    const uint32_t *s = v;
    GlslUniforme *u;
    int i, c, l, r, n;
    if(o == NULL || !o->bon || place < 0 || (place >> 8) >= o->p.nu) return;
    u = &o->p.u[place >> 8]; r = place & 255; n = u->cols * u->rows;
    if(u->base == G_SAMPLER) { for(i = 0; i < nb && r + i < (u->n ? u->n : 1); i++) if(entier) o->unite[u->pos + r + i] = s[i]; return; }
    if(cols != u->cols || rows != u->rows) { glUnsupported("glUniform : taille differente du shader"); return; }
    for(i = 0; i < nb && r + i < (u->n ? u->n : 1); i++, s += n) for(c = 0; c < cols; c++) for(l = 0; l < rows; l++) {
        uint32_t x = s[t ? l * cols + c : c * rows + l]; float f;
        if(entier && u->base == G_FLOAT) { f = (float)(int)x; memcpy(&x, &f, 4); }
        else if(!entier && u->base != G_FLOAT) { memcpy(&f, &x, 4); x = u->base == G_BOOL ? f != 0 : (uint32_t)(int)f; }
        o->u[u->pos + (r + i) * n + c * rows + l] = x;
    }
}
L3(void, glUniform1fv)(int p, int nb, int64_t v) { poser(p, nb, 1, 1, (void *)v, 0, 0); }
L3(void, glUniform2fv)(int p, int nb, int64_t v) { poser(p, nb, 1, 2, (void *)v, 0, 0); }
L3(void, glUniform3fv)(int p, int nb, int64_t v) { poser(p, nb, 1, 3, (void *)v, 0, 0); }
L3(void, glUniform4fv)(int p, int nb, int64_t v) { poser(p, nb, 1, 4, (void *)v, 0, 0); }
L3(void, glUniform1iv)(int p, int nb, int64_t v) { poser(p, nb, 1, 1, (void *)v, 1, 0); }
L3(void, glUniform2iv)(int p, int nb, int64_t v) { poser(p, nb, 1, 2, (void *)v, 1, 0); }
L3(void, glUniform3iv)(int p, int nb, int64_t v) { poser(p, nb, 1, 3, (void *)v, 1, 0); }
L3(void, glUniform4iv)(int p, int nb, int64_t v) { poser(p, nb, 1, 4, (void *)v, 1, 0); }
L3(void, glUniform1i)(int p, int a) { poser(p, 1, 1, 1, &a, 1, 0); }
L3(void, glUniform2i)(int p, int a, int b) { int v[] = { a, b }; poser(p, 1, 1, 2, v, 1, 0); }
L3(void, glUniform3i)(int p, int a, int b, int c) { int v[] = { a, b, c }; poser(p, 1, 1, 3, v, 1, 0); }
L3(void, glUniform4i)(int p, int a, int b, int c, int d) { int v[] = { a, b, c, d }; poser(p, 1, 1, 4, v, 1, 0); }
L3(void, glUniform1f)(int p, float a) { poser(p, 1, 1, 1, &a, 0, 0); }
L3(void, glUniform2f)(int p, float a, float b) { float v[] = { a, b }; poser(p, 1, 1, 2, v, 0, 0); }
L3(void, glUniform3f)(int p, float a, float b, float c) { float v[] = { a, b, c }; poser(p, 1, 1, 3, v, 0, 0); }
L3(void, glUniform4f)(int p, float a, float b, float c, float d) { float v[] = { a, b, c, d }; poser(p, 1, 1, 4, v, 0, 0); }
L3(void, glUniformMatrix2fv)(int p, int nb, uint8_t t, int64_t v) { poser(p, nb, 2, 2, (void *)v, 0, t); }
L3(void, glUniformMatrix3fv)(int p, int nb, uint8_t t, int64_t v) { poser(p, nb, 3, 3, (void *)v, 0, t); }
L3(void, glUniformMatrix4fv)(int p, int nb, uint8_t t, int64_t v) { poser(p, nb, 4, 4, (void *)v, 0, t); }

/* ---- tableaux de sommets ---- */
typedef struct { char mis, norme, entier; int n, type, pas, tampon; int64_t ou; } Attr;
typedef struct { Attr a[GLSL_MAXA]; int index; } Vao;
#define NVAO (1 << 17)
static Vao *vaos[NVAO];
static int premier = 1;
DUO
static Vao vao0;
static int vao;
DUO_FIN
int gl3Vao(void) { return vao; }
static Vao *courant(void) { return vao ? vaos[vao] : &vao0; }
L3(void, glGenVertexArrays)(int n, int64_t out) {
    int *o = (int *)out, i;
    for(i = premier; i < NVAO && n > 0; i++) if(vaos[i] == NULL) { if((vaos[i] = calloc(1, sizeof(Vao))) == NULL) break; *o++ = i; n--; premier = i + 1; }
    while(n-- > 0) { glUnsupported("trop de tableaux de sommets"); *o++ = 0; }
}
L3(void, glBindVertexArray)(int n) {
    if(n < 0 || n >= NVAO || (n && vaos[n] == NULL)) n = 0;
    courant()->index = glTamponLie(1);          /* le tampon de numéros appartient au tableau */
    vao = n; glLierIndex(courant()->index);
}
L3(void, glDeleteVertexArrays)(int n, int64_t in) {
    const int *v = (const int *)in;
    for(; n > 0; n--, v++) if(*v > 0 && *v < NVAO && vaos[*v]) {
        if(*v == vao) l3_glBindVertexArray(0);
        free(vaos[*v]); vaos[*v] = NULL; if(*v < premier) premier = *v;
    }
}
L3(uint8_t, glIsVertexArray)(int n) { return n > 0 && n < NVAO && vaos[n]; }
static void attribut(int i, int n, int type, int norme, int entier, int pas, int64_t p) {
    if(i >= 0 && i < GLSL_MAXA) { Attr *a = &courant()->a[i]; a->n = n; a->type = type; a->norme = norme; a->entier = entier; a->pas = pas; a->ou = p; a->tampon = glTamponLie(0); }
}
L3(void, glVertexAttribPointer)(int i, int n, int type, uint8_t norme, int pas, int64_t p) { attribut(i, n, type, norme, 0, pas, p); }
L3(void, glVertexAttribIPointer)(int i, int n, int type, int pas, int64_t p) { attribut(i, n, type, 0, 1, pas, p); }
L3(void, glEnableVertexAttribArray)(int i) { if(i >= 0 && i < GLSL_MAXA) courant()->a[i].mis = 1; }
L3(void, glDisableVertexAttribArray)(int i) { if(i >= 0 && i < GLSL_MAXA) courant()->a[i].mis = 0; }

/* format de la puce pour n valeurs d'un type */
static int format(const Attr *a, int *dfmt, int *nfmt) {
    static const uint8_t F8[] = { 1, 3, 10, 10 }, F16[] = { 2, 5, 12, 12 }, F32[] = { 4, 11, 13, 14 };
    int n = a->n - 1, signe;
    if(n < 0 || n > 3) return 0;
    switch(a->type) {
        case 0x1406: *dfmt = F32[n]; *nfmt = 7; return 4 * a->n;
        case 0x1400: case 0x1401: signe = a->type == 0x1400; *dfmt = F8[n]; *nfmt = (a->entier ? 4 : a->norme ? 0 : 2) + signe; return a->n;
        case 0x1402: case 0x1403: signe = a->type == 0x1402; *dfmt = F16[n]; *nfmt = (a->entier ? 4 : a->norme ? 0 : 2) + signe; return 2 * a->n;
        case 0x1404: case 0x1405: *dfmt = F32[n]; *nfmt = a->type == 0x1404 ? 5 : 4; if(!a->entier) glUnsupported("entiers de 32 bits convertis"); return 4 * a->n;
    }
    return 0;
}
static void dessiner(int mode, int count, int first, int type, const uint8_t *index) {
    static const uint8_t prims[] = { GFX_POINTS, GFX_LINES, GFX_LINE_LOOP, GFX_LINE_STRIP, GFX_TRIANGLES, GFX_TRIANGLE_STRIP, GFX_TRIANGLE_FAN };
    Objet *o = lire(prog, 2);
    Vao *v = courant();
    GfxAttr at[GLSL_MAXA];
    GfxTexture tex[GLSL_MAXS];
    GfxState s;
    int i, d, n;
    if(o == NULL || !o->bon || gl_muet || count <= 0 || mode < 0 || mode > 6 || !glEtat(&s)) return;
    for(i = 0; i < o->p.ns; i++) if(glTexUnite(o->unite[i], &tex[i]) == gl_tex_ecran && gl_tex_ecran) return;     /* recopie de l'écran vers lui-même */
    for(i = 0; i < o->p.na; i++) {
        const Attr *a = &v->a[o->p.a[i].pos];
        GfxAttr *g = &at[o->p.a[i].pos];
        const uint8_t *b; int64_t taille;
        g->adr = NULL;
        if(!a->mis || (b = glTampon(a->tampon, &taille)) == NULL || (n = format(a, &d, &g->nfmt)) == 0) continue;
        g->dfmt = d; g->taille = a->n; g->pas = a->pas ? a->pas : n;
        if(a->ou + n + (int64_t)first * g->pas > taille) continue;
        g->adr = b + a->ou + (int64_t)first * g->pas; g->n = (int)((taille - a->ou - n) / g->pas) + 1 - first;
    }
    if(o->p.coord) for(i = 0; i < o->p.nu; i++) if(!strcmp(o->p.u[i].nom, "gl_FragCoord")) {      /* l'écran compte ses lignes depuis le haut */
        int vp[4]; float f[2];
        l3Ecran(vp); f[0] = (float)vp[1]; f[1] = -1; memcpy(o->u + o->p.u[i].pos, f, 8);
    }
    if(gfxDrawProg(&s, o->g, at, o->u, tex, prims[mode], count, index, type == 0x1405 ? 1 : type == 0x1401 ? 2 : 0) != 0) glUnsupported("dessin perdu : trop de commandes");
}
L3(void, glDrawElements)(int mode, int count, int type, int64_t p) {
    int64_t taille; const uint8_t *b = glTampon(glTamponLie(1), &taille); int t = type == 0x1405 ? 4 : type == 0x1401 ? 1 : 2;
    if(b == NULL || p < 0 || p >= taille) { glUnsupported("numeros de sommets hors du tampon"); return; }
    /* le tri de l'eau et du verre peut avoir une image de retard sur le decor : on dessine ce qui existe, comme les pilotes d'un PC, au lieu de faire disparaitre le morceau entier */
    if(p + (int64_t)count * t > taille) { glUnsupported("numeros de sommets hors du tampon, dessin raccourci"); count = (int)((taille - p) / t); if(mode == 4) count -= count % 3; }
    dessiner(mode, count, 0, type, b + p);
}
L3(void, glDrawRangeElements)(int mode, int a, int z, int count, int type, int64_t p) { l3_glDrawElements(mode, count, type, p); }
L3(void, glDrawArrays)(int mode, int first, int count) { if(gl_trois) dessiner(mode, count, first, 0, NULL); else gl_DrawArrays(mode, first, count); }
L3(int64_t, glMapBuffer)(int cible, int acces) { return glMapper(cible, acces); }
L3(int64_t, glMapBufferRange)(int cible, int64_t pos, int64_t taille, int acces) { return glMapperMorceau(cible, pos, taille); }
L3(void, glFlushMappedBufferRange)(int cible, int64_t pos, int64_t taille) { }
L3(void, glCopyBufferSubData)(int de, int vers, int64_t pd, int64_t pv, int64_t taille) { glCopierTampon(de, vers, pd, pv, taille); }
/* Chaque image attend la carte graphique avant de réutiliser sa mémoire : une barrière est toujours déjà passée. */
L3(int64_t, glFenceSync)(int condition, int options) { return 1; }
L3(int, glClientWaitSync)(int64_t s, int options, int64_t ns) { return 0x911A; }
L3(void, glDeleteSync)(int64_t s) { }
L3(void, glGetBufferParameteriv)(int cible, int q, int64_t out) { int64_t t = 0; glTampon(glTamponLie(cible == 0x8893), &t); *(int *)out = q == 0x8764 ? (int)t : 0; }
L3(uint8_t, glUnmapBuffer)(int cible) { return 1; }
L3(const char *, glGetStringi)(int q, int i) { return ""; }

/* ---- objets d'échantillonnage (OpenGL 3.3) ----
 * Iris et Minecraft 1.21.11 en créent au démarrage : sans ces fonctions, la machine Java s'arrête
 * (functionMissingAbort). Leurs réglages ne sont pas encore appliqués au dessin : ceux de la texture restent. */
L3(void, glGenSamplers)(int n, int64_t out) { static int dernier; int *o = (int *)out; while(n-- > 0) *o++ = ++dernier; }
L3(void, glDeleteSamplers)(int n, int64_t in) { }
L3(uint8_t, glIsSampler)(int n) { return n > 0; }
L3(void, glBindSampler)(int unite, int n) { if(n) glUnsupported("objet d'échantillonnage lié, réglages ignorés"); }
L3(void, glSamplerParameteri)(int s, int p, int v) { }
L3(void, glSamplerParameterf)(int s, int p, float v) { }
L3(void, glSamplerParameterfv)(int s, int p, int64_t v) { }
L3(void, glSamplerParameteriv)(int s, int p, int64_t v) { }
