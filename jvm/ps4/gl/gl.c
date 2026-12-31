/* OpenGL 1.x à fonctions fixes, tel que Minecraft 1.8.9 l'emploie, au-dessus de
 * gfx.c. Les fonctions gl_* sont reliées à LWJGL par gen_jni.sh : même nom que
 * l'appel natif de LWJGL, sans « ngl » ni suffixe ARB/EXT. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../gfx/gfx.h"
#include "gl.h"

enum { HAS_COLOR = 1, HAS_TEX0 = 2, HAS_TEX1 = 4, HAS_NORMAL = 8 };
typedef struct { GfxVertex g; float n[3]; } Vtx;

/* ---- état ---- */
#define NTEX 4096
#define NUNIT 16
typedef struct { int gfx, w, h, minf, magf, wraps, wrapt; char used; int nmax; } Tex;      /* nmax : dernier niveau réduit annoncé (GL_TEXTURE_MAX_LEVEL), + 1 */
static Tex texs[NTEX];                      /* 0 : texture par défaut */

typedef struct {
    int enabled, size, type, stride;
    const uint8_t *ptr; int tampon;
} Array;

typedef struct {
    float color[4], normal[3], uv[NUNIT][2];
    char en_tex[NUNIT], en_blend, en_alpha, en_depth, en_cull, en_fog, en_light, en_l[8],
         en_mat, en_offset, en_logic, en_sc, depth_mask, color_mask;
    int bound[NUNIT], blend[4], blend_eq, alpha_func, depth_func, cull_face, vp[4], sc[4];
    float alpha_ref, clear[4], clear_depth, off_f, off_u;
    int fog_mode; float fog_density, fog_start, fog_end, fog_color[4];
    float l_pos[8][4], l_amb[8][4], l_diff[8][4], model_amb[4];
    int env_mode[NUNIT], env_comb[NUNIT]; float env_color[NUNIT][4];
} State;
static State st;
static State attrib_stack[16]; static int attrib_top;

typedef struct { float m[48][16]; int top; } Stack;
static Stack model, proj, texm[NUNIT];
static Stack *cur = &model;
static int matrix_mode = 0x1700, unit, client_unit;
static Array a_pos, a_col, a_nrm, a_uv[NUNIT];
static int unpack_row, unpack_skip_rows, unpack_skip_px, unpack_align = 4, pack_row;
static int proxy_w, proxy_h;

typedef struct Memo Memo;
/* gpu : avec OpenGL 3 le contenu est directement dans la mémoire graphique (data = gpu) */
typedef struct { uint8_t *data; Memo *memo; GfxVertex *gpu; int64_t taille; char used; } Tampon;
static Tampon bufs0[1024], *bufs = bufs0;    /* grandit à la demande : la 1.18 en crée plus de 70 000 */
static int nbufs = 1024, bufs_libre = 1;      /* aucun numéro libre avant bufs_libre */
static void oublier(int b);
static int bound_buf, bound_idx;
int gl_trois;                               /* OpenGL 3.2 à shaders (gl3.c) */
static void vider(int b) { if(bufs[b].gpu) gfxFixedFree(bufs[b].gpu); else free(bufs[b].data); bufs[b].gpu = NULL; bufs[b].data = NULL; bufs[b].taille = 0; }

int glUnsupported(const char *what) {       /* une ligne par cas */
    static const char *seen[256]; static int n;
    int i;
    for(i = 0; i < n; i++) if(seen[i] == what) return 0;
    if(n < 256) { seen[n++] = what; printf("gl: non pris en charge : %s\n", what); }
    return 0;
}

/* ---- matrices, par colonnes ---- */
static float *top(Stack *s) { return s->m[s->top]; }
static const float ident[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};

static void mul(float *r, const float *a, const float *b) {
    float t[16];
    int c, l;
    for(c = 0; c < 4; c++) for(l = 0; l < 4; l++)
        t[c*4+l] = a[l]*b[c*4] + a[4+l]*b[c*4+1] + a[8+l]*b[c*4+2] + a[12+l]*b[c*4+3];
    memcpy(r, t, 64);
}

/* ---- listes d'affichage ---- */
enum { OP_DRAW, OP_ENABLE, OP_MULT, OP_LOAD, OP_PUSH, OP_POP, OP_CALL, OP_COLOR, OP_NORMAL,
       OP_BIND, OP_BLEND, OP_ALPHA, OP_DEPTHMASK, OP_DEPTHFUNC, OP_CULL, OP_ACTIVE, OP_MMODE,
       OP_OFFSET, OP_CMASK, OP_SHADE, OP_UV };
/* Ce dont dépendent les sommets d'un dessin, en plus de la liste elle-même. */
typedef struct { float tm[2][16], uv[2][2]; uint8_t c[4]; } Key;
/* fixed : sommets prêts en mémoire graphique, valables tant que key ne change pas */
typedef struct { int op, a, b, c, d; float *f; Vtx *v; Key *key; GfxVertex *fixed; } Op;
typedef struct { Op *ops; int n, cap; char used; } List;
static List *lists; static int nlists;
static int recording, rec_exec;

static Op *record(int op, int a, int b, int c, int d) {
    List *l = &lists[recording];
    Op *o;
    if(l->n == l->cap) {
        Op *p = realloc(l->ops, sizeof(Op) * (l->cap = l->cap ? l->cap * 2 : 8));
        if(p == NULL) { glUnsupported("memoire pleine (listes)"); exit(1); }
        l->ops = p;
    }
    o = &l->ops[l->n++];
    memset(o, 0, sizeof(*o));
    o->op = op; o->a = a; o->b = b; o->c = c; o->d = d;
    return o;
}
static void recordf(int op, const float *f, int n) {
    Op *o = record(op, n, 0, 0, 0);
    if((o->f = malloc(sizeof(float) * n)) == NULL) exit(1);
    memcpy(o->f, f, sizeof(float) * n);
}
/* enregistre l'appel dans la liste ouverte, et s'arrête là si elle ne s'exécute pas */
#define REC(op, a, b, c, d) if(recording) { record(op, a, b, c, d); if(!rec_exec) return; }
#define RECF(op, f, n) if(recording) { recordf(op, f, n); if(!rec_exec) return; }

/* ---- dessin ---- */
static uint8_t blendFactor(int f) {
    switch(f) {
        case 0: return 0; case 1: return 1;
        case 0x300: return 2; case 0x301: return 3; case 0x302: return 4; case 0x303: return 5;
        case 0x304: return 6; case 0x305: return 7; case 0x306: return 8; case 0x307: return 9;
        case 0x308: return 10;
    }
    glUnsupported("facteur de melange");
    return 1;
}

/* Écran partagé : chaque joueur dessine dans sa zone, sans le savoir. zone[2] = 0 : tout l'écran. */
static int zone[4], cachee;
static void dansZone(int *decoupe, int *sc) {
    int x0 = 0, y0 = 0, x1 = zone[2], y1 = zone[3];
    if(cachee) { *decoupe = 1; sc[0] = sc[1] = sc[2] = sc[3] = 0; return; }
    if(zone[2] == 0) return;
    if(*decoupe) { if(sc[0] > x0) x0 = sc[0]; if(sc[1] > y0) y0 = sc[1]; if(sc[0] + sc[2] < x1) x1 = sc[0] + sc[2]; if(sc[1] + sc[3] < y1) y1 = sc[1] + sc[3]; }
    *decoupe = 1; sc[0] = zone[0] + x0; sc[1] = zone[1] + y0; sc[2] = x1 > x0 ? x1 - x0 : 0; sc[3] = y1 > y0 ? y1 - y0 : 0;
}

