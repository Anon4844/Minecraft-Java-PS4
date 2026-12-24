/* Suite de calculs -> code machine GCN (gfx7). Encodages : documentation publique AMD « Sea Islands ».
 * Un nombre = un registre vectoriel ; un booléen = une paire de registres scalaires (un bit par sommet ou pixel).
 * Les instructions ne lisent qu'un seul registre scalaire ou nombre écrit en clair : les autres sont recopiés. */
#include <stdlib.h>
#include <string.h>
#include "interne.h"

static uint32_t *code; static int nmots_, cmots;
static void o(uint32_t w) {
    if(nmots_ == cmots) { uint32_t *c = realloc(code, 4 * (cmots = cmots ? cmots * 2 : 1024)); if(c == NULL) glErreur(0, "memoire pleine"); code = c; }
    code[nmots_++] = w;
}

/* ---- registres ---- */
static uint8_t vpris[256], attend[256], arendre[256], spris[104];
static int vmax, smax, attente, attente_s;
static int *reg, *fin;              /* registre et dernier usage de chaque calcul */
static int tmp[16], ntmp;
#define VCC 106
#define EXEC 126
#define M0 124

static void patienter(void) {       /* s_waitcnt 0 : mémoire et textures arrivées */
    int i;
    o(0xBF8C0000u); attente = attente_s = 0; memset(attend, 0, sizeof(attend));
    for(i = 0; i < 256; i++) if(arendre[i]) { arendre[i] = 0; vpris[i] = 0; }
}
static int vsuite(int n) {          /* n registres qui se suivent */
    int i, j, tour;
    for(tour = 0; tour < 2; tour++) {
        for(i = 0; i + n <= 256; i++) { for(j = 0; j < n && !vpris[i + j]; j++) ; if(j == n) break; i += j; }
        if(i + n <= 256) break;
        if(tour == 0) patienter();
    }
    if(tour == 2) glErreur(0, "shader trop complexe : plus de registres");
    for(j = 0; j < n; j++) { vpris[i + j] = 1; if(attend[i + j]) patienter(); }
    if(i + n > vmax) vmax = i + n;
    return i;
}
static int ssuite(int n) {
    int a = n >= 4 ? 4 : n, i, j;
    for(i = 0; i + n <= 104; i += a) { for(j = 0; j < n && !spris[i + j]; j++) ; if(j == n) break; }
    if(i + n > 104) return -1;
    for(j = 0; j < n; j++) spris[i + j] = 1;
    if(i + n > smax) smax = i + n;
    return i;
}
static int spaire(void) {           /* booléen : depuis le haut */
    int i;
    for(i = 102; i >= 0 && (spris[i] || spris[i + 1]); i -= 2) ;
    if(i < 0) glErreur(0, "shader trop complexe : trop de conditions");
    spris[i] = spris[i + 1] = 1;
    if(i + 2 > smax) smax = i + 2;
    return i;
}
static int vtmp(void) { int r = vsuite(1); tmp[ntmp++] = r; return r; }

/* ---- opérandes ---- */
typedef struct { int e; uint32_t lit; } Op;         /* e : code de la source ; 256+ : registre vectoriel ; 255 : nombre en clair */
static int court(uint32_t v) {
    static const uint32_t f[] = { 0x3f000000, 0xbf000000, 0x3f800000, 0xbf800000, 0x40000000, 0xc0000000, 0x40800000, 0xc0800000 };
    int i;
    if((int32_t)v >= 0 && v <= 64) return 128 + v;
    if((int32_t)v < 0 && (int32_t)v >= -16) return 192 - (int32_t)v;
    for(i = 0; i < 8; i++) if(v == f[i]) return 240 + i;
    return 255;
}
static Op op(int n) {
    Op x = { 0, 0 };
    if(calc[n].op == N_K) { x.lit = calc[n].imm; x.e = court(x.lit); return x; }
    if(calc[n].op == N_UNI && reg[n] >= 1000) { x.e = reg[n] - 1000; return x; }
    x.e = 256 + reg[n];
    if(attend[reg[n]]) patienter();
    return x;
}
#define ESTV(x) ((x).e >= 256)
#define ESTS(x) ((x).e >= 0 && (x).e < 128)
#define UNIQUE(x) (ESTS(x) || (x).e == 255)         /* compte pour la seule source scalaire permise */
static void avant(void) { if(attente_s) patienter(); }
static void vmov(int d, Op a) { avant(); o(0x7E000000u | d << 17 | 1 << 9 | a.e); if(a.e == 255) o(a.lit); }
static Op enV(Op a) { if(!ESTV(a)) { int r = vtmp(); vmov(r, a); a.e = 256 + r; } return a; }

