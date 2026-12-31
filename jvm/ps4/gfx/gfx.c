/* Voir gfx.h. Les numéros de registres sont ceux de la documentation publique
 * AMD (GCN2 / Sea Islands), relatifs au début de chaque bloc. */
#include <pthread.h>
#include <smmintrin.h>
#include "gfx.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <sys/types.h>
#include "shaders.h"

int sceVideoOutOpen(int user, int bus, int index, const void *param);
int sceVideoOutRegisterBuffers(int h, int start, void *const *addr, int n, const void *attr);
void sceVideoOutSetBufferAttribute(void *attr, uint32_t format, uint32_t tiling, uint32_t aspect,
                                   uint32_t w, uint32_t h, uint32_t pitch);
int sceVideoOutSetFlipRate(int h, int rate);
int sceVideoOutSubmitFlip(int h, int index, uint32_t mode, int64_t arg);
int sceVideoOutIsFlipPending(int h);
int sceGnmSubmitCommandBuffers(uint32_t n, void *dcb[], uint32_t *dsize, void *ccb[], uint32_t *csize);
int sceGnmSubmitDone(void);
int sceGnmDrawInitDefaultHardwareState350(uint32_t *cmd, uint32_t dwords);
int sceKernelAllocateDirectMemory(off_t from, off_t to, size_t len, size_t align, int type, off_t *out);
int sceKernelMapDirectMemory(void **addr, size_t len, int prot, int flags, off_t off, size_t align);
size_t sceKernelGetDirectMemorySize(void);
int sceKernelReleaseDirectMemory(off_t off, size_t len);
int sceVideoOutUnregisterBuffers(int h, int set);
int sceVideoOutClose(int h);
int sceKernelUsleep(unsigned int us);

#define NBUF 3      /* une à l'écran, une prête, une en cours de dessin */
#define CMD_DWORDS (1 << 20)            /* par image */
#define DYN_BYTES  (64 << 20)           /* sommets et constantes, par image */
#define TEX_BYTES  (256 << 20)
#define FIX_BYTES  ((size_t)768 << 20)  /* sommets gardés d'une image à l'autre */
#define MAX_TEX 4096
#define ALIGN(v, a) (((v) + (a) - 1) & ~((uint64_t)(a) - 1))

static int video = -1, width, height, pitch, frame, back;
int gfxNumero(void) { return frame; }      /* images montrées, pour dater une partie enregistrée */
static uint8_t *color[NBUF], *depth;
static uint32_t *cmd_base[NBUF], *cmd, *cmd_end;
static uint8_t *dyn_base[NBUF], *dyn, *dyn_end, *tex_mem;
static volatile uint32_t *label[NBUF];
static uint64_t vs_addr, ps_addr;
static int in_frame, dropped;
static int target_w, target_h;           /* surface où l'on dessine */
static const GfxProg *actif;             /* shaders en place ; NULL : ceux de vs.s et ps.s */
static int code_neuf;                    /* des shaders ont été écrits : le GPU doit les relire */

/* ---- mémoire partagée avec le GPU ---- */
static struct { off_t off; size_t n; } blocs[16]; static int nblocs;     /* à rendre par gfxCeder */
static uint32_t *(*autre)(int *w, int *h);                              /* un autre pilote tient l'écran : sa capture */
static void *gpuAlloc(size_t size, int type) {
    off_t off = 0;
    void *addr = NULL;
    size = ALIGN(size, 0x200000);
    if(sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), size, 0x200000, type, &off) != 0
            || sceKernelMapDirectMemory(&addr, size, 0x33, 0, off, 0x200000) != 0)
        return NULL;
    if(nblocs < 16) { blocs[nblocs].off = off; blocs[nblocs++].n = size; }
    return addr;
}
#define ONION 0     /* vue par le cache du processeur */
#define GARLIC 3    /* rapide pour le GPU */