/* Le décor lointain se lit dans des versions réduites de la planche ; sans elles, il grouille à chaque mouvement. */
static void reduction(const Tex *t, uint8_t *lisse, uint8_t *mip) {
    *mip = t->minf >= 0x2700 && t->gfx > 0 && gfxTexNiveaux(t->gfx) ? t->minf >= 0x2702 ? 2 : 1 : 0;
    *lisse = *mip ? t->minf & 1 : t->minf >= 0x2700 ? t->magf == 0x2601 : t->minf == 0x2601;
}
static void fillState(GfxState *s) {
    int i;
    gfxDefaults(s);
    for(i = 0; i < 2; i++) {
        Tex *t = &texs[st.bound[i]];
        if(!st.en_tex[i] || t->gfx <= 0) continue;
        s->tex[i] = t->gfx;
        s->linear[i] = t->magf == 0x2601; reduction(t, &s->reduit[i], &s->mip[i]);
        s->clamp[i][0] = t->wraps != 0x2901; s->clamp[i][1] = t->wrapt != 0x2901;
    }
    if(st.en_blend) {
        s->blend = 1;
        s->src = blendFactor(st.blend[0]); s->dst = blendFactor(st.blend[1]);
        s->srca = blendFactor(st.blend[2]); s->dsta = blendFactor(st.blend[3]);
        s->eq = st.blend_eq == 0x800A ? 1 : st.blend_eq == 0x8007 ? 2 : st.blend_eq == 0x8008 ? 3
              : st.blend_eq == 0x800B ? 4 : 0;
    }
    if(st.en_logic) {       /* GL_OR_REVERSE : sélection de texte, inversion approchée */
        s->blend = 1; s->src = s->srca = 9; s->dst = s->dsta = 0;
    }
    if(st.en_alpha) switch(st.alpha_func) {
        case 0x204: s->alpha_ref = st.alpha_ref; break;             /* > */
        case 0x206: s->alpha_ref = st.alpha_ref - 1 / 512.f; break; /* >= */
        case 0x207: break;
        default: glUnsupported("glAlphaFunc autre que > et >=");
    }
    s->depth_test = st.en_depth; s->depth_write = st.depth_mask; s->depth_func = st.depth_func & 7;
    s->cull = !st.en_cull ? 0 : st.cull_face == 0x404 ? 1 : st.cull_face == 0x408 ? 3 : 2;
    s->color_mask = st.color_mask;
    if(st.en_offset) { s->offset_factor = st.off_f; s->offset_units = st.off_u; }
    memcpy(s->vp, st.vp, sizeof(s->vp));
    s->decoupe = st.en_sc; memcpy(s->sc, st.sc, sizeof(s->sc));
    s->vp[0] += zone[0]; s->vp[1] += zone[1]; dansZone(&s->decoupe, s->sc);
    if(st.en_fog) {
        memcpy(s->fog_color, st.fog_color, 12);
        if(st.fog_mode == 0x2601) {
            float d = st.fog_end - st.fog_start;
            if(d == 0) d = 1e-6f;
            s->fog[0] = st.fog_end / d; s->fog[1] = -1 / d;
        } else if(st.fog_mode == 0x800) s->fog[2] = -st.fog_density * 1.442695f;
        else s->fog[3] = -st.fog_density * st.fog_density * 1.442695f;
    }
    /* entité blessée : la texture 1 mélange une couleur constante (GL_INTERPOLATE) */
    if(st.en_tex[1] && st.env_mode[1] == 0x8570) {
        s->tex[1] = 0;
        if(st.env_comb[1] == 0x8575) memcpy(s->mix, st.env_color[1], 16);
    }
}

/* Éclairage : lampes directionnelles, matière = couleur du sommet. */
static void light(Vtx *v, int n, int has) {
    float *m = top(&model), dir[8][3], sum[4];
    int i, l, k;
    for(l = 0; l < 8; l++) {    /* direction de la lampe ramenée dans le repère de l'objet */
        const float *p = st.l_pos[l];
        for(k = 0; k < 3; k++) dir[l][k] = m[k*4]*p[0] + m[k*4+1]*p[1] + m[k*4+2]*p[2];
        float len = sqrtf(dir[l][0]*dir[l][0] + dir[l][1]*dir[l][1] + dir[l][2]*dir[l][2]);
        if(len > 0) for(k = 0; k < 3; k++) dir[l][k] /= len;
    }
    for(i = 0; i < n; i++) {
        const float *nn = has & HAS_NORMAL ? v[i].n : st.normal;
        float len = sqrtf(nn[0]*nn[0] + nn[1]*nn[1] + nn[2]*nn[2]);
        for(k = 0; k < 3; k++) sum[k] = st.model_amb[k];
        for(l = 0; l < 8; l++) if(st.en_l[l]) {
            float d = len > 0 ? (nn[0]*dir[l][0] + nn[1]*dir[l][1] + nn[2]*dir[l][2]) / len : 0;
            if(d < 0) d = 0;
            for(k = 0; k < 3; k++) sum[k] += st.l_amb[l][k] + st.l_diff[l][k] * d;
        }
        for(k = 0; k < 3; k++) {
            float c = v[i].g.c[k] * sum[k];
            v[i].g.c[k] = c > 255 ? 255 : (uint8_t)c;
        }
    }
}

static const uint8_t prims[10] = { GFX_POINTS, GFX_LINES, GFX_LINE_LOOP, GFX_LINE_STRIP, GFX_TRIANGLES,
    GFX_TRIANGLE_STRIP, GFX_TRIANGLE_FAN, GFX_QUADS, GFX_QUAD_STRIP, GFX_TRIANGLE_FAN };

/* Sommets définitifs : couleur et coordonnées courantes, matrices de texture, lumière. */
static void fill(GfxVertex *o, const Vtx *in, int n, int has, const Key *key) {
    const float *t0 = key->tm[0], *t1 = key->tm[1];
    int id0 = memcmp(t0, ident, 64) == 0, id1 = memcmp(t1, ident, 64) == 0, lit = st.en_light, i;
    Vtx tmp;
    for(i = 0; i < n; i++) {
        const Vtx *v = &in[i];
        GfxVertex g;
        if(lit) {
            tmp = *v;
            if(!(has & HAS_COLOR)) memcpy(tmp.g.c, key->c, 4);
            light(&tmp, 1, has);
            v = &tmp;
        }
        g = v->g;
        if(!(has & HAS_COLOR) && !lit) memcpy(g.c, key->c, 4);
        if(!(has & HAS_TEX0)) { g.u = key->uv[0][0]; g.v = key->uv[0][1]; }
        if(!(has & HAS_TEX1)) { g.u2 = key->uv[1][0]; g.v2 = key->uv[1][1]; }
        if(!id0) { float x = g.u, y = g.v; g.u = t0[0]*x + t0[4]*y + t0[12]; g.v = t0[1]*x + t0[5]*y + t0[13]; }
        if(!id1) { float x = g.u2, y = g.v2; g.u2 = t1[0]*x + t1[4]*y + t1[12]; g.v2 = t1[1]*x + t1[5]*y + t1[13]; }
        o[i] = g;
    }
}

static void makeKey(Key *key, int has) {
    int k;
    memset(key, 0, sizeof(*key));
    memcpy(key->tm[0], top(&texm[0]), 64); memcpy(key->tm[1], top(&texm[1]), 64);
    if(!(has & HAS_TEX0)) memcpy(key->uv[0], st.uv[0], 8);
    if(!(has & HAS_TEX1)) memcpy(key->uv[1], st.uv[1], 8);
    if(!(has & HAS_COLOR)) for(k = 0; k < 4; k++) { float f = st.color[k]; key->c[k] = (uint8_t)((f < 0 ? 0 : f > 1 ? 1 : f) * 255 + .5f); }
}

/* op : dessin d'une liste, ou NULL. Une liste dessinée deux fois de suite dans les mêmes
 * conditions garde ses sommets en mémoire graphique : c'est le cas du monde entier. */