/* Rend les opérandes qui ne servent plus, puis donne le registre du résultat. */
static void rendre(int i) {
    int k;
    for(k = 0; k < calc[i].n; k++) {
        int a = calc[i].a[k];
        if(fin[a] != i || calc[a].op == N_K || calc[a].op == N_TEX || reg[a] < 0 || reg[a] >= 1000 || calc[a].op == N_VID || calc[a].op == N_IID || calc[a].op == N_FRAGC) continue;
        if(glEstB(a)) spris[reg[a]] = spris[reg[a] + 1] = 0; else vpris[reg[a]] = 0;
    }
    while(ntmp) vpris[tmp[--ntmp]] = 0;
}
static int dest(int i) { rendre(i); return reg[i] = glEstB(i) ? spaire() : vsuite(1); }

static void v1(int c, int i) { Op a = op(calc[i].a[0]); int d; avant(); d = dest(i); o(0x7E000000u | d << 17 | c << 9 | a.e); if(a.e == 255) o(a.lit); }
static void vop3(uint32_t c, int i, Op a, Op b, Op x, uint32_t neg, int retenue) {
    int d, u;
    if(a.e == 255) a = enV(a);
    if(b.e == 255) b = enV(b);
    if(x.e == 255) x = enV(x);
    u = ESTS(a) ? a.e : -1;
    if(ESTS(b)) { if(u >= 0 && u != b.e) b = enV(b); else u = b.e; }
    if(ESTS(x)) { if(u >= 0 && u != x.e) x = enV(x); else u = x.e; }
    avant(); d = dest(i);
    o(0xD0000000u | c << 17 | (retenue ? VCC << 8 : 0) | d);
    o(a.e | b.e << 9 | (x.e < 0 ? 0 : (uint32_t)x.e << 18) | neg);
}
/* inverse : code de la même opération avec les opérandes échangés, ou -1 */
static void v2(int c, int inverse, int i, int retenue) {
    Op a = op(calc[i].a[0]), b = op(calc[i].a[1]), z = { -1, 0 };
    int d;
    if(!ESTV(b) && ESTV(a) && inverse >= 0) { Op t = a; a = b; b = t; c = inverse; }
    if(!ESTV(b)) {
        if(a.e != 255 && b.e != 255 && !(ESTS(a) && ESTS(b) && a.e != b.e)) { vop3(0x100 + c, i, a, b, z, 0, retenue); return; }
        b = enV(b);
    }
    avant(); d = dest(i);
    o((uint32_t)c << 25 | d << 17 | (b.e - 256) << 9 | a.e); if(a.e == 255) o(a.lit);
}
static void sop2(int c, int i) {
    int a = reg[calc[i].a[0]], b = reg[calc[i].a[1]], d = dest(i);
    o(0x80000000u | c << 23 | d << 16 | b << 8 | a);
}
static void sop1(int c, int d, int a) { o(0xBE800000u | d << 16 | c << 8 | a); }
static void smrd(int c, int d, int base, int dec) {
    if(dec > 255) { avant(); o(0xBE800000u | VCC << 16 | 3 << 8 | 255); o(dec * 4); o(0xC0000000u | c << 22 | d << 15 | (base / 2) << 9 | VCC); }
    else o(0xC0000000u | c << 22 | d << 15 | (base / 2) << 9 | 1 << 8 | dec);
    attente_s = 1;
}