/* ---- paquets de commandes ---- */
#define PKT3(op, n) (0xC0000000u | (((n) - 1) << 16) | ((op) << 8))
static void ctx(uint32_t reg, int n, const uint32_t *v) {
    *cmd++ = PKT3(0x69, n + 1); *cmd++ = reg;
    while(n--) *cmd++ = *v++;
}
static void ctx1(uint32_t reg, uint32_t v) { ctx(reg, 1, &v); }
static void sh(uint32_t reg, int n, const uint32_t *v) {
    *cmd++ = PKT3(0x76, n + 1); *cmd++ = reg;
    while(n--) *cmd++ = *v++;
}
static uint32_t f2u(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

static void bufferDesc(uint32_t *d, uint64_t addr, int stride, int count, int dfmt, int nfmt) {
    d[0] = (uint32_t)addr;
    d[1] = (uint32_t)(addr >> 32) | (stride << 16);
    d[2] = count;
    d[3] = 4 | 5 << 3 | 6 << 6 | 7 << 9 | nfmt << 12 | dfmt << 15;
}

/* ---- textures : blocs rangés par adresse, premier trou assez grand ---- */
/* textures[SCREEN] : l'image en cours de dessin, pour gfxCopyToTex */
#define SCREEN MAX_TEX
static struct { uint8_t *mem; size_t size; int w, h, pitch, niv; char used, dying; } textures[MAX_TEX + 1];
static int by_addr[MAX_TEX], nblocks;

/* Place des niveaux réduits, telle que la puce la calcule elle-même : pas de 16 pixels au moins, taille multiple de 256 octets. */
static size_t niveau(int w, int h, int n, int *pas) {
    size_t at = 0;
    int i, p = 0, l;
    for(i = 0; i <= n; i++) {
        l = h >> i ? h >> i : 1; p = ALIGN(w >> i ? w >> i : 1, i ? 16 : 64);
        while(p * l % 64) p += 16;
        if(i < n) at += (size_t)p * l * 4;
    }
    if(pas) *pas = p;
    return at;
}
int gfxTexCreate(int w, int h) { return gfxTexCreateN(w, h, 0); }
int gfxTexCreateN(int w, int h, int niv) {
    int p = ALIGN(w, 64), id, i;            /* textures linéaires : pas de 64 pixels */
    size_t size = ALIGN(niv > 0 ? niveau(w, h, niv + 1, NULL) : (size_t)p * h * 4, 256);
    uint8_t *at = tex_mem;

    for(id = 0; id < MAX_TEX && textures[id].used; id++) ;
    if(id == MAX_TEX || w <= 0 || h <= 0) return -1;
    for(i = 0; i < nblocks; i++) {
        if(textures[by_addr[i]].mem - at >= (ptrdiff_t)size) break;
        at = textures[by_addr[i]].mem + textures[by_addr[i]].size;
    }
    if(at + size > tex_mem + TEX_BYTES) { printf("gfx: memoire des textures pleine\n"); return -1; }
    memmove(by_addr + i + 1, by_addr + i, (nblocks - i) * sizeof(int));
    by_addr[i] = id; nblocks++;
    textures[id].mem = at; textures[id].size = size;
    textures[id].w = w; textures[id].h = h; textures[id].pitch = p; textures[id].niv = niv;
    textures[id].used = 1; textures[id].dying = 0;
    return id;
}

uint32_t *gfxTexPixels(int id, int *pitch) {
    if(pitch) *pitch = textures[id].pitch;
    return (uint32_t *)textures[id].mem;
}

int gfxTexNiveaux(int id) { return id > 0 && id < MAX_TEX ? textures[id].niv : 0; }
uint32_t *gfxTexNiveau(int id, int n, int *pas) { return (uint32_t *)(textures[id].mem + niveau(textures[id].w, textures[id].h, n, pas)); }

static void texRelease(int id) {
    int i;
    for(i = 0; i < nblocks && by_addr[i] != id; i++) ;
    if(i < nblocks) memmove(by_addr + i, by_addr + i + 1, (--nblocks - i) * sizeof(int));
    textures[id].used = textures[id].dying = 0;
}

/* L'image en cours peut encore s'en servir : libérée à la fin de l'image. */
void gfxTexFree(int id) {
    if(id <= 0 || id >= MAX_TEX || !textures[id].used) return;
    if(in_frame) textures[id].dying = 1; else texRelease(id);
}

static void filtre(uint32_t *f, int id, int cx, int cy, int grossi, int reduit, int mip) {
    int n = id >= 0 && id < MAX_TEX && mip ? textures[id].niv : 0;
    f[0] = (cx ? 2 : 0) | (cy ? 2 << 3 : 0);
    f[1] = n << 20;                                             /* du niveau 0 au dernier */
    f[2] = (grossi ? 1 << 20 : 0) | (reduit ? 1 << 22 : 0) | (n ? mip << 26 : 0);
    f[3] = 0;
}
static void textureDesc(uint32_t *t, int id) {
    uint64_t a = (uint64_t)textures[id].mem;
    t[0] = (uint32_t)(a >> 8);
    t[1] = (uint32_t)(a >> 40) | 10u << 20;                     /* 8_8_8_8 unorm */
    t[2] = (textures[id].w - 1) | (textures[id].h - 1) << 14 | 4u << 28;
    t[3] = (id == SCREEN ? 6 | 5 << 3 | 4 << 6 : 4 | 5 << 3 | 6 << 6) | 7 << 9 | 8 << 20 | 9u << 28;   /* linéaire, 2D */
    if(textures[id].niv > 0) t[3] |= textures[id].niv << 16 | 1 << 25;      /* dernier niveau, rangés par puissances de deux */
    t[4] = (textures[id].pitch - 1) << 13;
    t[5] = t[6] = t[7] = 0;
}

/* ---- sommets gardés en mémoire graphique ----
 * Tailles arrondies à l'une de quatre par puissance de deux ; les places libérées
 * resservent pour la même taille. Une place n'est réutilisée qu'après la fin de
 * l'image, quand le GPU ne la lit plus. */
static uint8_t *fix_mem;
static size_t fix_used;
typedef struct { GfxVertex **p; int n, cap; } Stack;
static Stack fix_free[160], fix_dying;

static int push(Stack *s, GfxVertex *v) {
    if(s->n == s->cap) {
        GfxVertex **p = realloc(s->p, sizeof(*p) * (s->cap ? s->cap * 2 : 64));
        if(p == NULL) return -1;
        s->p = p; s->cap = s->cap ? s->cap * 2 : 64;
    }
    s->p[s->n++] = v;
    return 0;
}
static int fixClass(int count, size_t *size) {
    size_t want = (size_t)count * sizeof(GfxVertex), unit = 64;
    int c = 0;
    while(want > unit * 8) { unit *= 2; c += 4; }
    c += (int)((want + unit - 1) / unit);   /* 1 à 8 unités */
    *size = ALIGN(want, unit);
    return c;
}
GfxVertex *gfxFixedAlloc(int count) {
    size_t size;
    int c = fixClass(count, &size);
    uint8_t *at;
    if(fix_free[c].n > 0) return fix_free[c].p[--fix_free[c].n];
    if(fix_mem == NULL && (fix_mem = gpuAlloc(FIX_BYTES, ONION)) == NULL) { fix_used = FIX_BYTES; return NULL; }
    if(fix_used + size + 64 > FIX_BYTES) return NULL;
    at = fix_mem + fix_used + 64;
    fix_used += size + 64;
    *(int *)(at - 64) = c;                  /* pour la libération */
    return (GfxVertex *)at;
}
void gfxFixedFree(GfxVertex *v) { if(v != NULL) push(&fix_dying, v); }

void (*gfxAvantJeu)(void);
uint32_t *gfxFige;
int gfxInit(int w, int h) {
    uint8_t attr[64] = {0}, *mem;
    void *bufs[NBUF];
    size_t fb;
    int i, rc;

    if(video >= 0) { if(gfxAvantJeu) gfxAvantJeu(); free(gfxFige); gfxFige = NULL; return 0; }
    width = w; height = h; pitch = ALIGN(w, 128);
    fb = ALIGN((size_t)pitch * h * 4, 0x10000);

    if((mem = gpuAlloc(fb * NBUF + 0x10000 + ALIGN((size_t)pitch * ALIGN(h, 128) * 4, 0x10000), GARLIC)) == NULL)
        return -1;
    for(i = 0; i < NBUF; i++) bufs[i] = color[i] = mem + fb * i;
    depth = mem + fb * NBUF;

    if((mem = gpuAlloc((CMD_DWORDS * 4 + DYN_BYTES) * (size_t)NBUF + 0x10000, ONION)) == NULL)
        return -2;
    for(i = 0; i < NBUF; i++) {
        cmd_base[i] = (uint32_t *)(mem + (size_t)CMD_DWORDS * 4 * i);
        dyn_base[i] = mem + (size_t)CMD_DWORDS * 4 * NBUF + (size_t)DYN_BYTES * i;
    }
    mem += (CMD_DWORDS * 4 + DYN_BYTES) * (size_t)NBUF;
    for(i = 0; i < NBUF; i++) label[i] = (uint32_t *)(mem + 0x8000 + 64 * i);
    memcpy(mem, shader_vs, sizeof(shader_vs));
    memcpy(mem + 0x1000, shader_ps, sizeof(shader_ps));
    vs_addr = (uint64_t)mem; ps_addr = vs_addr + 0x1000;

    if((tex_mem = gpuAlloc(TEX_BYTES, GARLIC)) == NULL)
        return -3;
    gfxTexCreate(1, 1);
    *gfxTexPixels(0, NULL) = 0xffffffffu;

    if((video = sceVideoOutOpen(255, 0, 0, NULL)) < 0) return video;
    sceVideoOutSetBufferAttribute(attr, 0x80000000u, 1, 0, w, h, pitch);
    if((rc = sceVideoOutRegisterBuffers(video, 0, bufs, NBUF, attr)) != 0) return rc;
    sceVideoOutSetFlipRate(video, 0);
    return 0;
}

void gfxDefaults(GfxState *s) {
    memset(s, 0, sizeof(*s));
    s->src = 1; s->srca = 1; s->depth_func = 1; s->depth_write = 1;
    s->color_mask = 0xF; s->alpha_ref = -1; s->fog[0] = 1;
    s->vp[2] = width; s->vp[3] = height;
}

/* Surface de destination, linéaire ; swap : ordre BGRA de l'écran. */
static void setTarget(uint8_t *mem, int w, int h, int p, int swap) {
    target_w = w; target_h = h;
    ctx(0x318, 6, (uint32_t[]){ (uint32_t)((uint64_t)mem >> 8), p / 8 - 1,
                                p * ALIGN(h, 8) / 64 - 1, 0, 10 << 2 | swap << 11 | 1 << 17, 8 });
}

static void fixes(void) {
    actif = NULL;
    /* vs 20 VGPR, 48 SGPR ; ps 20 VGPR, 56 SGPR ; 2 registres d'entrée */
    sh(0x48, 2, (uint32_t[]){ (uint32_t)(vs_addr >> 8), (uint32_t)(vs_addr >> 40) });
    sh(0x4A, 2, (uint32_t[]){ 4 | 5 << 6 | 0xC0 << 12 | 1 << 21, 2 << 1 });
    sh(0x08, 2, (uint32_t[]){ (uint32_t)(ps_addr >> 8), (uint32_t)(ps_addr >> 40) });
    sh(0x0A, 2, (uint32_t[]){ 4 | 6 << 6 | 0xC0 << 12 | 1 << 21, 2 << 1 });
    ctx1(0x1B1, 2 << 1); ctx1(0x1C3, 4);
    ctx(0x191, 3, (uint32_t[]){ 0, 1, 2 });
    ctx(0x1B3, 2, (uint32_t[]){ 2, 2 });
    ctx1(0x1B6, 3); ctx1(0x1B8, 0);
    ctx(0x1C4, 2, (uint32_t[]){ 0, 4 });
    ctx1(0x203, 0x10 | 1 << 6);    /* le pixel shader peut abandonner */
}

/* Laisse l'écran et la mémoire à un autre pilote (Mesa). Plus aucun dessin ne passera par ici. */
void gfxCeder(uint32_t *(*capturer)(int *w, int *h)) {
    int i;
    if(autre != NULL) return;
    if(gfxAvantJeu) gfxAvantJeu();
    autre = capturer;
    if(video < 0) return;
    for(i = 0; i < 500 && sceVideoOutIsFlipPending(video) > 0; i++) sceKernelUsleep(200);
    sceVideoOutUnregisterBuffers(video, 0); sceVideoOutClose(video);
    for(i = 0; i < nblocs; i++) sceKernelReleaseDirectMemory(blocs[i].off, blocs[i].n);
    nblocs = 0;
}

void gfxBegin(void) {
    uint32_t wh = width | height << 16, dh = ALIGN(height, 128);
    if(in_frame || autre) return;
    in_frame = 1;
    back = frame % NBUF;
    cmd = cmd_base[back]; cmd_end = cmd + CMD_DWORDS;
    dyn = dyn_base[back]; dyn_end = dyn + DYN_BYTES;
    *label[back] = 0;

    cmd += sceGnmDrawInitDefaultHardwareState350(cmd, 0x100);

    setTarget(color[back], width, height, pitch, 1);
    ctx1(0x202, 0x00CC0010);
    /* profondeur 32 bits ; en deux paquets : d'un bloc, ShadPS4 exige une
     * annotation du SDK de Sony */
    ctx1(0x000, 0); ctx1(0x002, 0);
    ctx1(0x010, 3 | 2 << 13 | 2 << 20);
    ctx(0x011, 7, (uint32_t[]){ 0,
        (uint32_t)((uint64_t)depth >> 8), 0, (uint32_t)((uint64_t)depth >> 8), 0,
        (pitch / 8 - 1) | (dh / 8 - 1) << 11, pitch * dh / 64 - 1 });
    ctx(0x00C, 2, (uint32_t[]){ 0, wh });
    ctx(0x0B4, 2, (uint32_t[]){ f2u(0), f2u(1) });
    ctx1(0x206, 0x43F);
    ctx1(0x204, 0); ctx1(0x2F9, 0x2D);
    ctx1(0x2D5, 0); ctx1(0x2F8, 0);
    ctx(0x30E, 2, (uint32_t[]){ ~0u, ~0u });
    ctx1(0x207, 0);
    fixes();
     ctx1(0x08F, 0xF);
    if(code_neuf) {     /* vide les caches de code et de constantes */
        *cmd++ = PKT3(0x58, 6);
        *cmd++ = 1 << 22 | 1 << 23 | 1 << 27 | 1 << 29;
        *cmd++ = ~0u; *cmd++ = 0xFF; *cmd++ = 0; *cmd++ = 0; *cmd++ = 10;
        code_neuf = 0;
    }
}

GfxVertex *gfxReserve(int count) {
    gfxBegin();
    if(cmd + 512 > cmd_end || dyn + (size_t)count * sizeof(GfxVertex) + 4096 > dyn_end) {
        dropped++;
        return NULL;
    }
    return (GfxVertex *)dyn;
}

/* Zone de dessin, mélange, profondeur, faces cachées. */
static void etats(const GfxState *s, int dernier) {
    uint32_t w[6];
    int i, x0, y0, x1, y1;
    /* zone de dessin */
    x0 = s->vp[0]; x1 = x0 + s->vp[2]; y0 = target_h - s->vp[1] - s->vp[3]; y1 = y0 + s->vp[3];
    w[0] = f2u(s->vp[2] / 2.f); w[1] = f2u(x0 + s->vp[2] / 2.f);
    w[2] = f2u(-s->vp[3] / 2.f); w[3] = f2u(y0 + s->vp[3] / 2.f);
    w[4] = w[5] = f2u(.5f);
    ctx(0x10F, 6, w);
#define CLAMP(v, hi) ((v) < 0 ? 0 : (v) > (hi) ? (hi) : (v))
    w[0] = 1u << 31 | CLAMP(x0, target_w) | CLAMP(y0, target_h) << 16;
    w[1] = CLAMP(x1, target_w) | CLAMP(y1, target_h) << 16;
    if(s->decoupe) {
        int X0 = s->sc[0], X1 = X0 + s->sc[2], Y0 = target_h - s->sc[1] - s->sc[3], Y1 = Y0 + s->sc[3];
        if(X0 < x0) X0 = x0;
        if(Y0 < y0) Y0 = y0;
        if(X1 > x1) X1 = x1;
        if(Y1 > y1) Y1 = y1;
        if(X1 < X0) X1 = X0;
        if(Y1 < Y0) Y1 = Y0;
        w[0] = 1u << 31 | CLAMP(X0, target_w) | CLAMP(Y0, target_h) << 16;
        w[1] = CLAMP(X1, target_w) | CLAMP(Y1, target_h) << 16;
    }
    ctx(0x090, 2, w); ctx(0x094, 2, w);

    ctx1(0x08E, s->color_mask);
    ctx1(0x1E0, !s->blend ? 0 : s->src | s->eq << 5 | s->dst << 8 | s->srca << 16 | s->eq << 21
                                | s->dsta << 24 | 1u << 29 | 1u << 30);
    ctx1(0x200, s->depth_test ? 2 | s->depth_func << 4 | (s->depth_write ? 4 : 0) : 0);
    i = s->offset_factor != 0 || s->offset_units != 0;
    ctx1(0x205, s->cull | (i ? 3 << 11 : 0) | dernier << 19);       /* face avant : sens inverse des aiguilles */
    if(i) {
        w[0] = 0; w[1] = w[3] = f2u(s->offset_factor * 16); w[2] = w[4] = f2u(s->offset_units);
        ctx1(0x2DE, (uint32_t)(-23 & 0xFF) | 1 << 8);   /* profondeur en virgule flottante */
        ctx(0x2DF, 5, w);
    }

}

int gfxDraw(const GfxState *s, int prim, const GfxVertex *v, int count, const float mvp[16]) {
    size_t bytes = (size_t)count * sizeof(GfxVertex);
    uint32_t *d;
    uint64_t vtx;
    float *k;
    int i;

    if(count <= 0) return 0;
    if(actif != NULL && gfxReserve(0) != NULL) fixes();
    if(fix_mem != NULL && (const uint8_t *)v >= fix_mem && (const uint8_t *)v < fix_mem + FIX_BYTES) {
        if(gfxReserve(0) == NULL) return -1;
        vtx = (uint64_t)v;
    } else {
        if((const uint8_t *)v != dyn || !in_frame) {
            GfxVertex *to = gfxReserve(count);
            if(to == NULL) return -1;
            memcpy(to, v, bytes);
        }
        vtx = (uint64_t)dyn;
        dyn += ALIGN(bytes, 64);
    }

    /* descripteurs et constantes du vertex shader */
    d = (uint32_t *)dyn; dyn += 192;
    memcpy(d + 32, mvp, 64);
    bufferDesc(d, vtx, sizeof(GfxVertex), count, 13, 7);
    bufferDesc(d + 4, vtx + 12, sizeof(GfxVertex), count, 10, 0);
    bufferDesc(d + 8, vtx + 16, sizeof(GfxVertex), count, 11, 7);
    bufferDesc(d + 12, vtx + 24, sizeof(GfxVertex), count, 11, 7);
    bufferDesc(d + 16, (uint64_t)(d + 32), 16, 4, 14, 7);
    sh(0x4C, 2, (uint32_t[]){ (uint32_t)(uint64_t)d, (uint32_t)((uint64_t)d >> 32) });

    /* et du pixel shader */
    d = (uint32_t *)dyn; dyn += 192;
    for(i = 0; i < 2; i++) {
        uint32_t *f = d + 16 + 4 * i;
        int t = s->tex[i];
        textureDesc(d + 8 * i, t >= 0 && t <= SCREEN && textures[t].used ? t : 0);
        filtre(f, t, s->clamp[i][0], s->clamp[i][1], s->linear[i], s->reduit[i], s->mip[i]);
    }
    k = (float *)(d + 32);
    bufferDesc(d + 24, (uint64_t)k, 16, 4, 14, 7);
    k[0] = s->alpha_ref;
    memcpy(k + 1, s->fog, 16); memcpy(k + 5, s->fog_color, 12); memcpy(k + 8, s->mix, 16);
    memset(k + 12, 0, 16);
    sh(0x0C, 2, (uint32_t[]){ (uint32_t)(uint64_t)d, (uint32_t)((uint64_t)d >> 32) });

    etats(s, 0);

    *cmd++ = PKT3(0x79, 2); *cmd++ = 0x242; *cmd++ = prim;      /* VGT_PRIMITIVE_TYPE */
    *cmd++ = PKT3(0x2F, 1); *cmd++ = 1;                         /* une instance */
    *cmd++ = PKT3(0x2D, 2); *cmd++ = count; *cmd++ = 2;
    return 0;
}

/* ---- shaders traduits ---- */
struct GfxProg { GfxVertex *mem; uint64_t vs, ps; int nparam; uint32_t plat, attrs, texs; int mots_u, v1, p1, ena, abandon; };
GfxProg *gfxProgCreate(const GlslProgramme *p) {
    GfxProg *g = calloc(1, sizeof(*g));
    size_t a = ALIGN((size_t)p->vs.mots * 4 + 256, 256), n = a + (size_t)p->ps.mots * 4 + 512;      /* la puce lit un peu au-delà de la fin */
    uint8_t *m;
    int i;
    if(g == NULL) return NULL;
    if((g->mem = gfxFixedAlloc((int)((n + 255 + sizeof(GfxVertex)) / sizeof(GfxVertex)))) == NULL) { free(g); return NULL; }
    m = (uint8_t *)ALIGN((uint64_t)g->mem, 256);
    memset(m, 0, n);
    memcpy(m, p->vs.code, (size_t)p->vs.mots * 4); memcpy(m + a, p->ps.code, (size_t)p->ps.mots * 4);
    g->vs = (uint64_t)m; g->ps = g->vs + a;
    g->nparam = p->nparam; g->plat = p->plat; g->mots_u = p->mots_u; g->abandon = p->abandon;
#define RSRC1(c) (((c).vgpr - 1) / 4 | ((c).sgpr + 2 - 1) / 8 << 6 | 0xC0 << 12 | 1 << 21)
    g->v1 = RSRC1(p->vs) | 3 << 24;             /* avec le numéro de l'instance dans v3 */
    g->p1 = RSRC1(p->ps);
    g->ena = 2 | (p->coord ? 0xF << 8 : 0);
    for(i = 0; i < p->na; i++) g->attrs |= 1u << p->a[i].pos;
    g->texs = p->ns;
    code_neuf = 1;
    return g;
}
void gfxProgFree(GfxProg *g) {
    if(g == NULL) return;
    if(actif == g) actif = (const GfxProg *)-1;     /* à remettre au prochain dessin */
    gfxFixedFree(g->mem); free(g);
}
static void poser(const GfxProg *g) {
    uint32_t w[32];
    int i, n = g->nparam ? g->nparam : 1;
    if(actif == g) return;
    actif = g;
    sh(0x48, 2, (uint32_t[]){ (uint32_t)(g->vs >> 8), (uint32_t)(g->vs >> 40) });
    sh(0x4A, 2, (uint32_t[]){ g->v1, 2 << 1 });
    sh(0x08, 2, (uint32_t[]){ (uint32_t)(g->ps >> 8), (uint32_t)(g->ps >> 40) });
    sh(0x0A, 2, (uint32_t[]){ g->p1, 2 << 1 });
    ctx1(0x1B1, (n - 1) << 1); ctx1(0x1C3, 4);
    for(i = 0; i < n; i++) w[i] = i | (g->plat >> i & 1) << 10;
    ctx(0x191, n, w);
    ctx(0x1B3, 2, (uint32_t[]){ g->ena, g->ena });
    ctx1(0x1B6, g->nparam); ctx1(0x1B8, 0);
    ctx(0x1C4, 2, (uint32_t[]){ 0, 4 });
    ctx1(0x203, 0x10 | (g->abandon ? 1 << 6 : 0));
}
int gfxDrawProg(const GfxState *s, GfxProg *g, const GfxAttr *attr, const uint32_t *constantes, const GfxTexture *tex,
                int prim, int count, const void *index, int large) {
    static const uint32_t zero[4];
    uint32_t *d, i;
    if(count <= 0) return 0;
    if(gfxReserve(large == 2 ? count / 16 + 1 : 0) == NULL) return -1;
    if(index && large == 2) {       /* numéros sur 8 bits : cette puce ne les lit pas */
        uint16_t *o = (uint16_t *)dyn;
        for(i = 0; i < (uint32_t)count; i++) o[i] = ((const uint8_t *)index)[i];
        index = o; dyn += ALIGN((size_t)count * 2, 64);
    }
    if(code_neuf) {         /* écrits depuis le début de l'image */
        *cmd++ = PKT3(0x58, 6);
        *cmd++ = 1 << 27 | 1 << 29;
        *cmd++ = ~0u; *cmd++ = 0xFF; *cmd++ = 0; *cmd++ = 0; *cmd++ = 10;
        code_neuf = 0;
    }
    poser(g);
    d = (uint32_t *)dyn;
    dyn += ALIGN((GLSL_T_TEX(0) + 12 * g->texs) * 4, 64);
    memcpy(dyn, constantes ? constantes : zero, g->mots_u * 4);
    bufferDesc(d, (uint64_t)dyn, 16, (g->mots_u + 3) / 4, 14, 7);
    dyn += ALIGN(g->mots_u * 4, 64);
    for(i = 0; i < GLSL_MAXA; i++) if(g->attrs >> i & 1) {
        const GfxAttr *a = &attr[i];
        uint32_t *t = d + GLSL_T_ATTR(i);
        if(a->adr == NULL) { bufferDesc(t, (uint64_t)d, 4, 1 << 20, 10, 0); t[3] = (t[3] & ~0xFFFu) | 1 << 9; continue; }
        bufferDesc(t, (uint64_t)a->adr, a->pas, a->n, a->dfmt, a->nfmt);
        /* composantes absentes : 0, 0, 1 */
        if(a->taille < 4) t[3] = (t[3] & ~(7u << 9)) | 1 << 9;
        if(a->taille < 3) t[3] &= ~(7u << 6);
        if(a->taille < 2) t[3] &= ~(7u << 3);
    }
    for(i = 0; i < g->texs; i++) {
        uint32_t *t = d + GLSL_T_TEX(i);
        int id = tex[i].tex;
        textureDesc(t, id >= 0 && id <= SCREEN && textures[id].used ? id : 0);
        filtre(t + 8, id, tex[i].clamp[0], tex[i].clamp[1], tex[i].linear, tex[i].reduit, tex[i].mip);
    }
    sh(0x4C, 2, (uint32_t[]){ (uint32_t)(uint64_t)d, (uint32_t)((uint64_t)d >> 32) });
    sh(0x0C, 2, (uint32_t[]){ (uint32_t)(uint64_t)d, (uint32_t)((uint64_t)d >> 32) });
    etats(s, g->plat != 0);
    *cmd++ = PKT3(0x79, 2); *cmd++ = 0x242; *cmd++ = prim;
    *cmd++ = PKT3(0x2F, 1); *cmd++ = 1;
    if(index) {
        *cmd++ = PKT3(0x2A, 1); *cmd++ = large == 1;         /* INDEX_TYPE */
        *cmd++ = PKT3(0x27, 5); *cmd++ = count;                 /* DRAW_INDEX_2 */
        *cmd++ = (uint32_t)(uint64_t)index; *cmd++ = (uint32_t)((uint64_t)index >> 32);
        *cmd++ = count; *cmd++ = 0;
    } else { *cmd++ = PKT3(0x2D, 2); *cmd++ = count; *cmd++ = 2; }
    return 0;
}

/* Effacement : un rectangle qui passe toujours. */
void gfxClear(const GfxState *st, const float c[4], float z, int do_color, int do_depth) {
    static const float id[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    static const float xy[4][2] = {{-1,-1},{1,-1},{1,1},{-1,1}};
    GfxVertex q[4];
    GfxState s;
    int i, j;
    memset(q, 0, sizeof(q));
    for(i = 0; i < 4; i++) {
        q[i].x = xy[i][0]; q[i].y = xy[i][1]; q[i].z = z * 2 - 1;
        for(j = 0; j < 4; j++) q[i].c[j] = (uint8_t)((c[j] < 0 ? 0 : c[j] > 1 ? 1 : c[j]) * 255 + .5f);
    }
    gfxDefaults(&s);
    s.color_mask = do_color ? st->color_mask : 0;
    s.depth_test = do_depth && st->depth_write; s.depth_func = 7;
    s.decoupe = st->decoupe; memcpy(s.sc, st->sc, sizeof(s.sc));
    gfxDraw(&s, GFX_QUADS, q, 4, id);
}

/* Attend la fin du dessin en cours et vide les caches : ce qui vient d'être
 * dessiné devient lisible comme texture. */
static void drawnToReadable(void) {
    *cmd++ = PKT3(0x46, 1); *cmd++ = 0x10 | 4 << 8;             /* PS_PARTIAL_FLUSH */
    *cmd++ = PKT3(0x58, 6);
    *cmd++ = 1 << 6 | 1 << 22 | 1 << 23 | 1 << 25;
    *cmd++ = ~0u; *cmd++ = 0xFF; *cmd++ = 0; *cmd++ = 0; *cmd++ = 10;
}

/* Copie w x h pixels de l'image en cours, depuis (sx, sy) origine en bas à
 * gauche, vers la texture en (tx, ty). */
int gfxCopyToTex(int tex, int tx, int ty, int w, int h, int sx, int sy) {
    static const float id[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    static const float xy[4][2] = {{-1,-1},{1,-1},{1,1},{-1,1}};
    GfxVertex q[4];
    GfxState s;
    int i, rc;

    if(tex <= 0 || tex >= MAX_TEX || !textures[tex].used || tx < 0 || ty < 0
            || tx + w > textures[tex].w || ty + h > textures[tex].h) return -1;
    if(gfxReserve(4) == NULL) return -1;
    textures[SCREEN].mem = color[back]; textures[SCREEN].used = 1;
    textures[SCREEN].w = width; textures[SCREEN].h = height; textures[SCREEN].pitch = pitch;
    memset(q, 0, sizeof(q));
    for(i = 0; i < 4; i++) {
        q[i].x = xy[i][0]; q[i].y = xy[i][1];
        memset(q[i].c, 255, 4);
        q[i].u = (sx + (xy[i][0] > 0 ? w : 0)) / (float)width;
        /* le haut du dessin tombe sur la première ligne de la texture, qui est le bas en OpenGL */
        q[i].v = (height - sy - (xy[i][1] > 0 ? 0 : h)) / (float)height;
    }
    drawnToReadable();
    setTarget(textures[tex].mem, textures[tex].w, textures[tex].h, textures[tex].pitch, 0);
    gfxDefaults(&s);
    s.tex[0] = SCREEN; s.clamp[0][0] = s.clamp[0][1] = 1;
    s.vp[0] = tx; s.vp[1] = textures[tex].h - ty - h; s.vp[2] = w; s.vp[3] = h;
    rc = gfxDraw(&s, GFX_QUADS, q, 4, id);
    drawnToReadable();
    setTarget(color[back], width, height, pitch, 1);
    return rc;
}

int gfxImages(void) { return frame; }

/* Capture pour l'atelier : prise par gfxEnd quand l'image est finie et pas encore redessinée. */
static uint32_t *volatile capture;          /* où copier ; NULL : rien à faire */
static pthread_mutex_t capture_lock = PTHREAD_MUTEX_INITIALIZER, ask_lock = PTHREAD_MUTEX_INITIALIZER;

/* La mémoire du GPU se lit très lentement mot à mot : lecture par blocs de 16 octets. */
__attribute__((target("sse4.1"))) static void takeCapture(void) {
    int x, y;
    pthread_mutex_lock(&capture_lock);
    if(capture != NULL) {
        for(y = 0; y < height; y++) {
            __m128i *d = (__m128i *)(capture + y * width), *s = (__m128i *)(color[back] + (size_t)y * pitch * 4);
            for(x = 0; x < width / 4; x++) _mm_storeu_si128(d + x, _mm_stream_load_si128(s + x));
        }
        capture = NULL;
    }
    pthread_mutex_unlock(&capture_lock);
}

/* Copie à libérer, ou NULL si rien n'est dessiné pendant une seconde. */
uint32_t *gfxCapture(int *w, int *h) {
    uint32_t *c = NULL;
    int i;
    if(autre != NULL) return autre(w, h);
    pthread_mutex_lock(&ask_lock);
    if(frame > 0 && (c = malloc((size_t)width * height * 4)) != NULL) {
        *w = width; *h = height;
        capture = c;
        for(i = 0; i < 2000 && capture != NULL; i++) sceKernelUsleep(500);
        pthread_mutex_lock(&capture_lock);
        if(capture != NULL) { capture = NULL; free(c); c = NULL; }
        pthread_mutex_unlock(&capture_lock);
    }
    pthread_mutex_unlock(&ask_lock);
    return c;
}

/* où passe le temps, toutes les 60 images : si le fichier /data/mcps4/mesurer existe, relu à chaque fois (le partage peut l'avoir créé depuis) */
#define MESURER() (access("/data/mcps4/mesurer", 0) == 0)
uint64_t sceKernelGetProcessTime(void);
static uint64_t t_gpu, t_flip, t_from;
#define NOW() sceKernelGetProcessTime()
int gfxEnd(void) {
    uint64_t t0, t1, t2;
    void *dcb[1] = { cmd_base[back] }, *ccb[1] = { NULL };
    uint32_t dsize[1], csize[1] = { 0 };
    int rc, i;

    if(autre != NULL) {
        if(frame++ % 60 == 59) { t2 = NOW(); if(MESURER()) printf("gfx: image %.1f ms, Mesa\n", (t2 - t_from) / 60e3); t_from = t2; }
        return 0;
    }
    gfxBegin();
    /* vide les caches du GPU puis écrit 1 dans label */
    *cmd++ = PKT3(0x47, 5);
    *cmd++ = 0x14 | 5 << 8 | 1 << 16 | 1 << 17;
    *cmd++ = (uint32_t)(uint64_t)label[back];
    *cmd++ = (uint32_t)((uint64_t)label[back] >> 32) | 1 << 29;
    *cmd++ = 1; *cmd++ = 0;

    dsize[0] = (uint32_t)((cmd - cmd_base[back]) * 4);
    if((rc = sceGnmSubmitCommandBuffers(1, dcb, dsize, ccb, csize)) != 0) return rc;
    sceGnmSubmitDone();
    t0 = NOW();
    for(i = 0; *label[back] != 1; i++) {
        if(i == 150000) { printf("gfx: le GPU ne repond pas\n"); return -1; }
        sceKernelUsleep(100);
    }
    if(capture != NULL) takeCapture();
    t1 = NOW();
    /* on n'attend que si l'image précédente n'est pas encore à l'écran */
    while(sceVideoOutIsFlipPending(video) > 0) sceKernelUsleep(200);
    if((rc = sceVideoOutSubmitFlip(video, back, 1, frame)) != 0) return rc;
    t2 = NOW();
    t_gpu += t1 - t0; t_flip += t2 - t1;
    if(frame % 60 == 59) {
        if(MESURER()) printf("gfx: image %.1f ms, dont attente GPU %.1f, attente ecran %.1f ; %d Ko de sommets, %d Ko de commandes\n",
               (t2 - t_from) / 60e3, t_gpu / 60e3, t_flip / 60e3, (int)(dyn - dyn_base[back]) / 1024, dsize[0] / 1024);
        t_gpu = t_flip = 0; t_from = t2;
    }
    if(dropped) { printf("gfx: %d dessins perdus\n", dropped); dropped = 0; }
    frame++;
    in_frame = 0;
    for(i = 1; i < MAX_TEX; i++) if(textures[i].dying) texRelease(i);
    for(i = 0; i < fix_dying.n; i++) push(&fix_free[*(int *)((uint8_t *)fix_dying.p[i] - 64)], fix_dying.p[i]);
    fix_dying.n = 0;
    return 0;
}