static void submitOp(int prim, const Vtx *in, int n, int has, Op *op) {
    float mvp[16];
    GfxVertex *o = NULL;
    GfxState s;
    Key key;

    if(n <= 0 || prim < 0 || prim > 9 || (st.en_cull && st.cull_face == 0x408)) return;
    makeKey(&key, has);
    if(op != NULL && !st.en_light) {
        if(op->key != NULL && memcmp(op->key, &key, sizeof(key)) == 0) {
            if(op->fixed == NULL && (op->fixed = gfxFixedAlloc(n)) != NULL) fill(op->fixed, in, n, has, &key);
            o = op->fixed;
        } else {
            gfxFixedFree(op->fixed); op->fixed = NULL;
            if(op->key != NULL || (op->key = malloc(sizeof(Key))) != NULL) *op->key = key;
        }
    }
    if(o == NULL) {
        if((o = gfxReserve(n)) == NULL) return;
        fill(o, in, n, has, &key);
    }
    fillState(&s);
    mul(mvp, top(&proj), top(&model));
    gfxDraw(&s, prims[prim], o, n, mvp);
}
int gl_muet, gl_tex_ecran;
int glTexTaille(int t, int w, int h) { return t > 0 && texs[t].w == w && texs[t].h == h; }
static void submit(int prim, const Vtx *in, int n, int has) { if(gl_muet || (gl_tex_ecran && st.en_tex[0] && st.bound[0] == gl_tex_ecran)) return; submitOp(prim, in, n, has, NULL); }

static float fetch(const uint8_t *p, int type, int i, int norm) {
    switch(type) {
        case 0x1406: { float f; memcpy(&f, p + 4 * i, 4); return f; }
        case 0x1401: return norm ? p[i] / 255.f : p[i];
        case 0x1400: return norm ? ((int8_t)p[i]) / 127.f : (int8_t)p[i];
        case 0x1402: { int16_t s; memcpy(&s, p + 2 * i, 2); return norm ? s / 32767.f : s; }
        case 0x1404: { int32_t s; memcpy(&s, p + 4 * i, 4); return (float)s; }
        case 0x140A: { double d; memcpy(&d, p + 8 * i, 8); return (float)d; }
    }
    glUnsupported("type de sommet");
    return 0;
}
static int typeSize(int t) { return t == 0x1400 || t == 0x1401 ? 1 : t == 0x1402 || t == 0x1403 ? 2 : t == 0x140A ? 8 : 4; }

/* Sommets des tableaux client, ramenés au format commun. */
static int gather(Vtx *o, int first, int n) {
    int has = (a_col.enabled ? HAS_COLOR : 0) | (a_uv[0].enabled ? HAS_TEX0 : 0)
            | (a_uv[1].enabled ? HAS_TEX1 : 0) | (a_nrm.enabled ? HAS_NORMAL : 0);
    int i, k;
#define AT(a, sz) ((a).ptr + (size_t)(first + i) * ((a).stride ? (a).stride : (sz) * typeSize((a).type)))
    for(i = 0; i < n; i++) {
        const uint8_t *p = AT(a_pos, a_pos.size);
        memset(&o[i], 0, sizeof(Vtx));
        if(a_pos.type == 0x1406) memcpy(&o[i].g.x, p, a_pos.size >= 3 ? 12 : 8);
        else for(k = 0; k < a_pos.size && k < 3; k++) (&o[i].g.x)[k] = fetch(p, a_pos.type, k, 0);
        if(has & HAS_COLOR) {
            p = AT(a_col, a_col.size);
            o[i].g.c[3] = 255;
            if(a_col.type == 0x1401) memcpy(o[i].g.c, p, a_col.size);
            else for(k = 0; k < a_col.size; k++) o[i].g.c[k] = (uint8_t)(fetch(p, a_col.type, k, 1) * 255 + .5f);
        }
        if(has & HAS_TEX0) { p = AT(a_uv[0], a_uv[0].size); o[i].g.u = fetch(p, a_uv[0].type, 0, 0); o[i].g.v = fetch(p, a_uv[0].type, 1, 0); }
        if(has & HAS_TEX1) { p = AT(a_uv[1], a_uv[1].size); o[i].g.u2 = fetch(p, a_uv[1].type, 0, 0); o[i].g.v2 = fetch(p, a_uv[1].type, 1, 0); }
        if(has & HAS_NORMAL) { p = AT(a_nrm, 3); for(k = 0; k < 3; k++) o[i].n[k] = fetch(p, a_nrm.type, k, 1); }
    }
    return has;
}

static void recordDraw(int mode, const Vtx *v, int n, int has) {
    Op *o = record(OP_DRAW, mode, n, has, 0);
    if((o->v = malloc(sizeof(Vtx) * n)) == NULL) { glUnsupported("memoire pleine (sommets)"); exit(1); }
    memcpy(o->v, v, sizeof(Vtx) * n);
}

static Vtx *work; static int work_cap;
static Vtx *workspace(int n) {
    if(n > work_cap) {
        Vtx *p = realloc(work, sizeof(Vtx) * (work_cap = n + n / 2 + 256));
        if(p == NULL) { glUnsupported("memoire pleine (sommets)"); exit(1); }
        work = p;
    }
    return work;
}

/* Un tampon dessiné deux fois de suite dans les mêmes conditions garde ses sommets en mémoire graphique, comme une liste :
 * depuis la 1.14, tout le terrain est dans des tampons. Un nouveau contenu (glBufferData) les oublie. */
typedef struct { int premier, n, has; struct { int64_t ou; int size, type, stride; } t[5]; Key key; } Conditions;
struct Memo { Conditions c; GfxVertex *fixed; };
static void oublier(int b) { Memo *m = bufs[b].memo; if(m != NULL) { gfxFixedFree(m->fixed); free(m); bufs[b].memo = NULL; } }
static int dessinerTampon(int mode, int first, int count) {
    Array *a[5] = { &a_pos, &a_col, &a_uv[0], &a_uv[1], &a_nrm };
    int b = a_pos.tampon, i;
    Conditions c;
    Memo *m;
    GfxState s;
    float mvp[16];
    if(b == 0 || bufs[b].data == NULL || st.en_light || mode < 0 || mode > 9) return 0;
    memset(&c, 0, sizeof(c));
    c.premier = first; c.n = count;
    for(i = 0; i < 5; i++) if(a[i]->enabled) {
        if(a[i]->tampon != b) return 0;
        c.has |= i == 1 ? HAS_COLOR : i == 2 ? HAS_TEX0 : i == 3 ? HAS_TEX1 : i == 4 ? HAS_NORMAL : 0;
        c.t[i].ou = a[i]->ptr - bufs[b].data; c.t[i].size = a[i]->size; c.t[i].type = a[i]->type; c.t[i].stride = a[i]->stride;
    }
    makeKey(&c.key, c.has);
    if((m = bufs[b].memo) == NULL || memcmp(&m->c, &c, sizeof(c)) != 0) {
        if(m == NULL && (m = bufs[b].memo = calloc(1, sizeof(Memo))) == NULL) return 0;
        gfxFixedFree(m->fixed); m->fixed = NULL; m->c = c;
        return 0;
    }
    if(gl_muet || (gl_tex_ecran && st.en_tex[0] && st.bound[0] == gl_tex_ecran) || (st.en_cull && st.cull_face == 0x408)) return 1;
    if(m->fixed == NULL) {
        if((m->fixed = gfxFixedAlloc(count)) == NULL) return 0;
        workspace(count);
        fill(m->fixed, work, count, gather(work, first, count), &c.key);
    }
    fillState(&s);
    mul(mvp, top(&proj), top(&model));
    gfxDraw(&s, prims[mode], m->fixed, count, mvp);
    return 1;
}

void gl_DrawArrays(int mode, int first, int count) {
    int has;
    if(count <= 0 || !a_pos.enabled || a_pos.ptr == NULL) return;
    if(!recording && dessinerTampon(mode, first, count)) return;
    workspace(count);
    has = gather(work, first, count);
    if(recording) { recordDraw(mode, work, count, has); if(!rec_exec) return; }
    submit(mode, work, count, has);
}

/* ---- glBegin / glEnd ---- */
static int im_mode, im_n;
void gl_Begin(int mode) { im_mode = mode; im_n = 0; }
void gl_Vertex3f(float x, float y, float z) {
    Vtx *v;
    int k;
    workspace(im_n + 1);
    v = &work[im_n++];
    v->g = (GfxVertex){ x, y, z, {0,0,0,0}, st.uv[0][0], st.uv[0][1], st.uv[1][0], st.uv[1][1] };
    for(k = 0; k < 4; k++) { float f = st.color[k]; v->g.c[k] = (uint8_t)((f < 0 ? 0 : f > 1 ? 1 : f) * 255 + .5f); }
    memcpy(v->n, st.normal, 12);
}
void gl_Vertex2f(float x, float y) { gl_Vertex3f(x, y, 0); }
void gl_Vertex2i(int x, int y) { gl_Vertex3f(x, y, 0); }
void gl_Vertex3d(double x, double y, double z) { gl_Vertex3f(x, y, z); }
void gl_End(void) {
    int n = im_n;
    im_n = 0;
    if(recording) { recordDraw(im_mode, work, n, 15); if(!rec_exec) return; }
    submit(im_mode, work, n, 15);
}