/* ---- textures ---- */
static int st[GLSL_MAXS], scommun;      /* descripteurs gardés, ou -1 ; place partagée des autres */
static int enSuite(Op *x, int n) {      /* opérandes dans des registres qui se suivent */
    int i, r;
    for(i = 0; i < n && ESTV(x[i]) && x[i].e == x[0].e + i; i++) ;
    if(i == n) return x[0].e - 256;
    r = vsuite(n);
    for(i = 0; i < n; i++) { vmov(r + i, x[i]); tmp[ntmp++] = r + i; }
    return r;
}
static void texture(int i, const int *res) {
    Calc *c = &calc[i];
    int t = c->imm & 255, genre = c->imm >> 8 & 255, off = c->imm >> 16, s = st[t], masque = 0, n = 0, na = 0, k, a, d, code_;
    Op x[6];
    for(k = 0; k < 4; k++) if(res[k] >= 0) { masque |= 1 << k; n++; }
    if(off) { x[na].e = 255; x[na].lit = (off & 63) | (off >> 6 & 63) << 8; if(court(x[na].lit) != 255) x[na].e = court(x[na].lit); na++; }
    if(genre == TEX_BIAS) x[na++] = op(c->a[2]);
    x[na++] = op(c->a[0]);
    if(genre != TEX_SIZE) x[na++] = op(c->a[1]);
    if(genre == TEX_LOD) x[na++] = op(c->a[2]);
    code_ = genre == TEX_LOD ? 36 : genre == TEX_ZERO ? 39 : genre == TEX_BIAS ? 37 : genre == TEX_SIZE ? 14 : 32;
    if(off) code_ += 16;
    if(genre == TEX_FETCH) {
        code_ = 0;
        if(calc[c->a[2]].op != N_K || calc[c->a[2]].imm) { code_ = 1; x[na++] = op(c->a[2]); }
    }
    a = enSuite(x, na);
    if(s < 0) { avant(); smrd(3, s = scommun, 0, GLSL_T_TEX(t)); if(code_ >= 32) smrd(2, s + 8, 0, GLSL_T_TEX(t) + 8); }
    avant(); rendre(i); d = vsuite(n);
    o(0xF0000000u | code_ << 18 | masque << 8);
    o(a | d << 8 | (s / 4) << 16 | (code_ >= 32 ? (s / 4 + 2) << 21 : 0));
    for(k = n = 0; k < 4; k++) if(res[k] >= 0) { attend[d + n] = 1; reg[res[k]] = d + n++; }
    attente = 1;
}

static const struct { uint8_t vop1, vop2; int16_t inv; uint8_t cmp; } T[N_BNOT + 1] = {
    [N_FADD] = {0, 3, 3, 0}, [N_FSUB] = {0, 4, 5, 0}, [N_FMUL] = {0, 8, 8, 0}, [N_FMIN] = {0, 15, 15, 0}, [N_FMAX] = {0, 16, 16, 0},
    [N_FRCP] = {42}, [N_FRSQ] = {46}, [N_FSQRT] = {51}, [N_FFLOOR] = {36}, [N_FCEIL] = {34}, [N_FTRUNC] = {33}, [N_FRNDNE] = {35}, [N_FFRACT] = {32},
    [N_FEXP] = {37}, [N_FLOG] = {39}, [N_FSIN] = {53}, [N_FCOS] = {54}, [N_INOT] = {55}, [N_F2I] = {8}, [N_F2U] = {7}, [N_I2F] = {5}, [N_U2F] = {6},
    [N_IADD] = {0, 37, 37, 0}, [N_ISUB] = {0, 38, 39, 0}, [N_IAND] = {0, 27, 27, 0}, [N_IOR] = {0, 28, 28, 0}, [N_IXOR] = {0, 29, 29, 0},
    [N_ISHL] = {0, 25, 26, 0}, [N_ISHR] = {0, 23, 24, 0}, [N_USHR] = {0, 21, 22, 0},
    [N_IMIN] = {0, 17, 17, 0}, [N_IMAX] = {0, 18, 18, 0}, [N_UMIN] = {0, 19, 19, 0}, [N_UMAX] = {0, 20, 20, 0},
    [N_FLT] = {0, 0, 0, 1}, [N_FLE] = {0, 0, 0, 3}, [N_FEQ] = {0, 0, 0, 2}, [N_FNE] = {0, 0, 0, 13},
    [N_ILT] = {0, 0, 0, 0x81}, [N_ILE] = {0, 0, 0, 0x83}, [N_IEQ] = {0, 0, 0, 0x82}, [N_INE] = {0, 0, 0, 0x85}, [N_ULT] = {0, 0, 0, 0xC1}, [N_ULE] = {0, 0, 0, 0xC3},
};

