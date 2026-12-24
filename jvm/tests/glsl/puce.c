/* Puce graphique simulée : exécute le code produit pour un seul sommet ou pixel. Décodage écrit à part du traducteur,
 * d'après la documentation AMD ; s'arrête sur toute instruction inconnue ou lecture trop hâtive d'une donnée en attente. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "puce.h"
static uint32_t S[128], V[256]; static uint8_t att[256], atts[128]; static int exec_, vcc;
static float uf(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static uint32_t fu(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
#define MORT(...) do { printf("PUCE : " __VA_ARGS__); printf(" (mot %d : %08x)\n", (int)(p - code), *p); exit(3); } while(0)
static const uint32_t *code, *p;
static uint32_t src(int e, uint32_t lit) {
    static const float f[] = { .5f, -.5f, 1, -1, 2, -2, 4, -4 };
    if(e >= 256) { if(att[e - 256]) MORT("lecture de v%d avant l'attente", e - 256); return V[e - 256]; }
    if(e < 104) { if(atts[e]) MORT("lecture de s%d avant l'attente", e); return S[e]; }
    if(e == 106) return S[106];
    if(e == 126) return exec_;
    if(e >= 128 && e <= 192) return e - 128;
    if(e > 192 && e <= 208) return 192 - e;
    if(e >= 240 && e < 248) return fu(f[e - 240]);
    if(e == 255) return lit;
    MORT("source %d", e);
}
static void ecv(int d, uint32_t x) { if(exec_) V[d] = x; att[d] = 0; }
static uint32_t alu2(int op, uint32_t a, uint32_t b, int c) {
    float x = uf(a), y = uf(b);
    switch(op) {
        case 0: return c ? b : a;
        case 3: return fu(x + y); case 4: return fu(x - y); case 5: return fu(y - x); case 8: return fu(x * y);
        case 15: return fu(fminf(x, y)); case 16: return fu(fmaxf(x, y));
        case 17: return (int)a < (int)b ? a : b; case 18: return (int)a > (int)b ? a : b; case 19: return a < b ? a : b; case 20: return a > b ? a : b;
        case 21: return a >> (b & 31); case 22: return b >> (a & 31); case 23: return (int)a >> (b & 31); case 24: return (int)b >> (a & 31);
        case 25: return a << (b & 31); case 26: return b << (a & 31); case 27: return a & b; case 28: return a | b; case 29: return a ^ b;
        case 37: return a + b; case 38: return a - b; case 39: return b - a;
    }
    MORT("VOP2 %d", op);
}
static int comp(int op, uint32_t a, uint32_t b) {
    float x = uf(a), y = uf(b);
    switch(op) {
        case 1: return x < y; case 2: return x == y; case 3: return x <= y; case 4: return x > y; case 6: return x >= y; case 13: return !(x == y);
        case 0x81: return (int)a < (int)b; case 0x82: return a == b; case 0x83: return (int)a <= (int)b; case 0x85: return a != b;
        case 0xC1: return a < b; case 0xC3: return a <= b;
    }
    MORT("comparaison %d", op);
}
static float interp(const Puce *k, int attr, int ch, int plat) { return plat ? k->plat[attr][ch] : k->passe[attr][ch]; }
void puce(const uint32_t *c, Puce *k) {
    int i, fini = 0;
    float inter[256];
    code = c; memset(S, 0xcd, sizeof(S)); memset(V, 0xcd, sizeof(V)); memset(att, 0, sizeof(att)); memset(atts, 0, sizeof(atts));
    exec_ = 1; vcc = 0; (void)vcc; S[0] = 0; S[1] = 0; S[2] = 7;
    memcpy(V, k->v0, sizeof(k->v0));
    k->garde = -1; k->instr = 0;
    for(p = c; !fini; k->instr++) {
        uint32_t w = *p, x = p[1];
        if(w >> 26 == 0x34) {           /* VOP3 (110100) */
            int op = w >> 17 & 511, d = w & 255, a = x & 511, b = x >> 9 & 511, e = x >> 18 & 511, n = x >> 29, s[3], ns = 0, j; uint32_t A, B, C, r;
            int os[3] = { a, b, e };
            for(j = 0; j < (op == 0x141 || op == 0x100 ? 3 : 2); j++) { if(os[j] == 255) MORT("nombre en clair dans VOP3"); if(os[j] < 128) { for(i = 0; i < ns && s[i] != os[j]; i++) ; if(i == ns) s[ns++] = os[j]; } }
            A = src(a, 0); B = src(b, 0); C = op == 0x141 || op == 0x100 ? src(e, 0) : 0;
            if(op != 0x141 && op != 0x100 && e) MORT("troisieme source");
            if(ns > 1) MORT("deux sources scalaires");
            if(n & 1) A ^= 1u << 31; if(n & 2) B ^= 1u << 31; if(n & 4) C ^= 1u << 31;
            p += 2;
            if(op < 0x100) { S[d] = exec_ && comp(op, A, B); S[d + 1] = 0; atts[d] = 0; continue; }
            if(op == 0x141) r = fu(uf(A) * uf(B) + uf(C)); else if(op == 0x16B) r = A * B; else if(op < 0x140) r = alu2(op - 0x100, A, B, C & 1); else MORT("VOP3 %x", op);
            ecv(d, r);
        } else if(w >> 31 == 0) {
            int op = w >> 25, d = w >> 17 & 255, b = w >> 9 & 255, a = w & 511; uint32_t A; float f;
            A = src(a, x);
            if(op == 63) {
                f = uf(A);
                switch(b) {
                    case 1: break; case 5: A = fu((int)A); break; case 6: A = fu(A); break;
                    case 7: A = !(f > 0) ? 0 : f >= 4294967296.f ? ~0u : (uint32_t)f; break; case 8: A = f != f ? 0 : f >= 2147483648.f ? 0x7fffffff : f < -2147483648.f ? 0x80000000u : (uint32_t)(int)f; break;
                    case 32: A = fu(f - floorf(f)); break; case 33: A = fu(truncf(f)); break; case 34: A = fu(ceilf(f)); break; case 35: A = fu(rintf(f)); break; case 36: A = fu(floorf(f)); break;
                    case 37: A = fu(exp2f(f)); break; case 39: A = fu(log2f(f)); break; case 42: A = fu(1 / f); break; case 46: A = fu(1 / sqrtf(f)); break; case 51: A = fu(sqrtf(f)); break;
                    case 53: A = fu(sinf(f * 6.283185307f)); break; case 54: A = fu(cosf(f * 6.283185307f)); break; case 55: A = ~A; break;
                    default: MORT("VOP1 %d", b);
                }
                ecv(d, A);
            } else if(op == 47) { k->demi[d][0] = uf(A); k->demi[d][1] = uf(src(256 + b, 0)); ecv(d, 0); }
            else if(op == 62) MORT("VOPC court"); else ecv(d, alu2(op, A, src(256 + b, 0), 0));
            p += a == 255 ? 2 : 1;
        } else if(w >> 27 == 0x18) {    /* SMRD */
            int op = w >> 22 & 31, d = w >> 15 & 127, base = (w >> 9 & 63) * 2, n = 1 << (op & 7), off = w & 255;
            if(!(w >> 8 & 1)) off = src(off, 0) / 4;
            for(i = 0; i < n; i++) {
                if(op < 8) { if(base) MORT("table"); S[d + i] = off + i == GLSL_T_CONST ? 0xC0C0 : off >= GLSL_T_TEX(0) ? 0x7E000000u | (off - 68) / 12 << 8 | ((off - 68) % 12 + i) : 0xA7000000u | (off - 4) / 4; }
                else { if(atts[base]) MORT("descripteur en attente"); if(S[base] != 0xC0C0) MORT("constantes : mauvais descripteur"); S[d + i] = off + i < k->nu ? fu(k->u[off + i]) : 0; }
                atts[d + i] = 1;
            }
            if((n >= 4 && d % 4) || (n == 2 && d % 2)) MORT("registre mal aligne");
            p++;
        } else if(w >> 23 == 0x17F) { int op = w >> 16 & 127; if(op == 1) fini = 1; else if(op == 12) { memset(att, 0, sizeof(att)); memset(atts, 0, sizeof(atts)); } else if(op) MORT("SOPP %d", op); p++; }
        else if(w >> 23 == 0x17D) {     /* SOP1 */
            int op = w >> 8 & 255, d = w >> 16 & 127, a = w & 255; uint32_t A = src(a, x);
            if(op == 3) { if(d < 104 || d == 106) S[d] = A; else if(d != 124 && d != 107) MORT("s_mov %d", d); }
            else { A &= 1; if(op == 8) A ^= 1; else if(op != 4 && op != 10) MORT("SOP1 %d", op); if(d == 126) exec_ = A; else S[d] = A; }
            p += a == 255 ? 2 : 1;
        } else if(w >> 30 == 2) {
            int op = w >> 23 & 127, d = w >> 16 & 127; uint32_t A = src(w & 255, 0) & 1, B = src(w >> 8 & 255, 0) & 1;
            A = op == 15 ? A & B : op == 17 ? A | B : op == 19 ? A ^ B : 9; if(A == 9) MORT("SOP2 %d", op);
            if(d == 126) { exec_ = A; k->garde = A; } else S[d] = A;
            p++;
        } else if(w >> 26 == 0x32) {    /* VINTRP */
            int d = w >> 18 & 255, op = w >> 16 & 3, a = w >> 10 & 63, ch = w >> 8 & 3, s = w & 255;
            if(op == 0) { if(s) MORT("interp"); inter[d] = 1; } else if(op == 1) { if(s != 1 || inter[d] != 1) MORT("interp p2"); inter[d] = 0; ecv(d, fu(interp(k, a, ch, 0))); } else { if(s != 2) MORT("interp mov"); ecv(d, fu(interp(k, a, ch, 1))); }
            p++;
        } else if(w >> 26 == 0x3C) {    /* MIMG */
            int op = w >> 18 & 127, m = w >> 8 & 15, a = x & 255, d = x >> 8 & 255, t = (x >> 16 & 31) * 4, sm = (x >> 21 & 31) * 4, q = 0, off = 0; float r[4]; uint32_t ri[4]; int tx;
            if(atts[t] || (op >= 32 && atts[sm])) MORT("texture : descripteur en attente");
            tx = S[t] >> 8 & 0xffff; if((S[t] & 255) || (op >= 32 && S[sm] != S[t] + 8)) MORT("texture : mauvais descripteur");
            if(op >= 48) { off = src(256 + a++, 0); op -= 16; }
            memset(r, 0, sizeof(r));
            if(op == 14) { ri[0] = 64; ri[1] = 32; }
            else if(op < 2) { r[0] = (int)src(256 + a, 0); r[1] = (int)src(257 + a, 0); r[2] = op ? (int)src(258 + a, 0) : 0; r[3] = tx; }
            else { if(op == 37) r[2] = 100 + uf(src(256 + a++, 0)); r[0] = uf(src(256 + a, 0)) + (off & 63 ? ((int)((off & 63u) << 26) >> 26) / 64.f : 0); r[1] = uf(src(257 + a, 0)) + ((int)((off >> 8 & 63u) << 26) >> 26) / 32.f; if(op == 36) r[2] = 10 + uf(src(258 + a, 0)); else if(op == 39) r[2] = 10; else if(op != 32 && op != 37) MORT("MIMG %d", op); r[3] = tx; }
            for(i = 0; i < 4; i++) if(m >> i & 1) { ecv(d + q, op == 14 ? ri[i] : fu(r[i])); att[d + q++] = 1; }
            p += 2;
        } else if(w >> 26 == 0x38) {    /* MUBUF, lecture mise en forme */
            int n = (w >> 18 & 127) + 1, a = x & 255, d = x >> 8 & 255, t = (x >> 16 & 31) * 4;
            if(n > 4 || !(w >> 13 & 1) || x >> 24 != 128 || a || atts[t] || S[t] >> 24 != 0xA7) MORT("MUBUF");
            for(i = 0; i < n; i++) { ecv(d + i, k->attr[S[t] & 15][i]); att[d + i] = 1; }
            p += 2;
        } else if(w >> 26 == 0x3E) {
            int t = w >> 4 & 63;
            for(i = 0; i < 4; i++) { int r = x >> 8 * i & 255; if(w >> 10 & 1) { if(i < 2) { k->sortie[0][i * 2] = k->demi[x >> 8 * i & 255][0]; k->sortie[0][i * 2 + 1] = k->demi[x >> 8 * i & 255][1]; } } else { uint32_t v = src(256 + r, 0); memcpy(&k->sortie[t == 12 ? 0 : t - 31][i], &v, 4); } }
            p += 2;
        } else MORT("instruction inconnue");
        if(p - c > 100000) MORT("sans fin");
    }
}