/* ---- état courant ---- */
void gl_Color4f(float r, float g, float b, float a) {
    float f[4] = { r, g, b, a };
    RECF(OP_COLOR, f, 4)
    memcpy(st.color, f, 16);
}
void gl_Color3f(float r, float g, float b) { gl_Color4f(r, g, b, 1); }
void gl_Color3ub(int r, int g, int b) { gl_Color4f((r & 255) / 255.f, (g & 255) / 255.f, (b & 255) / 255.f, 1); }
void gl_Color4ub(int r, int g, int b, int a) { gl_Color4f((r & 255) / 255.f, (g & 255) / 255.f, (b & 255) / 255.f, (a & 255) / 255.f); }
void gl_Normal3f(float x, float y, float z) {
    float f[3] = { x, y, z };
    RECF(OP_NORMAL, f, 3)
    memcpy(st.normal, f, 12);
}
static void setUv(int u, float s, float t) {
    float f[3] = { u, s, t };
    if(u < 0 || u >= NUNIT) return;
    RECF(OP_UV, f, 3)
    st.uv[u][0] = s; st.uv[u][1] = t;
}
void gl_TexCoord2f(float s, float t) { setUv(0, s, t); }
void gl_MultiTexCoord2f(int u, float s, float t) { setUv(u - 0x84C0, s, t); }

static void setEnable(int cap, int on) {
    REC(OP_ENABLE, cap, on, 0, 0)
    switch(cap) {
        case 0x0DE1: st.en_tex[unit] = on; break;
        case 0x0BE2: st.en_blend = on; break;
        case 0x0BC0: st.en_alpha = on; break;
        case 0x0B71: st.en_depth = on; break;
        case 0x0B44: st.en_cull = on; break;
        case 0x0B60: st.en_fog = on; break;
        case 0x0B50: st.en_light = on; break;
        case 0x0B57: st.en_mat = on; break;
        case 0x8037: st.en_offset = on; break;
        case 0x0BF2: st.en_logic = on; break;
        case 0x0C11: st.en_sc = on; break;
        case 0x0BA1: case 0x803A: break;            /* normales : toujours ramenées à 1 */
        case 0x809D: case 0x0B20: case 0x0B41: break;   /* lissage : sans effet */
        case 0x0C60: case 0x0C61: case 0x0C62: case 0x0C63:
            if(on) glUnsupported("coordonnees generees (glTexGen)"); break;
        default:
            if(cap >= 0x4000 && cap < 0x4008) st.en_l[cap - 0x4000] = on;
            else if(on) { glUnsupported("glEnable inconnu"); printf("gl:   valeur 0x%x\n", cap); }
    }
}
void gl_Enable(int cap) { setEnable(cap, 1); }
void gl_Disable(int cap) { setEnable(cap, 0); }
int gl_IsEnabled(int cap) {
    switch(cap) { case 0x0DE1: return st.en_tex[unit]; case 0x0BE2: return st.en_blend; case 0x0B71: return st.en_depth;
                  case 0x0BC0: return st.en_alpha; case 0x0B44: return st.en_cull; case 0x0B50: return st.en_light; case 0x0B60: return st.en_fog; case 0x0C11: return st.en_sc; }
    return 0;
}
static Array *clientArray(int cap) {
    switch(cap) { case 0x8074: return &a_pos; case 0x8075: return &a_nrm; case 0x8076: return &a_col;
                  case 0x8078: return &a_uv[client_unit]; }
    glUnsupported("tableau client");
    return NULL;
}
void gl_EnableClientState(int cap) { Array *a = clientArray(cap); if(a) a->enabled = 1; }
void gl_DisableClientState(int cap) { Array *a = clientArray(cap); if(a) a->enabled = 0; }
static void setArray(Array *a, int size, int type, int stride, int64_t p) {
    a->size = size; a->type = type; a->stride = stride; a->ptr = (const uint8_t *)p; a->tampon = 0;
}
/* ...BO : p est une position dans le tampon lié */
static int64_t inBuffer(int64_t p) { return bufs[bound_buf].data ? (int64_t)bufs[bound_buf].data + p : 0; }
void gl_VertexPointer(int size, int type, int stride, int64_t p) { setArray(&a_pos, size, type, stride, p); }
void gl_ColorPointer(int size, int type, int stride, int64_t p) { setArray(&a_col, size, type, stride, p); }
void gl_TexCoordPointer(int size, int type, int stride, int64_t p) { setArray(&a_uv[client_unit], size, type, stride, p); }
void gl_NormalPointer(int type, int stride, int64_t p) { setArray(&a_nrm, 3, type, stride, p); }
void gl_VertexPointerBO(int size, int type, int stride, int64_t p) { gl_VertexPointer(size, type, stride, inBuffer(p)); a_pos.tampon = bound_buf; }
void gl_ColorPointerBO(int size, int type, int stride, int64_t p) { gl_ColorPointer(size, type, stride, inBuffer(p)); a_col.tampon = bound_buf; }
void gl_TexCoordPointerBO(int size, int type, int stride, int64_t p) { gl_TexCoordPointer(size, type, stride, inBuffer(p)); a_uv[client_unit].tampon = bound_buf; }
void gl_NormalPointerBO(int type, int stride, int64_t p) { gl_NormalPointer(type, stride, inBuffer(p)); a_nrm.tampon = bound_buf; }

void gl_BlendFuncSeparate(int s, int d, int sa, int da) {
    REC(OP_BLEND, s, d, sa, da)
    st.blend[0] = s; st.blend[1] = d; st.blend[2] = sa; st.blend[3] = da;
}
void gl_BlendFunc(int s, int d) { gl_BlendFuncSeparate(s, d, s, d); }
void gl_BlendEquation(int e) { st.blend_eq = e; }
void gl_LogicOp(int op) { if(op != 0x150B) glUnsupported("glLogicOp"); }
void gl_AlphaFunc(int func, float ref) {
    if(recording) { float f[2] = { func, ref }; recordf(OP_ALPHA, f, 2); if(!rec_exec) return; }
    st.alpha_func = func; st.alpha_ref = ref;
}
void gl_DepthMask(int on) { REC(OP_DEPTHMASK, on, 0, 0, 0) st.depth_mask = on != 0; }
void gl_DepthFunc(int f) { REC(OP_DEPTHFUNC, f, 0, 0, 0) st.depth_func = f; }
void gl_CullFace(int f) { REC(OP_CULL, f, 0, 0, 0) st.cull_face = f; }
void gl_ColorMask(int r, int g, int b, int a) {
    REC(OP_CMASK, r, g, b, a)
    st.color_mask = (r ? 1 : 0) | (g ? 2 : 0) | (b ? 4 : 0) | (a ? 8 : 0);
}
void gl_PolygonOffset(float f, float u) {
    float v[2] = { f, u };
    RECF(OP_OFFSET, v, 2)
    st.off_f = f; st.off_u = u;
}
void gl_ShadeModel(int m) { }           /* couleurs toujours lissées */
void gl_LineWidth(float w) { }
void gl_Hint(int a, int b) { }
void gl_PolygonMode(int f, int m) { if(m != 0x1B02) glUnsupported("glPolygonMode"); }
void gl_ColorMaterial(int f, int m) { }
void gl_Flush(void) { }
void gl_Finish(void) { }
void gl_Viewport(int x, int y, int w, int h) { st.vp[0] = x; st.vp[1] = y; st.vp[2] = w; st.vp[3] = h; }
void gl_Scissor(int x, int y, int w, int h) { st.sc[0] = x; st.sc[1] = y; st.sc[2] = w; st.sc[3] = h; }
void gl_ClearColor(float r, float g, float b, float a) { st.clear[0] = r; st.clear[1] = g; st.clear[2] = b; st.clear[3] = a; }
void gl_ClearDepth(double d) { st.clear_depth = d; }
void gl_Clear(int mask) {
    GfxState s;
    if(gl_muet) return;
    gfxDefaults(&s);
    s.color_mask = st.color_mask; s.depth_write = st.depth_mask;
    s.decoupe = st.en_sc; memcpy(s.sc, st.sc, sizeof(s.sc)); dansZone(&s.decoupe, s.sc);
    gfxClear(&s, st.clear, st.clear_depth, (mask & 0x4000) != 0, (mask & 0x100) != 0);
}