static uint8_t *vu; static int *usages;
static void marquer(const Etage *e) {
    int i, k;
    memset(vu, 0, ncalc); memset(usages, 0, sizeof(int) * ncalc);
    for(i = 0; i < e->nsorties; i++) { vu[e->sorties[i]] = 1; usages[e->sorties[i]] += 2; }
    if(e->garde >= 0) { vu[e->garde] = 1; usages[e->garde] += 2; }
    for(i = ncalc - 1; i >= 0; i--) if(vu[i]) for(k = 0; k < calc[i].n; k++) { vu[calc[i].a[k]] = 1; usages[calc[i].a[k]]++; }
}
/* a*b+c en une instruction, sauf s'il faut pour cela recopier un opérande */
static void unir(void) {
    int i, k, q;
    for(i = 0; i < ncalc; i++) if(vu[i] && (calc[i].op == N_FADD || calc[i].op == N_FSUB)) for(k = 0; k < 2; k++) {
        int m = calc[i].a[k], x = calc[i].a[!k], t[3], u = -1, n = 0;
        if(calc[m].op != N_FMUL || usages[m] != 1) continue;
        t[0] = calc[m].a[0]; t[1] = calc[m].a[1]; t[2] = x;
        for(q = 0; q < 3; q++) if((calc[t[q]].op == N_UNI || (calc[t[q]].op == N_K && court(calc[t[q]].imm) == 255)) && t[q] != u) { u = t[q]; n++; }
        if(n > 1) continue;
        calc[i].imm = calc[i].op == N_FADD ? 0 : k == 0 ? 4u << 29 : 1u << 29;      /* signe changé */
        calc[i].op = N_FMAD; calc[i].n = 3; memcpy(calc[i].a, t, sizeof(t));
        break;
    }
}

void glGcn(const Etage *e, GlslCode *out) {
    int i, k, n, ps = e->etage == GLSL_PS, wqm = 0, coord = 0, iid = 0, nt = 0, sauve = -1;
    uint8_t tex[GLSL_MAXS] = {0}, *uni; int maxu = 0;
    int cst;
    memset(vpris, 0, sizeof(vpris)); memset(attend, 0, sizeof(attend)); memset(arendre, 0, sizeof(arendre)); memset(spris, 0, sizeof(spris));
    vmax = smax = attente = attente_s = ntmp = nmots_ = 0; code = NULL; cmots = 0;
    vu = glAlloc(ncalc); usages = glAlloc(sizeof(int) * ncalc); reg = glAlloc(sizeof(int) * ncalc); fin = glAlloc(sizeof(int) * ncalc);
    marquer(e); unir(); marquer(e);
    for(i = 0; i < ncalc; i++) { reg[i] = -1; fin[i] = -1; }
    for(i = 0; i < ncalc; i++) if(vu[i]) {
        for(k = 0; k < calc[i].n; k++) fin[calc[i].a[k]] = i;
        if(calc[i].op == N_UNI && (int)calc[i].imm >= maxu) maxu = calc[i].imm + 1;
        if(calc[i].op == N_TEX) { tex[calc[i].imm & 255] = 1; k = calc[i].imm >> 8 & 255; if(k == TEX_AUTO || k == TEX_BIAS) wqm = 1; }
        if(calc[i].op == N_FRAGC) coord = 1;
        if(calc[i].op == N_IID) iid = 1;
    }
    for(i = 0; i < e->nsorties; i++) fin[e->sorties[i]] = ncalc;
    if(e->garde >= 0) fin[e->garde] = ncalc;

    /* fixés par la puce au départ */
    for(i = 0; i < 4; i++) spris[i] = 1;
    smax = 4;
    k = ps ? (coord ? 6 : 2) : iid ? 4 : 1;
    memset(vpris, 1, k); vmax = k;
    o(0xBEEB03FFu); o(0);           /* longueur du code, pour ShadPS4 */
    if(ps) {
        sop1(3, M0, 2);             /* m0 = numéro du triangle, pour l'interpolation */
        if(wqm) { sauve = ssuite(2); sop1(4, sauve, EXEC); sop1(10, EXEC, EXEC); }
    }
    /* constantes : par paquets, tant qu'il reste de la place */
    if(maxu) {
        uni = glAlloc(maxu + 16); memset(uni, 0, maxu + 16);
        for(i = 0; i < ncalc; i++) if(vu[i] && calc[i].op == N_UNI) uni[calc[i].imm] = 1;
        cst = ssuite(4); smrd(2, cst, 0, GLSL_T_CONST); patienter();
        int *place = glAlloc(sizeof(int) * (maxu + 16));
        memset(place, -1, sizeof(int) * (maxu + 16));
        for(i = 0; i < maxu; i++) if(uni[i]) {
            int t, r, s;
            for(t = 4; t > 0; t--) { for(k = n = 0; k < 1 << t; k++) n += i + k < maxu && uni[i + k]; if(n > 1 << (t - 1)) break; }
            for(k = n = 0; k < 104; k++) n += spris[k];
            if(n + (1 << t) > 72 || (r = ssuite(1 << t)) < 0) break;
            s = i; smrd(8 + t, r, cst, i);
            for(k = 0; k < 1 << t; k++) place[s + k] = r + k;
            i += (1 << t) - 1;
        }
        for(i = 0; i < ncalc; i++) if(vu[i] && calc[i].op == N_UNI && place[calc[i].imm] >= 0) reg[i] = 1000 + place[calc[i].imm];
    } else cst = 0;
    for(i = 0; i < GLSL_MAXS; i++) { st[i] = -1; nt += tex[i]; }
    scommun = -1;
    for(i = 0; i < GLSL_MAXS; i++) if(tex[i]) {
        for(k = n = 0; k < 104; k++) n += spris[k];
        if(n + 12 * (nt > 1 ? 2 : 1) > 88) { if((scommun = ssuite(12)) < 0) glErreur(0, "trop de constantes et de textures"); break; }
        if((st[i] = ssuite(12)) < 0) glErreur(0, "trop de constantes et de textures");
        nt--; smrd(3, st[i], 0, GLSL_T_TEX(i)); smrd(2, st[i] + 8, 0, GLSL_T_TEX(i) + 8);
    }

    for(i = 0; i < ncalc; i++) if(vu[i] && reg[i] < 0) {
        const Calc c = calc[i];
        Op z = { -1, 0 };         /* pas d'opérande */
        switch(c.op) {
            case N_K: case N_TEXR: break;
            case N_BK: if(fin[i] >= 0) { avant(); reg[i] = spaire(); sop1(4, reg[i], c.imm ? 193 : 128); } break;
            case N_UNI: avant(); smrd(8, VCC, cst, c.imm); patienter(); reg[i] = vsuite(1); z.e = VCC; vmov(reg[i], z); break;
            case N_VID: reg[i] = 0; break;
            case N_IID: reg[i] = 3; break;
            case N_FRAGC: reg[i] = 2 + c.imm; break;
            case N_ATTR: {
                int loc = c.imm >> 2, m = 0, d, s;
                for(k = 0; k < ncalc; k++) if(vu[k] && calc[k].op == N_ATTR && (int)calc[k].imm >> 2 == loc && (int)(calc[k].imm & 3) >= m) m = (calc[k].imm & 3) + 1;
                if((s = ssuite(4)) < 0) glErreur(0, "trop de constantes et d'attributs");
                avant(); smrd(2, s, 0, GLSL_T_ATTR(loc)); patienter();
                d = vsuite(m);
                o(0xE0000000u | 1 << 13 | (m - 1) << 18); o(0 | d << 8 | (s / 4) << 16 | 0x80000000u);
                for(k = 0; k < m; k++) { attend[d + k] = arendre[d + k] = 1; }
                for(k = 0; k < ncalc; k++) if(vu[k] && calc[k].op == N_ATTR && (int)calc[k].imm >> 2 == loc) { reg[k] = d + (calc[k].imm & 3); arendre[reg[k]] = 0; }
                for(k = 0; k < 4; k++) spris[s + k] = 0;
                attente = 1;
                break;
            }
            case N_VARY: {
                uint32_t a = (c.imm >> 2 & 63) << 10 | (c.imm & 3) << 8; int d;
                avant(); d = reg[i] = vsuite(1);
                if(c.imm & 4096) o(0xC8000000u | d << 18 | 2 << 16 | a | 2);
                else { o(0xC8000000u | d << 18 | a | 0); o(0xC8000000u | d << 18 | 1 << 16 | a | 1); }
                break;
            }
            case N_TEX: {
                int res[4] = { -1, -1, -1, -1 };
                for(k = i + 1; k < ncalc; k++) if(vu[k] && calc[k].op == N_TEXR && calc[k].a[0] == i) res[calc[k].imm] = k;
                texture(i, res);
                break;
            }
            case N_FMAD: vop3(0x141, i, op(c.a[0]), op(c.a[1]), op(c.a[2]), c.imm, 0); break;
            case N_IMUL: vop3(0x16B, i, op(c.a[0]), op(c.a[1]), z, 0, 0); break;
            case N_FNEG: case N_FABS: {
                Op a = enV(op(c.a[0])); int d;
                avant(); d = dest(i);
                o((c.op == N_FNEG ? 29u : 27u) << 25 | d << 17 | (a.e - 256) << 9 | 255); o(c.op == N_FNEG ? 0x80000000u : 0x7fffffffu);
                break;
            }
            case N_SEL: {
                Op a = op(c.a[2]), b = op(c.a[1]); int s = reg[c.a[0]], d;
                if(UNIQUE(a)) a = enV(a);
                if(UNIQUE(b)) b = enV(b);
                avant(); d = dest(i);
                o(0xD0000000u | 0x100 << 17 | d); o(a.e | b.e << 9 | s << 18);
                break;
            }
            case N_BAND: sop2(15, i); break;
            case N_BOR: sop2(17, i); break;
            case N_BXOR: sop2(19, i); break;
            case N_BNOT: { int a = reg[c.a[0]], d = dest(i); sop1(8, d, a); break; }
            default:
                if(T[c.op].vop1) v1(T[c.op].vop1, i);
                else if(T[c.op].vop2) v2(T[c.op].vop2, T[c.op].inv, i, c.op == N_IADD || c.op == N_ISUB);
                else if(T[c.op].cmp) vop3(T[c.op].cmp, i, op(c.a[0]), op(c.a[1]), z, 0, 0);
                else glErreur(0, "calcul %d inconnu", c.op);
        }
    }

    if(ps) {
        Op x[4]; int a, b;
        for(i = 0; i < 4; i++) x[i] = op(e->sorties[i]);
        x[1] = enV(x[1]); x[3] = enV(x[3]);
        a = vsuite(1); avant(); o(47u << 25 | a << 17 | (x[1].e - 256) << 9 | x[0].e); if(x[0].e == 255) o(x[0].lit);
        b = vsuite(1); o(47u << 25 | b << 17 | (x[3].e - 256) << 9 | x[2].e); if(x[2].e == 255) o(x[2].lit);
        if(sauve >= 0) sop1(4, EXEC, sauve);
        if(e->garde >= 0) o(0x80000000u | 15 << 23 | EXEC << 16 | reg[e->garde] << 8 | EXEC);
        o(0xF8001C0Fu); o(a | b << 8);        /* mrt0, demi-précision : deux registres seulement */
    } else for(k = 0; k < e->nsorties; k += 4) {
        Op x[4];
        for(i = 0; i < 4; i++) x[i] = enV(op(e->sorties[k + i]));
        avant();
        o(0xF800000Fu | (k == 0 ? 12 << 4 | 1 << 11 : (32 + k / 4 - 1) << 4));
        o((x[0].e & 255) | (x[1].e & 255) << 8 | (x[2].e & 255) << 16 | (uint32_t)(x[3].e & 255) << 24);
        ntmp = 0;                   /* encore lus par l'envoi : pas de réemploi */
    }
    o(0xBF810000u);
    while(nmots_ & 1) o(0xBF800000u);
    {   /* repère « OrbShdr » que ShadPS4 cherche après le code */
        uint32_t len = nmots_ * 4, h = 2166136261u & 0xffffffffu; const uint8_t *b;
        code[1] = len / 8 - 1;
        for(b = (uint8_t *)code, i = 0; i < (int)len; i++) h = (h * 33 + b[i]) & 0x7fffffff;
        o(0x5362724Fu); o(0x07726468u); o((ps ? 1 : 2) << 2 | len << 8); o(0); o(h); o(0); o(h);
    }
    out->code = code; out->mots = nmots_; out->vgpr = vmax < 4 ? 4 : vmax; out->sgpr = smax;
}