/* ---- brouillard, lumières, environnement de texture ---- */
void gl_Fogf(int p, float v) {
    switch(p) { case 0xB62: st.fog_density = v; break; case 0xB63: st.fog_start = v; break; case 0xB64: st.fog_end = v; break;
                case 0xB65: st.fog_mode = (int)v; break; }
}
void gl_Fogi(int p, int v) { gl_Fogf(p, v); }
void gl_Fogfv(int p, int64_t v) { if(p == 0xB66) memcpy(st.fog_color, (void *)v, 16); }
void gl_Lightfv(int l, int p, int64_t ptr) {
    const float *v = (const float *)ptr; float *m = top(&model);
    int k;
    if((l -= 0x4000) < 0 || l > 7) return;
    if(p == 0x1200) memcpy(st.l_amb[l], v, 16);
    else if(p == 0x1201) memcpy(st.l_diff[l], v, 16);
    else if(p == 0x1203) {
        if(v[3] != 0) glUnsupported("lampe non directionnelle");
        for(k = 0; k < 3; k++) st.l_pos[l][k] = m[k]*v[0] + m[4+k]*v[1] + m[8+k]*v[2];
    }
}
void gl_LightModelfv(int p, int64_t v) { if(p == 0xB53) memcpy(st.model_amb, (void *)v, 16); }
void gl_TexEnvi(int t, int p, int v) {
    if(p == 0x2200) { st.env_mode[unit] = v; if(v != 0x2100 && v != 0x8570) glUnsupported("glTexEnv, mode"); }
    else if(p == 0x8571) st.env_comb[unit] = v;
}
void gl_TexEnvf(int t, int p, float v) { gl_TexEnvi(t, p, (int)v); }
void gl_TexEnvfv(int t, int p, int64_t v) { if(p == 0x2201) memcpy(st.env_color[unit], (void *)v, 16); }
void gl_TexGeni(int c, int p, int v) { }
void gl_TexGenfv(int c, int p, int64_t v) { }

/* ---- matrices ---- */
void gl_MatrixMode(int m) {
    REC(OP_MMODE, m, 0, 0, 0)
    matrix_mode = m;
    cur = m == 0x1700 ? &model : m == 0x1701 ? &proj : &texm[unit];
}
static void loadMatrix(const float *m) { RECF(OP_LOAD, m, 16) memcpy(top(cur), m, 64); }
static void multMatrix(const float *m) { RECF(OP_MULT, m, 16) mul(top(cur), top(cur), m); }
void gl_LoadIdentity(void) { loadMatrix(ident); }
void gl_LoadMatrixf(int64_t m) { loadMatrix((const float *)m); }
void gl_MultMatrixf(int64_t m) { float f[16]; memcpy(f, (void *)m, 64); multMatrix(f); }
void gl_PushMatrix(void) {
    REC(OP_PUSH, 0, 0, 0, 0)
    if(cur->top == 47) { glUnsupported("pile de matrices pleine"); return; }
    memcpy(cur->m[cur->top + 1], cur->m[cur->top], 64); cur->top++;
}
void gl_PopMatrix(void) { REC(OP_POP, 0, 0, 0, 0) if(cur->top > 0) cur->top--; }
void gl_Translatef(float x, float y, float z) {
    float m[16]; memcpy(m, ident, 64); m[12] = x; m[13] = y; m[14] = z; multMatrix(m);
}
void gl_Translated(double x, double y, double z) { gl_Translatef(x, y, z); }
void gl_Scalef(float x, float y, float z) {
    float m[16]; memcpy(m, ident, 64); m[0] = x; m[5] = y; m[10] = z; multMatrix(m);
}
void gl_Scaled(double x, double y, double z) { gl_Scalef(x, y, z); }
void gl_Rotatef(float a, float x, float y, float z) {
    float m[16], l = sqrtf(x*x + y*y + z*z), c = cosf(a * (float)M_PI / 180), s = sinf(a * (float)M_PI / 180), t = 1 - c;
    if(l == 0) return;
    x /= l; y /= l; z /= l;
    memcpy(m, ident, 64);
    m[0] = x*x*t + c;   m[1] = y*x*t + z*s; m[2] = x*z*t - y*s;
    m[4] = x*y*t - z*s; m[5] = y*y*t + c;   m[6] = y*z*t + x*s;
    m[8] = x*z*t + y*s; m[9] = y*z*t - x*s; m[10] = z*z*t + c;
    multMatrix(m);
}
void gl_Ortho(double l, double r, double b, double t, double n, double f) {
    float m[16]; memcpy(m, ident, 64);
    m[0] = 2 / (r - l); m[5] = 2 / (t - b); m[10] = -2 / (f - n);
    m[12] = -(r + l) / (r - l); m[13] = -(t + b) / (t - b); m[14] = -(f + n) / (f - n);
    multMatrix(m);
}
void gl_Frustum(double l, double r, double b, double t, double n, double f) {
    float m[16]; memset(m, 0, 64);
    m[0] = 2 * n / (r - l); m[5] = 2 * n / (t - b); m[8] = (r + l) / (r - l); m[9] = (t + b) / (t - b);
    m[10] = -(f + n) / (f - n); m[11] = -1; m[14] = -2 * f * n / (f - n);
    multMatrix(m);
}

/* ---- textures ---- */
void gl_ActiveTexture(int t) {
    REC(OP_ACTIVE, t, 0, 0, 0)
    if((t -= 0x84C0) < 0 || t >= NUNIT) return;
    unit = t;
    if(matrix_mode == 0x1702) cur = &texm[unit];
}
void gl_ClientActiveTexture(int t) { if((t -= 0x84C0) >= 0 && t < NUNIT) client_unit = t; }
void gl_BindTexture(int target, int t) {
    REC(OP_BIND, t, 0, 0, 0)
    if(target != 0xDE1) { glUnsupported("texture autre que 2D"); return; }
    if(t < 0 || t >= NTEX) return;
    if(!texs[t].used) { texs[t] = (Tex){ 0, 0, 0, 0x2702, 0x2601, 0x2901, 0x2901, 1 }; }
    st.bound[unit] = t;
}
void gl_GenTextures(int n, int64_t out) {
    int *o = (int *)out, i;
    for(i = 1; i < NTEX && n > 0; i++)
        if(!texs[i].used) { texs[i] = (Tex){ 0, 0, 0, 0x2702, 0x2601, 0x2901, 0x2901, 1 }; *o++ = i; n--; }
    if(n > 0) { glUnsupported("plus de 4095 textures"); while(n--) *o++ = 0; }
}
void gl_DeleteTextures(int n, int64_t in) {
    const int *t = (const int *)in;
    int k;
    for(; n > 0; n--, t++) {
        if(*t <= 0 || *t >= NTEX || !texs[*t].used) continue;
        if(texs[*t].gfx > 0) gfxTexFree(texs[*t].gfx);
        memset(&texs[*t], 0, sizeof(Tex));
        for(k = 0; k < NUNIT; k++) if(st.bound[k] == *t) st.bound[k] = 0;
    }
}
static uint32_t texel(const uint8_t *p, int format, int type) {
    uint32_t v, a = 255;
    if(format == 0x80E1) {      /* BGRA ; même ordre d'octets pour UNSIGNED_BYTE et 8_8_8_8_REV */
        memcpy(&v, p, 4);
        return (v & 0xFF00FF00) | (v >> 16 & 0xFF) | (v & 0xFF) << 16;
    }
    if(format == 0x1908) { memcpy(&v, p, 4); return v; }
    if(format == 0x1907) return p[0] | p[1] << 8 | p[2] << 16 | a << 24;
    if(format == 0x1906) return 0xFFFFFF | (uint32_t)p[0] << 24;
    return p[0] | p[0] << 8 | p[0] << 16 | a << 24;         /* luminance, rouge */
}
static void upload(Tex *t, int n, int x, int y, int w, int h, int format, int type, const uint8_t *p) {
    int bpp = format == 0x80E1 || format == 0x1908 ? 4 : format == 0x1907 || format == 0x80E0 ? 3 : 1;
    int row = ((unpack_row ? unpack_row : w) * bpp + unpack_align - 1) / unpack_align * unpack_align;
    int pitch, i, j;
    uint32_t *to;
    if(type != 0x1401 && type != 0x8367) { glUnsupported("format des texels"); return; }
    if(t->gfx <= 0 || x < 0 || y < 0 || n > gfxTexNiveaux(t->gfx) || w > (t->w >> n ? t->w >> n : 1) - x || h > (t->h >> n ? t->h >> n : 1) - y) return;
    to = gfxTexNiveau(t->gfx, n, &pitch); to += y * pitch + x;
    p += (size_t)unpack_skip_rows * row + unpack_skip_px * bpp;
    for(j = 0; j < h; j++, to += pitch, p += row)
        for(i = 0; i < w; i++) to[i] = texel(p + i * bpp, format, type);
}
void gl_TexImage2D(int target, int level, int ifmt, int w, int h, int border, int format, int type, int64_t data) {
    Tex *t = &texs[st.bound[unit]];
    if(target == 0x8064) { proxy_w = w <= 8192 ? w : 0; proxy_h = h <= 8192 ? h : 0; return; }
    if(target != 0xDE1) return;
    if(level > 0) { if(data) upload(t, level, 0, 0, w, h, format, type, (const uint8_t *)data); return; }
    if(t->gfx > 0 && (t->w != w || t->h != h || (t->nmax > 1 && t->nmax <= 13 && !gfxTexNiveaux(t->gfx) && w >= 64))) { gfxTexFree(t->gfx); t->gfx = 0; }
    if(t->gfx <= 0) {
        int pitch, y;
        int n = t->nmax - 1, max = 0;
        while(max < 12 && (w >> (max + 1) || h >> (max + 1))) max++;
        if(n < 0 || n > 12 || w < 64 || (w & (w - 1)) || (h & (h - 1))) n = 0;
        if((t->gfx = gfxTexCreateN(w, h, n > max ? max : n)) < 0) { t->gfx = 0; glUnsupported("texture refusee"); return; }
        t->w = w; t->h = h;
        uint32_t *p = gfxTexPixels(t->gfx, &pitch);
        for(y = 0; y < h; y++) memset(p + (size_t)y * pitch, 0, w * 4);
        for(int k = 1; k <= gfxTexNiveaux(t->gfx); k++) { p = gfxTexNiveau(t->gfx, k, &pitch); memset(p, 0, (size_t)pitch * (h >> k ? h >> k : 1) * 4); }
    }
    if(data) upload(t, 0, 0, 0, w, h, format, type, (const uint8_t *)data);
}
void gl_TexSubImage2D(int target, int level, int x, int y, int w, int h, int format, int type, int64_t data) {
    if(target == 0xDE1 && level >= 0 && data) upload(&texs[st.bound[unit]], level, x, y, w, h, format, type, (const uint8_t *)data);
}
void gl_CopyTexSubImage2D(int target, int level, int xo, int yo, int x, int y, int w, int h) {
    if(target == 0xDE1 && level == 0 && gfxCopyToTex(texs[st.bound[unit]].gfx, xo, yo, w, h, zone[0] + x, zone[1] + y) != 0)
        glUnsupported("glCopyTexSubImage2D, zone");
}
void gl_TexParameteri(int target, int p, int v) {
    Tex *t = &texs[st.bound[unit]];
    switch(p) { case 0x2800: t->magf = v; break; case 0x2801: t->minf = v; break; case 0x2802: t->wraps = v; break; case 0x2803: t->wrapt = v; break; case 0x813D: t->nmax = v + 1; break; }
}
void gl_TexParameterf(int target, int p, float v) { gl_TexParameteri(target, p, (int)v); }
void gl_PixelStorei(int p, int v) {
    switch(p) { case 0xCF2: unpack_row = v; break; case 0xCF3: unpack_skip_rows = v; break; case 0xCF4: unpack_skip_px = v; break;
                case 0xCF5: unpack_align = v > 0 ? v : 1; break; case 0xD02: pack_row = v; break; }
}
static int texLevel(int target, int p) {
    Tex *t = &texs[st.bound[unit]];
    if(p == 0x1000) return target == 0x8064 ? proxy_w : t->w;
    if(p == 0x1001) return target == 0x8064 ? proxy_h : t->h;
    return 0;
}
void gl_GetTexLevelParameteriv(int target, int level, int p, int64_t out) { *(int *)out = texLevel(target, p); }
int gl_GetTexLevelParameteri(int target, int level, int p) { return texLevel(target, p); }
void gl_GetTexImage(int target, int level, int format, int type, int64_t out) {
    Tex *t = &texs[st.bound[unit]];
    uint32_t *o = (uint32_t *)out, *p;
    int x, y, pitch;
    if(t->gfx <= 0 || level != 0) return;
    p = gfxTexPixels(t->gfx, &pitch);
    for(y = 0; y < t->h; y++) for(x = 0; x < t->w; x++) *o++ = texel((uint8_t *)&p[y * pitch + x], format, type);
}

/* ---- tampons de sommets ---- */
void gl_GenBuffers(int n, int64_t out) {
    int *o = (int *)out, i;
    for(i = bufs_libre; n > 0; i++) {
        if(i == nbufs) {
            Tampon *t = nbufs < 1 << 20 ? calloc((size_t)nbufs * 2, sizeof(*t)) : NULL;
            if(t == NULL) break;
            memcpy(t, bufs, sizeof(*t) * nbufs); if(bufs != bufs0) free(bufs);
            bufs = t; nbufs *= 2;
        }
        if(!bufs[i].used) { bufs[i].used = 1; *o++ = i; n--; bufs_libre = i + 1; }
    }
    while(n-- > 0) { glUnsupported("trop de tampons"); *o++ = 0; }
}
static int copie[2];         /* GL_COPY_READ_BUFFER et GL_COPY_WRITE_BUFFER */
void gl_DeleteBuffers(int n, int64_t in) {
    const int *b = (const int *)in;
    for(; n > 0; n--, b++) if(*b > 0 && *b < nbufs) { oublier(*b); vider(*b); bufs[*b].used = 0; if(*b < bufs_libre) bufs_libre = *b; if(bound_buf == *b) bound_buf = 0; if(bound_idx == *b) bound_idx = 0; if(copie[0] == *b) copie[0] = 0; if(copie[1] == *b) copie[1] = 0; }
}
static int *lien(int target) { return target == 0x8892 ? &bound_buf : !gl_trois ? NULL : target == 0x8893 ? &bound_idx : target == 0x8F36 ? &copie[0] : target == 0x8F37 ? &copie[1] : NULL; }
void gl_BindBuffer(int target, int b) {
    if(gl_trois && (target == 0x8F36 || target == 0x8F37)) { copie[target - 0x8F36] = b > 0 && b < nbufs ? b : 0; return; }
    if(target == 0x8893 && gl_trois) { bound_idx = b > 0 && b < nbufs ? b : 0; return; }
    if(target != 0x8892) { glUnsupported("tampon autre que sommets"); return; }
    bound_buf = b > 0 && b < nbufs ? b : 0;
}
void gl_BufferData(int target, int64_t size, int64_t data, int usage) {
    int *l = lien(target), b = l ? *l : 0;
    if(b == 0) return;
    if(gl_trois) {
        vider(b);
        if((bufs[b].gpu = gfxFixedAlloc((int)((size + sizeof(GfxVertex)) / sizeof(GfxVertex)))) == NULL) { glUnsupported("memoire graphique pleine (tampons)"); return; }
        bufs[b].data = (uint8_t *)bufs[b].gpu; bufs[b].taille = size;
        if(data && size > 0) memcpy(bufs[b].data, (void *)data, size);
        return;
    }
    oublier(bound_buf); free(bufs[bound_buf].data);
    if((bufs[bound_buf].data = malloc(size > 0 ? size : 1)) == NULL) { glUnsupported("memoire pleine (tampons)"); return; }
    bufs[bound_buf].taille = size > 0 ? size : 0;
    if(data && size > 0) memcpy(bufs[bound_buf].data, (void *)data, size);
}
/* Relecture d'un tampon : des mods en recopient le contenu pour l'agrandir (Nothirium). */
void gl_GetBufferSubData(int target, int64_t pos, int64_t size, int64_t data) {
    int *l = lien(target), b = l ? *l : 0;
    if(b && bufs[b].data && data && pos >= 0 && size > 0 && pos + size <= bufs[b].taille) memcpy((void *)data, bufs[b].data + pos, size);
}

/* Un dessin déjà demandé lira le tampon à la fin de l'image : le contenu modifié va donc dans une copie. */
void gl_BufferSubData(int target, int64_t pos, int64_t size, int64_t data) {
    int *l = lien(target), b = l ? *l : 0;
    if(b == 0 || bufs[b].data == NULL || data == 0 || size <= 0 || pos < 0) return;
    if(gl_trois) {
        GfxVertex *n;
        if(pos + size > bufs[b].taille) return;
        if((n = gfxFixedAlloc((int)((bufs[b].taille + sizeof(GfxVertex)) / sizeof(GfxVertex)))) == NULL) { glUnsupported("memoire graphique pleine (tampons)"); return; }
        if(size < bufs[b].taille) memcpy(n, bufs[b].data, bufs[b].taille);
        gfxFixedFree(bufs[b].gpu); bufs[b].gpu = n; bufs[b].data = (uint8_t *)n;
    } else oublier(b);
    memcpy(bufs[b].data + pos, (void *)data, size);
}
int64_t glMapper(int target, int acces) { int *l = lien(target); return l && *l && gl_trois ? (int64_t)bufs[*l].data : 0; }
int64_t glMapperMorceau(int target, int64_t pos, int64_t taille) {
    int *l = lien(target);
    if(l == NULL || *l == 0 || !gl_trois || bufs[*l].data == NULL || pos < 0 || taille <= 0 || pos + taille > bufs[*l].taille) return 0;
    return (int64_t)(bufs[*l].data + pos);
}
void glCopierTampon(int de, int vers, int64_t pd, int64_t pv, int64_t taille) {
    int *l = lien(de);
    if(l && *l && gl_trois && bufs[*l].data && pd >= 0 && taille > 0 && pd + taille <= bufs[*l].taille) gl_BufferSubData(vers, pv, taille, (int64_t)(bufs[*l].data + pd));
}

/* pour gl3.c */
int glTamponLie(int index) { return index ? bound_idx : bound_buf; }
void glLierIndex(int b) { bound_idx = b; }
const uint8_t *glTampon(int b, int64_t *taille) { if(b <= 0 || b >= nbufs || bufs[b].gpu == NULL) return NULL; *taille = bufs[b].taille; return bufs[b].data; }
int glTexUnite(int u, GfxTexture *g) {
    int b = u >= 0 && u < NUNIT ? st.bound[u] : 0;
    Tex *t = &texs[b];
    g->tex = t->gfx; g->linear = t->magf == 0x2601; reduction(t, &g->reduit, &g->mip); g->clamp[0] = t->wraps != 0x2901; g->clamp[1] = t->wrapt != 0x2901;
    return b;
}
int glEtat(GfxState *s) { fillState(s); return !(st.en_cull && st.cull_face == 0x408); }

/* ---- listes ---- */
static void clearList(List *l) {
    int i;
    for(i = 0; i < l->n; i++) { free(l->ops[i].f); free(l->ops[i].v); free(l->ops[i].key); gfxFixedFree(l->ops[i].fixed); }
    free(l->ops);
    l->ops = NULL; l->n = l->cap = 0;
}
static int growLists(int want) {
    List *p = realloc(lists, sizeof(List) * want);
    if(p == NULL) return 0;
    memset(p + nlists, 0, sizeof(List) * (want - nlists));
    lists = p; nlists = want;
    return 1;
}
int gl_GenLists(int n) {
    int i, run = 0;
    static int hint = 1;
    if(n <= 0) return 0;
    for(i = hint; i < nlists; i++) {
        run = lists[i].used ? 0 : run + 1;
        if(run == n) break;
    }
    if(run != n) {
        int first = nlists > 0 ? nlists : 1;
        if(!growLists(first + n + 4096)) return 0;
        i = first + n - 1;
    }
    for(run = 0; run < n; run++) lists[i - run].used = 1;
    hint = i + 1;
    return i - n + 1;
}
void gl_DeleteLists(int first, int n) {
    int i;
    for(i = first; i < first + n; i++) if(i > 0 && i < nlists) { clearList(&lists[i]); lists[i].used = 0; }
}
void gl_NewList(int l, int mode) {
    /* OpenGL accepte un numéro choisi par le programme, sans glGenLists */
    if(l <= 0 || l > 1 << 24 || (l >= nlists && !growLists(l + 4096))) { return; }
    clearList(&lists[l]);
    lists[l].used = 1; recording = l; rec_exec = mode == 0x1301;
}
void gl_EndList(void) { recording = 0; }
void gl_CallList(int l) {
    static int nesting;
    int i;
    REC(OP_CALL, l, 0, 0, 0)
    if(l <= 0 || l >= nlists || nesting > 32) return;
    nesting++;
    int was = recording; recording = 0;     /* pendant COMPILE_AND_EXECUTE */
    for(i = 0; i < lists[l].n; i++) {
        Op *o = &lists[l].ops[i];
        switch(o->op) {
            case OP_DRAW: submitOp(o->a, o->v, o->b, o->c, o); break;
            case OP_ENABLE: setEnable(o->a, o->b); break;
            case OP_MULT: multMatrix(o->f); break;
            case OP_LOAD: loadMatrix(o->f); break;
            case OP_PUSH: gl_PushMatrix(); break;
            case OP_POP: gl_PopMatrix(); break;
            case OP_CALL: gl_CallList(o->a); break;
            case OP_COLOR: memcpy(st.color, o->f, 16); break;
            case OP_NORMAL: memcpy(st.normal, o->f, 12); break;
            case OP_UV: setUv((int)o->f[0], o->f[1], o->f[2]); break;
            case OP_BIND: gl_BindTexture(0xDE1, o->a); break;
            case OP_BLEND: gl_BlendFuncSeparate(o->a, o->b, o->c, o->d); break;
            case OP_ALPHA: gl_AlphaFunc((int)o->f[0], o->f[1]); break;
            case OP_DEPTHMASK: gl_DepthMask(o->a); break;
            case OP_DEPTHFUNC: gl_DepthFunc(o->a); break;
            case OP_CULL: gl_CullFace(o->a); break;
            case OP_ACTIVE: gl_ActiveTexture(o->a); break;
            case OP_MMODE: gl_MatrixMode(o->a); break;
            case OP_OFFSET: gl_PolygonOffset(o->f[0], o->f[1]); break;
            case OP_CMASK: gl_ColorMask(o->a, o->b, o->c, o->d); break;
        }
    }
    recording = was;
    nesting--;
}
void gl_CallLists(int n, int type, int64_t p) {
    int i;
    if(type != 0x1405 && type != 0x1404) { glUnsupported("glCallLists, type"); return; }
    for(i = 0; i < n; i++) gl_CallList(((int *)p)[i]);
}

/* ---- divers ---- */
void gl_PushAttrib(int mask) { if(attrib_top < 16) attrib_stack[attrib_top++] = st; }
void gl_PopAttrib(void) { if(attrib_top > 0) st = attrib_stack[--attrib_top]; }
int gl_GetError(void) { return 0; }
static void inconnu(const char *quoi, int p) {     /* une ligne par valeur */
    static int vus[64], n;
    int i;
    for(i = 0; i < n; i++) if(vus[i] == p) return;
    if(n < 64) { vus[n++] = p; printf("gl: %s : 0x%x\n", quoi, p); }
}
void gl_GetIntegerv(int p, int64_t out) {
    int *o = (int *)out;
    switch(p) {
        case 0x0BA2: memcpy(o, st.vp, 16); break;
        case 0x0D33: *o = 8192; break;
        case 0x8869: *o = 16; break;
        case 0x8B49: case 0x8B4A: case 0x8B4C: case 0x88FF: *o = 0; break;     /* shaders : absents */
        case 0x84E2: *o = 4; break;
        case 0x8A34: *o = 256; break;          /* alignement des tampons d uniformes : 0 fait une division par zéro (Minecraft 1.21.5+) */
        case 0x8069: *o = st.bound[unit]; break;
        case 0x0BA0: *o = matrix_mode; break;
        case 0x8B4D: case 0x8872: *o = 16; break;
        case 0x0C10: memcpy(o, st.sc, 16); break;
        case 0x8895: *o = bound_idx; break;
        /* des mods lisent un état pour le remettre ensuite : une réponse fausse casserait l'affichage */
        case 0x0BE0: *o = st.blend[1]; break;       /* GL_BLEND_DST */
        case 0x80C8: *o = st.blend[1]; break;
        case 0x0BE1: case 0x80C9: *o = st.blend[0]; break;
        case 0x80CB: *o = st.blend[2]; break;
        case 0x80CA: *o = st.blend[3]; break;
        case 0x8009: *o = st.blend_eq; break;
        case 0x8894: *o = bound_buf; break;
        case 0x0BC1: *o = st.alpha_func; break;
        case 0x0B74: *o = st.depth_func; break;
        case 0x0B72: *o = st.depth_mask; break;
        case 0x0B45: *o = st.cull_face; break;
        case 0x84E0: *o = 0x84C0 + unit; break;
        case 0x8B8D: *o = 0; break;                 /* programme en cours : aucun */
        default: *o = gl_IsEnabled(p); if(*o == 0) inconnu("glGetInteger inconnu", p);
    }
}
void gl_GetFloatv(int p, int64_t out) {
    switch(p) {
        case 0xBA6: memcpy((void *)out, top(&model), 64); break;
        case 0xBA7: memcpy((void *)out, top(&proj), 64); break;
        case 0xBA8: memcpy((void *)out, top(&texm[unit]), 64); break;
        case 0xBC2: *(float *)out = st.alpha_ref; break;
        case 0xB00: memcpy((void *)out, st.color, 16); break;
        default: { int k[16] = { 0 }; gl_GetIntegerv(p, (int64_t)k); *(float *)out = k[0]; }
    }
}
void gl_GetBooleanv(int p, int64_t out) {
    uint8_t *o = (uint8_t *)out;
    int k[16] = { 0 }, i;
    if(p == 0x0C23) { for(i = 0; i < 4; i++) o[i] = st.color_mask >> i & 1; return; }
    gl_GetIntegerv(p, (int64_t)k); *o = k[0] != 0;
}
void gl_GetTexEnvfv(int t, int p, int64_t v) {
    if(p == 0x2201) memcpy((void *)v, st.env_color[unit], 16);
    else *(float *)v = p == 0x2200 ? st.env_mode[unit] : p == 0x8571 ? st.env_comb[unit] : 0;       /* décalage de niveau (0x8501) : 0 */
}
void gl_GetTexEnviv(int t, int p, int64_t v) { float f[4] = { 0 }; gl_GetTexEnvfv(t, p, (int64_t)f); *(int *)v = (int)f[0]; }

/* Des mods emploient les shaders d'ARB_shader_objects sans vérifier qu'ils existent, et s'arrêtent si la compilation
 * échoue. Elle « réussit » donc, sans rien faire : le dessin garde les fonctions fixes. Les appels d'OpenGL 2.0, eux,
 * échouent toujours : qui les emploie prévoit le cas, puisque la version annoncée ne les promet pas. */
static int objet_arb;
int gl_CreateProgramObject(void) { glUnsupported("shaders ARB sans effet"); return ++objet_arb; }
int gl_CreateShaderObject(int type) { return gl_CreateProgramObject(); }
void gl_GetObjectParameteriv(int objet, int p, int64_t out) { *(int *)out = p >= 0x8B81 && p <= 0x8B83; }   /* compilé, lié, vérifié */

int gl_sans_shaders;          /* un mod consulte OpenGL20 : ps4/java_lwjgl/org/lwjgl/opengl/Shaders.java */
const char *gl_GetString(int p) {
    switch(p) {
        case 0x1F00: return "PS4";
        case 0x1F01: return "GNM, fonctions fixes";
        case 0x1F02: return gl_sans_shaders ? "1.5 PS4" : "2.0 PS4";      /* sans shaders ni tampons d'image annoncés */
        case 0x1F03: return "GL_EXT_blend_func_separate GL_ARB_multitexture";
        case 0x8B8C: return "1.10";
    }
    return "";
}

/* Tout ce que le jeu croit être seul à régler ; textures, listes et tampons restent communs (numéros tous différents). */
#define PAR_JOUEUR(X) X(st) X(attrib_stack) X(attrib_top) X(model) X(proj) X(texm) X(cur) X(matrix_mode) X(unit) X(client_unit) \
    X(a_pos) X(a_col) X(a_nrm) X(a_uv) X(unpack_row) X(unpack_skip_rows) X(unpack_skip_px) X(unpack_align) X(pack_row) \
    X(proxy_w) X(proxy_h) X(bound_buf) X(bound_idx) X(recording) X(rec_exec) X(im_mode) X(im_n) X(zone)
#define CHAMP(v) uint8_t s_##v[sizeof(v)];
typedef struct { PAR_JOUEUR(CHAMP) } Joueur;
static Joueur joueurs[2];
/* Range l'état du joueur « de » et remet celui du joueur « vers ». */
void glJoueur(int de, int vers) {
#define RANGER(v) memcpy(joueurs[de].s_##v, &v, sizeof(v));
#define REMETTRE(v) memcpy(&v, joueurs[vers].s_##v, sizeof(v));
    if(de == vers) return;
    PAR_JOUEUR(RANGER)
    PAR_JOUEUR(REMETTRE)
}
/* Rien de ce qui est dessiné ne paraît : le jeu du joueur 2 pendant qu'il attend. */
void glCacher(int oui) { cachee = oui; }
void glZone(int x, int y, int w, int h) { zone[0] = x; zone[1] = y; zone[2] = w; zone[3] = h; }

int glStart(int w, int h) {
    int rc = gfxInit(w, h);
    if(rc == 0) glNeuf(w, h);
    return rc;
}
void glNeuf(int w, int h) {
    int i;
    cur = &model; model.top = proj.top = 0; for(i = 0; i < NUNIT; i++) texm[i].top = 0;
    matrix_mode = 0x1700; unpack_align = 4;
    memset(&st, 0, sizeof(st));
    memcpy(model.m[0], ident, 64); memcpy(proj.m[0], ident, 64);
    for(i = 0; i < NUNIT; i++) { memcpy(texm[i].m[0], ident, 64); st.env_mode[i] = 0x2100; }
    for(i = 0; i < 4; i++) st.color[i] = 1;
    st.normal[2] = 1; st.blend[0] = st.blend[2] = 1; st.blend_eq = 0x8006;
    st.alpha_func = 0x207; st.depth_func = 0x201; st.depth_mask = 1; st.color_mask = 0xF;
    st.cull_face = 0x405; st.clear_depth = 1; st.vp[2] = w; st.vp[3] = h;
    st.fog_mode = 0x800; st.fog_density = 1; st.fog_end = 1;
    st.model_amb[0] = st.model_amb[1] = st.model_amb[2] = .2f;
    st.l_diff[0][0] = st.l_diff[0][1] = st.l_diff[0][2] = 1; st.l_pos[0][2] = 1;
    texs[0] = (Tex){ 0, 0, 0, 0x2702, 0x2601, 0x2901, 0x2901, 1 };
}
