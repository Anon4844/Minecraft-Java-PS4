/* GLSL : l'arbre est exécuté une fois « à blanc ». Chaque nombre devient un calcul (calc[]) ; un if calcule ses deux
 * côtés puis choisit, une boucle est déroulée. Il ne reste ni fonction, ni variable, ni saut. */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interne.h"

/* ---- mémoire et erreurs ---- */
typedef struct Bloc { struct Bloc *next; } Bloc;
static Bloc *blocs; static char *libre; static size_t reste;
static void *retour[5];
static char *journal; static int njournal;
void *glAlloc(size_t n) {
    void *p;
    n = (n + 15) & ~(size_t)15;
    if(n > reste) {
        size_t t = n > 65536 ? n : 65536;
        Bloc *b = malloc(t + 16);
        if(b == NULL) glErreur(0, "memoire pleine");
        b->next = blocs; blocs = b; libre = (char *)b + 16; reste = t;
    }
    p = libre; libre += n; reste -= n;
    return p;
}
static void toutRendre(void) { while(blocs) { Bloc *b = blocs->next; free(blocs); blocs = b; } reste = 0; }
void glAvis(const char *fmt, ...) {
    va_list a;
    int n = strlen(journal);
    if(n >= njournal - 2) return;
    va_start(a, fmt); vsnprintf(journal + n, njournal - n, fmt, a); va_end(a);
}
static int trop_gros;
void glErreur(int line, const char *fmt, ...) {
    va_list a;
    int n = strlen(journal);
    if(n < njournal) n += snprintf(journal + n, njournal - n, "0:%d: ", line);
    va_start(a, fmt); if(n < njournal) vsnprintf(journal + n, njournal - n, fmt, a); va_end(a);
    if(strstr(fmt, "trop complexe")) trop_gros = 1;
    __builtin_longjmp(retour, 1);
}

/* ---- calculs ---- */
Calc *calc; int ncalc;
static int ccap, *table, tcap;
static float kf(int n) { float f; memcpy(&f, &calc[n].imm, 4); return f; }
static uint32_t fk(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
int glEstB(int n) { return calc[n].op == N_BK || calc[n].op >= N_FLT; }
#define K(n) (calc[n].op == N_K)
#define KB(n) (calc[n].op == N_BK)
static unsigned hache(const Calc *c) {
    unsigned h = c->op * 31 + c->imm; int i;
    for(i = 0; i < 5; i++) h = h * 16777619u ^ (unsigned)c->a[i];
    return h ^ h >> 15;
}
static int range(const Calc *c) {
    unsigned h;
    int i;
    if(ncalc * 2 >= tcap) {
        table = realloc(table, sizeof(int) * (tcap = tcap ? tcap * 2 : 8192));
        if(table == NULL) glErreur(0, "memoire pleine");
        memset(table, -1, sizeof(int) * tcap);
        for(i = 0; i < ncalc; i++) { for(h = hache(&calc[i]); table[h & (tcap - 1)] >= 0; h++) ; table[h & (tcap - 1)] = i; }
    }
    for(h = hache(c); (i = table[h & (tcap - 1)]) >= 0; h++) if(!memcmp(&calc[i], c, sizeof(*c))) return i;
    if(ncalc >= 60000) glErreur(0, "shader trop long");
    if(ncalc == ccap && (calc = realloc(calc, sizeof(Calc) * (ccap = ccap ? ccap * 2 : 4096))) == NULL) glErreur(0, "memoire pleine");
    calc[ncalc] = *c;
    table[h & (tcap - 1)] = ncalc;
    return ncalc++;
}
static int brut(int op, int a, int b, int c, uint32_t imm) {
    Calc x;
    memset(&x, 0, sizeof(x));
    x.op = op; x.imm = imm; x.a[0] = a; x.a[1] = b; x.a[2] = c; x.a[3] = x.a[4] = -1;
    x.n = a < 0 ? 0 : b < 0 ? 1 : c < 0 ? 2 : 3;
    return range(&x);
}
#define KF(f) brut(N_K, -1, -1, -1, fk(f))
#define KI(i) brut(N_K, -1, -1, -1, (uint32_t)(i))
#define BK(b) brut(N_BK, -1, -1, -1, (b) != 0)
#define N1(op, a) glN(op, a, -1, -1, 0)
#define N2(op, a, b) glN(op, a, b, -1, 0)
#define N3(op, a, b, c) glN(op, a, b, c, 0)

int glN(int op, int a, int b, int c, uint32_t imm) {
    if(op == N_SEL) {
        if(KB(a)) return calc[a].imm ? b : c;
        if(b == c) return b;
        if(glEstB(b)) return N2(N_BOR, N2(N_BAND, a, b), N2(N_BAND, N1(N_BNOT, a), c));
        return brut(op, a, b, c, 0);
    }
    if(op >= N_BAND && op <= N_BNOT) {
        if(op == N_BNOT) return KB(a) ? BK(!calc[a].imm) : calc[a].op == N_BNOT ? calc[a].a[0] : brut(op, a, -1, -1, 0);
        if(KB(a)) { int t = a; a = b; b = t; }
        if(KB(a)) return BK(op == N_BAND ? calc[a].imm & calc[b].imm : op == N_BOR ? calc[a].imm | calc[b].imm : calc[a].imm ^ calc[b].imm);
        if(KB(b)) return op == N_BAND ? (calc[b].imm ? a : b) : op == N_BOR ? (calc[b].imm ? b : a) : calc[b].imm ? N1(N_BNOT, a) : a;
        if(a == b) return op == N_BXOR ? BK(0) : a;
        if(a > b) { int t = a; a = b; b = t; }
        return brut(op, a, b, -1, 0);
    }
    if(op >= N_FADD && K(a) && (b < 0 || K(b)) && c < 0) {
        float x = kf(a), y = b < 0 ? 0 : kf(b);
        int32_t i = calc[a].imm, j = b < 0 ? 0 : calc[b].imm;
        uint32_t u = i, v = j;
        switch(op) {
            case N_FADD: return KF(x + y); case N_FSUB: return KF(x - y); case N_FMUL: return KF(x * y);
            case N_FMIN: return KF(fminf(x, y)); case N_FMAX: return KF(fmaxf(x, y)); case N_FRCP: return KF(1 / x); case N_FRSQ: return KF(1 / sqrtf(x));
            case N_FSQRT: return KF(sqrtf(x)); case N_FFLOOR: return KF(floorf(x)); case N_FCEIL: return KF(ceilf(x)); case N_FTRUNC: return KF(truncf(x));
            case N_FRNDNE: return KF(rintf(x)); case N_FFRACT: return KF(x - floorf(x)); case N_FEXP: return KF(exp2f(x)); case N_FLOG: return KF(log2f(x));
            case N_FSIN: return KF(sinf(x * 6.28318530718f)); case N_FCOS: return KF(cosf(x * 6.28318530718f));
            case N_FNEG: return KI(u ^ 0x80000000u); case N_FABS: return KI(u & 0x7fffffffu);
            case N_IADD: return KI(u + v); case N_ISUB: return KI(u - v); case N_IMUL: return KI(u * v); case N_IAND: return KI(u & v); case N_IOR: return KI(u | v);
            case N_IXOR: return KI(u ^ v); case N_INOT: return KI(~u); case N_ISHL: return KI(u << (v & 31)); case N_ISHR: return KI(i >> (v & 31)); case N_USHR: return KI(u >> (v & 31));
            case N_IMIN: return KI(i < j ? i : j); case N_IMAX: return KI(i > j ? i : j); case N_UMIN: return KI(u < v ? u : v); case N_UMAX: return KI(u > v ? u : v);
            case N_F2I: return KI(!(x > -2147483648.f) ? (x != x ? 0 : INT32_MIN) : x >= 2147483648.f ? INT32_MAX : (int32_t)x);
            case N_F2U: return KI(!(x > 0) ? 0 : x >= 4294967296.f ? 0xffffffffu : (uint32_t)x);
            case N_I2F: return KF((float)i); case N_U2F: return KF((float)u);
            case N_FLT: return BK(x < y); case N_FLE: return BK(x <= y); case N_FEQ: return BK(x == y); case N_FNE: return BK(x != y);
            case N_ILT: return BK(i < j); case N_ILE: return BK(i <= j); case N_IEQ: return BK(i == j); case N_INE: return BK(i != j); case N_ULT: return BK(u < v); case N_ULE: return BK(u <= v);
        }
    }
    switch(op) {
        case N_FADD: case N_FMUL: case N_FMIN: case N_FMAX: case N_IADD: case N_IMUL: case N_IAND: case N_IOR: case N_IXOR: case N_IMIN: case N_IMAX: case N_UMIN: case N_UMAX:
        case N_FEQ: case N_FNE: case N_IEQ: case N_INE:
            if(K(a) || (!K(b) && a > b)) { int t = a; a = b; b = t; }       /* le nombre connu en second */
    }
    if(b >= 0 && K(b)) {
        float y = kf(b); uint32_t v = calc[b].imm;
        if((op == N_FADD || op == N_FSUB) && y == 0) return a;
        if(op == N_FMUL) { if(y == 1) return a; if(y == 0) return KF(0); if(y == -1) return N1(N_FNEG, a); }
        if((op == N_IADD || op == N_ISUB || op == N_IOR || op == N_IXOR || op == N_ISHL || op == N_ISHR || op == N_USHR) && v == 0) return a;
        if(op == N_IMUL) { if(v == 1) return a; if(v == 0) return KI(0); if((v & (v - 1)) == 0) return N2(N_ISHL, a, KI(__builtin_ctz(v))); }
        if(op == N_IAND && v == 0) return KI(0);
    }
    if(op == N_FSUB && K(a) && kf(a) == 0) return N1(N_FNEG, b);
    if(op == N_FADD && calc[b].op == N_FNEG) return N2(N_FSUB, a, calc[b].a[0]);
    if(op == N_FADD && calc[a].op == N_FNEG) return N2(N_FSUB, b, calc[a].a[0]);
    if(op == N_FSUB && calc[b].op == N_FNEG) return N2(N_FADD, a, calc[b].a[0]);
    if(op == N_FNEG && calc[a].op == N_FNEG) return calc[a].a[0];
    if(op == N_FABS && (calc[a].op == N_FNEG || calc[a].op == N_FABS)) return N1(N_FABS, calc[a].a[0]);
    if((op == N_FMIN || op == N_FMAX || op == N_IMIN || op == N_IMAX) && a == b) return a;
    return brut(op, a, b, c, imm);
}

/* ---- variables ---- */
typedef struct { const char *name; Type t; int off, qual; } Var;
static Var *vars; static int nvars, vcap, nglob, base;      /* base : première variable de la fonction en cours */
static int *mem, nmem, mcap;                                /* valeur actuelle de chaque nombre ; -1 : pas encore écrit */
static Unite *unite;
static int m_kill, m_live, m_loop, m_iter;                  /* « la suite est exécutée », dans mem */
static int hors;                                            /* un indice connu sort d'un tableau */
static int profondeur;
typedef struct { Type t; int *v; } Val;
static const Type TF = {G_FLOAT,1,1}, TI = {G_INT,1,1};
static Type vecteur(int base_, int n) { return (Type){ base_, 1, n, 0 }; }
static int unites(Type t) { return t.cols * t.rows; }
static int taille(Type t) { return unites(t) * (t.arr ? t.arr : 1); }
static Val val(Type t) { Val v; v.t = t; v.v = glAlloc(sizeof(int) * (taille(t) + 1)); return v; }
static Val val1(int base_, int n) { Val v = val(vecteur(base_, 1)); v.v[0] = n; return v; }
static int memeType(Type a, Type b) { return a.base == b.base && a.cols == b.cols && a.rows == b.rows && a.arr == b.arr; }

static int place(int n) {
    int o = nmem;
    if(nmem + n > mcap) { int *m = realloc(mem, sizeof(int) * (mcap = (nmem + n) * 2 + 1024)); if(m == NULL) glErreur(0, "memoire pleine"); mem = m; }
    while(n--) mem[nmem++] = -1;
    return o;
}
static Var *declarer(const char *name, Type t, int qual) {
    Var *v;
    if(nvars == vcap) { v = realloc(vars, sizeof(Var) * (vcap = vcap * 2 + 256)); if(v == NULL) glErreur(0, "memoire pleine"); vars = v; }
    v = &vars[nvars++];
    v->name = name; v->t = t; v->qual = qual; v->off = place(taille(t));
    return v;
}
static Var *chercher(const char *name) {
    int i;
    for(i = nvars - 1; i >= base; i--) if(!strcmp(vars[i].name, name)) return &vars[i];
    for(i = (base < nglob ? base : nglob) - 1; i >= 0; i--) if(!strcmp(vars[i].name, name)) return &vars[i];
    return NULL;
}
static int *photo(void) { int *p = glAlloc(sizeof(int) * (nmem + 1)); memcpy(p, mem, sizeof(int) * nmem); return p; }
/* mem = c ? alors : mem, pour les n premiers */
static void fondre(int c, const int *alors, int n) {
    int i;
    for(i = 0; i < n; i++) if(alors[i] != mem[i]) mem[i] = mem[i] < 0 ? alors[i] : alors[i] < 0 ? mem[i] : N3(N_SEL, c, alors[i], mem[i]);
}

/* ---- opérations ---- */
static int versB(int n, int b) { return b == G_BOOL ? n : b == G_FLOAT ? N2(N_FNE, n, KF(0)) : N2(N_INE, n, KI(0)); }
static int conv(int n, int de, int vers) {
    if(de == vers) return n;
    if(vers == G_BOOL) return versB(n, de);
    if(de == G_BOOL) return vers == G_FLOAT ? N3(N_SEL, n, KF(1), KF(0)) : N3(N_SEL, n, KI(1), KI(0));
    if(vers == G_FLOAT) return N1(de == G_INT ? N_I2F : N_U2F, n);
    if(de == G_FLOAT) return N1(vers == G_INT ? N_F2I : N_F2U, n);
    return n;
}
static Val convVal(Val v, int b) {
    Val r;
    int i;
    if(v.t.base == b) return v;
    r = val(v.t); r.t.base = b;
    for(i = 0; i < taille(v.t); i++) r.v[i] = conv(v.v[i], v.t.base, b);
    return r;
}
static int implicite(int de, int vers) { return de == vers || (vers == G_FLOAT && (de == G_INT || de == G_UINT)) || (vers == G_UINT && de == G_INT); }
static Val adapter(Val v, Type t, int line) {
    if(t.arr == -1) t.arr = v.t.arr;
    if(v.t.cols != t.cols || v.t.rows != t.rows || v.t.arr != t.arr || !implicite(v.t.base, t.base)) glErreur(line, "types incompatibles");
    return convVal(v, t.base);
}
/* division entière : estimée en virgule flottante puis corrigée */
static int divU(int a, int b, int *r) {
    int fa, q, m, i;
    if(K(b) && calc[b].imm && (calc[b].imm & (calc[b].imm - 1)) == 0) { *r = N2(N_IAND, a, KI(calc[b].imm - 1)); return N2(N_USHR, a, KI(__builtin_ctz(calc[b].imm))); }
    fa = N1(N_U2F, a);
    q = N1(N_F2U, N2(N_FMUL, fa, N1(N_FRCP, N1(N_U2F, b))));
    for(i = 0; i < 2; i++) {        /* une erreur de quelques unités, puis de 1 au plus */
        m = N2(N_ISUB, a, N2(N_IMUL, q, b));
        q = N2(N_IADD, q, N1(N_F2I, N1(N_FFLOOR, N2(N_FMUL, N1(N_I2F, m), N1(N_FRCP, N1(N_U2F, b))))));
    }
    m = N2(N_ISUB, a, N2(N_IMUL, q, b));
    i = N2(N_ILT, m, KI(0));
    q = N3(N_SEL, i, N2(N_ISUB, q, KI(1)), q); m = N3(N_SEL, i, N2(N_IADD, m, b), m);
    i = N2(N_ULE, b, m);
    *r = N3(N_SEL, i, N2(N_ISUB, m, b), m);
    return N3(N_SEL, i, N2(N_IADD, q, KI(1)), q);
}
static int divI(int a, int b, int *r) {
    int sa, sb, s, q;
    if(K(a) && K(b) && calc[b].imm) { int32_t x = calc[a].imm, y = calc[b].imm; if(y == -1) { *r = KI(0); return KI(0u - (uint32_t)x); } *r = KI(x % y); return KI(x / y); }
    sa = N2(N_ISHR, a, KI(31)); sb = N2(N_ISHR, b, KI(31)); s = N2(N_IXOR, sa, sb);
    q = divU(N2(N_ISUB, N2(N_IXOR, a, sa), sa), N2(N_ISUB, N2(N_IXOR, b, sb), sb), r);
    *r = N2(N_ISUB, N2(N_IXOR, *r, sa), sa);
    return N2(N_ISUB, N2(N_IXOR, q, s), s);
}
static int op1(int op, int b, int x, int y, int line) {
    int f = b == G_FLOAT, u = b == G_UINT, r;
    switch(op) {
        case '+': return N2(f ? N_FADD : N_IADD, x, y); case '-': return N2(f ? N_FSUB : N_ISUB, x, y); case '*': return N2(f ? N_FMUL : N_IMUL, x, y);
        case '/': if(f) return N2(N_FMUL, x, N1(N_FRCP, y)); return u ? divU(x, y, &r) : divI(x, y, &r);
        case '%': if(f) break; if(u) divU(x, y, &r); else divI(x, y, &r); return r;
        case '&': return N2(N_IAND, x, y); case '|': return N2(N_IOR, x, y); case '^': return N2(N_IXOR, x, y);
        case OP2('<','<'): return N2(N_ISHL, x, y); case OP2('>','>'): return N2(u ? N_USHR : N_ISHR, x, y);
        case '<': return N2(f ? N_FLT : u ? N_ULT : N_ILT, x, y); case '>': return N2(f ? N_FLT : u ? N_ULT : N_ILT, y, x);
        case OP2('<','='): return N2(f ? N_FLE : u ? N_ULE : N_ILE, x, y); case OP2('>','='): return N2(f ? N_FLE : u ? N_ULE : N_ILE, y, x);
        case OP2('=','='): return b == G_BOOL ? N1(N_BNOT, N2(N_BXOR, x, y)) : N2(f ? N_FEQ : N_IEQ, x, y);
        case OP2('!','='): return b == G_BOOL ? N2(N_BXOR, x, y) : N2(f ? N_FNE : N_INE, x, y);
        case OP2('&','&'): return N2(N_BAND, x, y); case OP2('|','|'): return N2(N_BOR, x, y); case OP2('^','^'): return N2(N_BXOR, x, y);
    }
    glErreur(line, "operation impossible");
}
static int somme(const int *a, int pa, const int *b, int pb, int n) {
    int s = N2(N_FMUL, a[0], b[0]), i;
    for(i = 1; i < n; i++) s = N2(N_FADD, s, N2(N_FMUL, a[i * pa], b[i * pb]));
    return s;
}
static int estLogique(int op) { return op == OP2('&','&') || op == OP2('|','|') || op == OP2('^','^'); }
static Val operer(int op, Val a, Val b, int line) {
    Val r;
    int i, n, ba, comp = op == '<' || op == '>' || op == OP2('<','=') || op == OP2('>','='), eg = op == OP2('=','=') || op == OP2('!','=');
    if(a.t.base == G_SAMPLER || b.t.base == G_SAMPLER) glErreur(line, "operation sur une texture");
    if(estLogique(op)) { if(a.t.base != G_BOOL || b.t.base != G_BOOL || taille(a.t) != 1 || taille(b.t) != 1) glErreur(line, "booleen attendu"); }
    else if(!eg && (a.t.base == G_BOOL || b.t.base == G_BOOL || a.t.arr || b.t.arr)) glErreur(line, "operation impossible sur ces types");
    ba = a.t.base == b.t.base ? a.t.base : a.t.base == G_BOOL || b.t.base == G_BOOL ? 0 : a.t.base == G_FLOAT || b.t.base == G_FLOAT ? G_FLOAT : G_UINT;
    if(ba == 0) glErreur(line, "types incompatibles");
    if(op != OP2('<','<') && op != OP2('>','>')) { a = convVal(a, ba); b = convVal(b, ba); } else ba = a.t.base;
    if(eg) {
        int s;
        if(!memeType(a.t, b.t)) glErreur(line, "types incompatibles");
        for(i = 1, s = op1(OP2('=','='), ba, a.v[0], b.v[0], line); i < taille(a.t); i++) s = N2(N_BAND, s, op1(OP2('=','='), ba, a.v[i], b.v[i], line));
        return val1(G_BOOL, op == OP2('=','=') ? s : N1(N_BNOT, s));
    }
    if(comp && (taille(a.t) != 1 || taille(b.t) != 1)) glErreur(line, "comparaison de vecteurs");
    if(op == '*' && (a.t.cols > 1 || b.t.cols > 1) && taille(a.t) > 1 && taille(b.t) > 1) {
        int c, l;
        if(b.t.cols == 1) {             /* matrice x vecteur */
            if(a.t.cols != b.t.rows) glErreur(line, "tailles incompatibles");
            r = val(vecteur(G_FLOAT, a.t.rows));
            for(l = 0; l < a.t.rows; l++) r.v[l] = somme(a.v + l, a.t.rows, b.v, 1, a.t.cols);
        } else if(a.t.cols == 1) {      /* vecteur x matrice */
            if(a.t.rows != b.t.rows) glErreur(line, "tailles incompatibles");
            r = val(vecteur(G_FLOAT, b.t.cols));
            for(c = 0; c < b.t.cols; c++) r.v[c] = somme(b.v + c * b.t.rows, 1, a.v, 1, a.t.rows);
        } else {
            if(a.t.cols != b.t.rows) glErreur(line, "tailles incompatibles");
            r = val((Type){ G_FLOAT, b.t.cols, a.t.rows, 0 });
            for(c = 0; c < b.t.cols; c++) for(l = 0; l < a.t.rows; l++) r.v[c * a.t.rows + l] = somme(a.v + l, a.t.rows, b.v + c * b.t.rows, 1, a.t.cols);
        }
        return r;
    }
    if(taille(a.t) > 1 && taille(b.t) > 1 && (a.t.cols != b.t.cols || a.t.rows != b.t.rows)) glErreur(line, "tailles incompatibles");
    n = taille(a.t) > taille(b.t) ? taille(a.t) : taille(b.t);
    r = val(taille(a.t) >= taille(b.t) ? a.t : b.t);
    r.t.base = comp || estLogique(op) ? G_BOOL : ba;
    for(i = 0; i < n; i++) r.v[i] = op1(op, ba, a.v[taille(a.t) > 1 ? i : 0], b.v[taille(b.t) > 1 ? i : 0], line);
    return r;
}

static Val eval(Noeud *n);
static Val evalB(Noeud *n) { Val v = eval(n); if(v.t.base != G_BOOL || taille(v.t) != 1) glErreur(n->line, "condition : booleen attendu"); return v; }

/* endroit où écrire : idx dans mem ; dyn : indice calculé, parmi cnt éléments espacés de pas */
typedef struct { Type t; int n, *idx, dyn, cnt, pas; } Lieu;
static int composante(char c) { const char *s = "xyzwrgbastpq", *p = c ? strchr(s, c) : NULL; return p ? (int)(p - s) & 3 : -1; }
static int lettres(const char *s, int rows, int *i, int line) {
    int n = strlen(s), k;
    if(n > 4) glErreur(line, "champ %s inconnu", s);
    for(k = 0; k < n; k++) if((i[k] = composante(s[k])) < 0 || i[k] >= rows) glErreur(line, "champ %s inconnu", s);
    return n;
}
static Type element(Type t, int line) {
    if(t.arr) { t.arr = 0; return t; }
    if(t.cols > 1) return vecteur(t.base, t.rows);
    if(t.rows > 1) return vecteur(t.base, 1);
    glErreur(line, "indice sur une valeur simple");
}
static int nbElements(Type t) { return t.arr ? t.arr : t.cols > 1 ? t.cols : t.rows; }
static Lieu lieu(Noeud *n) {
    Lieu l;
    int i;
    memset(&l, 0, sizeof(l)); l.dyn = -1;
    if(n->k == E_VAR) {
        Var *v = chercher(n->name);
        if(v == NULL) glErreur(n->line, "%s : inconnu", n->name);
        if(v->qual & (Q_UNIFORM | Q_CONST) || (v->qual & Q_IN && !(v->qual & Q_OUT) && v < vars + nglob)) glErreur(n->line, "%s ne peut pas etre modifie", n->name);
        l.t = v->t; l.n = taille(v->t); l.idx = glAlloc(sizeof(int) * (l.n + 1));
        for(i = 0; i < l.n; i++) l.idx[i] = v->off + i;
        return l;
    }
    if(n->k == E_FIELD) {
        int c[4], *x;
        l = lieu(n->a);
        if(l.t.arr || l.t.cols > 1) glErreur(n->line, "champ %s inconnu", n->name);
        l.n = lettres(n->name, l.t.rows, c, n->line); x = glAlloc(sizeof(int) * 4);
        for(i = 0; i < l.n; i++) x[i] = l.idx[c[i]];
        l.idx = x; l.t = vecteur(l.t.base, l.n);
        return l;
    }
    if(n->k == E_INDEX) {
        Val k = eval(n->b);
        int cnt, pas;
        l = lieu(n->a);
        if(taille(k.t) != 1 || (k.t.base != G_INT && k.t.base != G_UINT)) glErreur(n->line, "indice entier attendu");
        cnt = nbElements(l.t); l.t = element(l.t, n->line); pas = taille(l.t); l.n = pas;
        if(K(k.v[0])) { uint32_t i0 = calc[k.v[0]].imm; if(i0 >= (uint32_t)cnt) { hors = 1; i0 = 0; } l.idx += i0 * pas; return l; }
        if(l.dyn >= 0) glErreur(n->line, "deux indices calcules : pas pris en charge");
        l.dyn = k.v[0]; l.cnt = cnt; l.pas = pas;
        return l;
    }
    glErreur(n->line, "on ne peut pas ecrire ici");
}
static int lu(int m, int base_) { return mem[m] >= 0 ? mem[m] : base_ == G_BOOL ? BK(0) : KI(0); }
static Val lireLieu(Lieu l) {
    Val v = val(l.t);
    int i, k;
    for(i = 0; i < l.n; i++) {
        if(l.dyn < 0) { v.v[i] = lu(l.idx[i], l.t.base); continue; }
        v.v[i] = lu(l.idx[i], l.t.base);
        for(k = 1; k < l.cnt; k++) v.v[i] = N3(N_SEL, N2(N_IEQ, l.dyn, KI(k)), lu(l.idx[i] + k * l.pas, l.t.base), v.v[i]);
    }
    return v;
}
static void ecrire(Lieu l, Val v) {
    int i, k;
    for(i = 0; i < l.n; i++) {
        if(l.dyn < 0) { mem[l.idx[i]] = v.v[i]; continue; }
        for(k = 0; k < l.cnt; k++) mem[l.idx[i] + k * l.pas] = N3(N_SEL, N2(N_IEQ, l.dyn, KI(k)), v.v[i], lu(l.idx[i] + k * l.pas, l.t.base));
    }
}

static Val construire(Noeud *n) {
    Type t = n->t;
    Noeud *a;
    Val r;
    int k = 0, i, tot = 0, na = 0;
    for(a = n->a; a; a = a->next) na++;
    if(t.arr) {
        Type e = t;
        e.arr = 0;
        if(t.arr == -1) t.arr = na;
        if(t.arr != na) glErreur(n->line, "tableau de %d elements, %d donnes", t.arr, na);
        r = val(t);
        for(a = n->a; a; a = a->next) { Val v = adapter(eval(a), e, n->line); memcpy(r.v + k, v.v, sizeof(int) * taille(e)); k += taille(e); }
        return r;
    }
    if(t.base == G_VOID || t.base == G_SAMPLER) glErreur(n->line, "construction impossible");
    r = val(t); tot = taille(t);
    if(na == 1) {
        Val v = convVal(eval(n->a), t.base);
        if(v.t.arr || v.t.base == G_SAMPLER) glErreur(n->line, "construction impossible");
        if(t.cols > 1 && (taille(v.t) == 1 || v.t.cols > 1)) {      /* diagonale, ou matrice d'une autre taille */
            int c, l;
            for(c = 0; c < t.cols; c++) for(l = 0; l < t.rows; l++)
                r.v[c * t.rows + l] = taille(v.t) == 1 ? (c == l ? v.v[0] : KF(0)) : c < v.t.cols && l < v.t.rows ? v.v[c * v.t.rows + l] : KF(c == l ? 1 : 0);
            return r;
        }
        if(taille(v.t) == 1) { for(i = 0; i < tot; i++) r.v[i] = v.v[0]; return r; }
        if(taille(v.t) < tot) glErreur(n->line, "pas assez de valeurs");
        for(i = 0; i < tot; i++) r.v[i] = v.v[i];
        return r;
    }
    for(a = n->a; a; a = a->next) {
        Val v = convVal(eval(a), t.base);
        if(v.t.arr) glErreur(n->line, "construction impossible");
        if(k >= tot) glErreur(n->line, "trop de valeurs");
        for(i = 0; i < taille(v.t) && k < tot; i++) r.v[k++] = v.v[i];
    }
    if(k < tot) glErreur(n->line, "pas assez de valeurs");
    return r;
}

/* ---- fonctions du langage ---- */
#define DEUXPI 6.28318530718f
static int fn1(const char *s, int x) {
    if(!strcmp(s, "floor")) return N1(N_FFLOOR, x);
    if(!strcmp(s, "ceil")) return N1(N_FCEIL, x);
    if(!strcmp(s, "trunc")) return N1(N_FTRUNC, x);
    if(!strcmp(s, "round") || !strcmp(s, "roundEven")) return N1(N_FRNDNE, x);
    if(!strcmp(s, "fract")) return N1(N_FFRACT, x);
    if(!strcmp(s, "sqrt")) return N1(N_FSQRT, x);
    if(!strcmp(s, "inversesqrt")) return N1(N_FRSQ, x);
    if(!strcmp(s, "exp2")) return N1(N_FEXP, x);
    if(!strcmp(s, "log2")) return N1(N_FLOG, x);
    if(!strcmp(s, "exp")) return N1(N_FEXP, N2(N_FMUL, x, KF(1.4426950409f)));
    if(!strcmp(s, "log")) return N2(N_FMUL, N1(N_FLOG, x), KF(.69314718056f));
    if(!strcmp(s, "radians")) return N2(N_FMUL, x, KF(.01745329252f));
    if(!strcmp(s, "degrees")) return N2(N_FMUL, x, KF(57.295779513f));
    /* la puce compte en tours, sur un intervalle limité */
    if(!strcmp(s, "sin")) return N1(N_FSIN, N1(N_FFRACT, N2(N_FMUL, x, KF(1 / DEUXPI))));
    if(!strcmp(s, "cos")) return N1(N_FCOS, N1(N_FFRACT, N2(N_FMUL, x, KF(1 / DEUXPI))));
    if(!strcmp(s, "tan")) return N2(N_FMUL, fn1("sin", x), N1(N_FRCP, fn1("cos", x)));
    return -1;
}
/* arc tangente de y/x dans tous les quadrants : approximation polynomiale, erreur < 1e-5 */
static int atan2n(int y, int x) {
    int ax = N1(N_FABS, x), ay = N1(N_FABS, y), g = N2(N_FMAX, ax, ay), p = N2(N_FMIN, ax, ay), t, s, r, i;
    static const float d[] = { .0028662257f, -.0161657367f, .0429096138f, -.0752896400f, .1065626393f, -.1420889944f, .1999355085f, -.3333314528f };
    t = N3(N_SEL, N2(N_FEQ, g, KF(0)), KF(0), N2(N_FMUL, p, N1(N_FRCP, g)));
    s = N2(N_FMUL, t, t); r = KF(d[0]);
    for(i = 1; i < 8; i++) r = N2(N_FADD, N2(N_FMUL, r, s), KF(d[i]));
    r = N2(N_FADD, N2(N_FMUL, N2(N_FMUL, r, s), t), t);
    r = N3(N_SEL, N2(N_FLT, ax, ay), N2(N_FSUB, KF(1.57079632679f), r), r);
    r = N3(N_SEL, N2(N_FLT, x, KF(0)), N2(N_FSUB, KF(3.14159265359f), r), r);
    return N3(N_SEL, N2(N_FLT, y, KF(0)), N1(N_FNEG, r), r);
}
static int asinN(int x) { return atan2n(x, N1(N_FSQRT, N2(N_FMAX, KF(0), N2(N_FMUL, N2(N_FSUB, KF(1), x), N2(N_FADD, KF(1), x))))); }

static int etage;
static Val lireTexture(const char *s, Val *a, int na, int line) {
    Calc x;
    Val r = val(vecteur(G_FLOAT, 4));
    int genre, proj, off = 0, i, k, n;
    if(a[0].t.base != G_SAMPLER || !K(a[0].v[0])) glErreur(line, "%s : texture attendue", s);
    memset(&x, 0, sizeof(x)); x.op = N_TEX; for(i = 0; i < 5; i++) x.a[i] = -1;
    if(!strcmp(s, "textureSize")) {
        r = val(vecteur(G_INT, 2)); x.n = 1; x.a[0] = na > 1 ? a[1].v[0] : KI(0); x.imm = calc[a[0].v[0]].imm | TEX_SIZE << 8;
        n = range(&x); r.v[0] = brut(N_TEXR, n, -1, -1, 0); r.v[1] = brut(N_TEXR, n, -1, -1, 1);
        return r;
    }
    proj = strstr(s, "Proj") != NULL;
    if(!strncmp(s, "texelFetch", 10)) {
        a[1] = convVal(a[1], G_INT); genre = TEX_FETCH;
        if(taille(a[1].t) != 2) glErreur(line, "%s : ivec2 attendu", s);
        x.a[0] = a[1].v[0]; x.a[1] = a[1].v[1]; x.a[2] = na > 2 ? a[2].v[0] : KI(0); x.n = 3; k = 3;
        if(strstr(s, "Offset") && na > 3) { x.a[0] = N2(N_IADD, x.a[0], a[3].v[0]); x.a[1] = N2(N_IADD, x.a[1], a[3].v[1]); k = 4; }
    } else {
        a[1] = convVal(a[1], G_FLOAT); n = taille(a[1].t);
        if(n < 2 + proj || (!proj && n != 2)) glErreur(line, "%s : coordonnees invalides", s);
        x.a[0] = a[1].v[0]; x.a[1] = a[1].v[1]; x.n = 2; k = 2; genre = etage == GLSL_PS ? TEX_AUTO : TEX_ZERO;
        if(proj) { int w = N1(N_FRCP, a[1].v[n - 1]); x.a[0] = N2(N_FMUL, x.a[0], w); x.a[1] = N2(N_FMUL, x.a[1], w); }
        if(strstr(s, "Grad")) { if(na < 4) glErreur(line, "%s : arguments", s); genre = TEX_GRAD; x.n = 2; glErreur(line, "textureGrad : pas pris en charge"); }
        if(strstr(s, "Lod")) {
            int l = na > 2 ? conv(a[2].v[0], a[2].t.base, G_FLOAT) : KF(0);
            k = 3;
            if(K(l) && kf(l) <= 0) genre = TEX_ZERO; else { genre = TEX_LOD; x.a[2] = l; x.n = 3; }
        }
        if(strstr(s, "Offset")) {
            if(na <= k || !K(a[k].v[0]) || !K(a[k].v[1])) glErreur(line, "%s : decalage connu d'avance attendu", s);
            off = 1 << 12 | (calc[a[k].v[0]].imm & 63) | (calc[a[k].v[1]].imm & 63) << 6; k++;
        }
        if(genre == TEX_AUTO && na > k) { int b = conv(a[k].v[0], a[k].t.base, G_FLOAT); if(!(K(b) && kf(b) == 0)) { genre = TEX_BIAS; x.a[2] = b; x.n = 3; } }
    }
    x.imm = calc[a[0].v[0]].imm | genre << 8 | off << 16;
    n = range(&x);
    for(i = 0; i < 4; i++) r.v[i] = brut(N_TEXR, n, -1, -1, i);
    return r;
}
static int produit(Val a, Val b) { return somme(a.v, 1, b.v, 1, taille(a.t)); }

static int integree(const char *s, Val *a, int na, int line, Val *r) {
    int i, n = na ? taille(a[0].t) : 0, x;
    if(!strncmp(s, "texture", 7) || !strncmp(s, "texelFetch", 10)) { if(na < (s[7] == 'S' ? 1 : 2)) glErreur(line, "%s : arguments", s); *r = lireTexture(s, a, na, line); return 1; }
    if(na == 0) return 0;
    if(!strcmp(s, "not") || !strcmp(s, "any") || !strcmp(s, "all")) {
        if(a[0].t.base != G_BOOL) return 0;
        if(s[1] == 'o') { *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N1(N_BNOT, a[0].v[i]); return 1; }
        for(i = 1, x = a[0].v[0]; i < n; i++) x = N2(s[1] == 'n' ? N_BOR : N_BAND, x, a[0].v[i]);
        *r = val1(G_BOOL, x); return 1;
    }
    if(na == 1 && a[0].t.base == G_FLOAT && a[0].t.arr == 0) {
        if(fn1(s, a[0].v[0]) >= 0) { *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = fn1(s, a[0].v[i]); return 1; }
        if(!strcmp(s, "transpose")) { int c, l; Type t = { G_FLOAT, a[0].t.rows, a[0].t.cols, 0 }; *r = val(t); for(c = 0; c < t.cols; c++) for(l = 0; l < t.rows; l++) r->v[c * t.rows + l] = a[0].v[l * t.cols + c]; return 1; }
        if(!strcmp(s, "determinant") || !strcmp(s, "inverse")) {        /* cofacteurs ; m[colonne][ligne] */
            int d = a[0].t.cols, c, l, k, q, *m = a[0].v, cof[16], det;
#define MIN2(c0, c1, l0, l1) N2(N_FSUB, N2(N_FMUL, m[(c0) * d + (l0)], m[(c1) * d + (l1)]), N2(N_FMUL, m[(c1) * d + (l0)], m[(c0) * d + (l1)]))
            if(d != a[0].t.rows || d < 2) glErreur(line, "%s : matrice carree attendue", s);
            for(c = 0; c < d; c++) for(l = 0; l < d; l++) {
                int cc[3], ll[3], v;
                for(k = q = 0; k < d; k++) if(k != c) cc[q++] = k;
                for(k = q = 0; k < d; k++) if(k != l) ll[q++] = k;
                if(d == 2) v = m[cc[0] * d + ll[0]];
                else if(d == 3) v = MIN2(cc[0], cc[1], ll[0], ll[1]);
                else v = N2(N_FADD, N2(N_FSUB, N2(N_FMUL, m[cc[0] * d + ll[0]], MIN2(cc[1], cc[2], ll[1], ll[2])), N2(N_FMUL, m[cc[0] * d + ll[1]], MIN2(cc[1], cc[2], ll[0], ll[2]))), N2(N_FMUL, m[cc[0] * d + ll[2]], MIN2(cc[1], cc[2], ll[0], ll[1])));
                cof[c * d + l] = (c + l) & 1 ? N1(N_FNEG, v) : v;
            }
            det = somme(m, 1, cof, 1, d);
            if(s[0] == 'd') { *r = val1(G_FLOAT, det); return 1; }
            *r = val(a[0].t); det = N1(N_FRCP, det);
            for(c = 0; c < d; c++) for(l = 0; l < d; l++) r->v[c * d + l] = N2(N_FMUL, cof[l * d + c], det);
            return 1;
        }
        if(!strcmp(s, "length")) { *r = val1(G_FLOAT, n == 1 ? N1(N_FABS, a[0].v[0]) : N1(N_FSQRT, produit(a[0], a[0]))); return 1; }
        if(!strcmp(s, "normalize")) { x = N1(N_FRSQ, produit(a[0], a[0])); *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N2(N_FMUL, a[0].v[i], x); return 1; }
        if(!strcmp(s, "asin") || !strcmp(s, "acos") || !strcmp(s, "atan")) {
            *r = val(a[0].t);
            for(i = 0; i < n; i++) r->v[i] = s[1] == 's' ? asinN(a[0].v[i]) : s[1] == 'c' ? N2(N_FSUB, KF(1.57079632679f), asinN(a[0].v[i])) : atan2n(a[0].v[i], KF(1));
            return 1;
        }
        if(!strcmp(s, "dFdx") || !strcmp(s, "dFdy") || !strcmp(s, "fwidth")) glErreur(line, "%s : pas pris en charge", s);
        if(!strcmp(s, "floatBitsToInt") || !strcmp(s, "floatBitsToUint")) { *r = a[0]; r->t.base = s[11] == 'I' ? G_INT : G_UINT; return 1; }
    }
    if(!strcmp(s, "intBitsToFloat") || !strcmp(s, "uintBitsToFloat")) { *r = a[0]; r->t.base = G_FLOAT; return 1; }
    if(!strcmp(s, "abs") || !strcmp(s, "sign")) {
        int f = a[0].t.base == G_FLOAT, v;
        if(!f && a[0].t.base != G_INT) return 0;
        *r = val(a[0].t);
        for(i = 0; i < n; i++) {
            v = a[0].v[i];
            if(s[0] == 'a') r->v[i] = f ? N1(N_FABS, v) : N2(N_IMAX, v, N2(N_ISUB, KI(0), v));
            else r->v[i] = f ? N3(N_SEL, N2(N_FLT, KF(0), v), KF(1), N3(N_SEL, N2(N_FLT, v, KF(0)), KF(-1), KF(0))) : N2(N_IMAX, KI(-1), N2(N_IMIN, KI(1), v));
        }
        return 1;
    }
    if(na < 2) return 0;
    if(!strcmp(s, "lessThan") || !strcmp(s, "lessThanEqual") || !strcmp(s, "greaterThan") || !strcmp(s, "greaterThanEqual") || !strcmp(s, "equal") || !strcmp(s, "notEqual")) {
        int op = s[0] == 'e' ? OP2('=','=') : s[0] == 'n' ? OP2('!','=') : s[0] == 'l' ? (s[8] ? OP2('<','=') : '<') : s[11] ? OP2('>','=') : '>', b;
        if(n != taille(a[1].t)) glErreur(line, "tailles incompatibles");
        b = a[0].t.base == a[1].t.base ? a[0].t.base : G_FLOAT;
        a[0] = convVal(a[0], b); a[1] = convVal(a[1], b); *r = val(vecteur(G_BOOL, n));
        for(i = 0; i < n; i++) r->v[i] = op1(op, b, a[0].v[i], a[1].v[i], line);
        return 1;
    }
    if(!strcmp(s, "min") || !strcmp(s, "max") || !strcmp(s, "clamp")) {
        int b = G_UINT, k, mi, ma, m;
        if(na != (s[0] == 'c' ? 3 : 2)) return 0;
        for(k = 0; k < na; k++) { if(a[k].t.base == G_FLOAT) b = G_FLOAT; else if(a[k].t.base == G_INT && b != G_FLOAT) b = G_INT; }
        for(k = 0; k < na; k++) { a[k] = convVal(a[k], b); if(taille(a[k].t) != 1 && taille(a[k].t) != n) glErreur(line, "tailles incompatibles"); }
        mi = b == G_FLOAT ? N_FMIN : b == G_INT ? N_IMIN : N_UMIN; ma = b == G_FLOAT ? N_FMAX : b == G_INT ? N_IMAX : N_UMAX;
        *r = val(a[0].t);
#define DE(k) a[k].v[taille(a[k].t) > 1 ? i : 0]
        for(i = 0; i < n; i++) { m = N2(s[1] == 'i' ? mi : ma, a[0].v[i], DE(1)); r->v[i] = s[0] == 'c' ? N2(mi, m, DE(2)) : m; }
        return 1;
    }
    if(!strcmp(s, "mix") && na == 3 && a[2].t.base == G_BOOL) { *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N3(N_SEL, DE(2), a[1].v[i], a[0].v[i]); return 1; }
    for(i = 0; i < na; i++) { if(a[i].t.base == G_BOOL || a[i].t.base == G_SAMPLER) return 0; a[i] = convVal(a[i], G_FLOAT); }
#define TAILLES(k) if(taille(a[k].t) != 1 && taille(a[k].t) != n) glErreur(line, "%s : tailles incompatibles", s)
    if(!strcmp(s, "dot")) { TAILLES(1); *r = val1(G_FLOAT, produit(a[0], a[1])); return 1; }
    if(!strcmp(s, "distance")) { Val d = operer('-', a[0], a[1], line); *r = val1(G_FLOAT, N1(N_FSQRT, produit(d, d))); return 1; }
    if(!strcmp(s, "cross")) {
        if(n != 3 || taille(a[1].t) != 3) glErreur(line, "cross : vec3 attendu");
        *r = val(a[0].t);
        for(i = 0; i < 3; i++) { int j = (i + 1) % 3, k = (i + 2) % 3; r->v[i] = N2(N_FSUB, N2(N_FMUL, a[0].v[j], a[1].v[k]), N2(N_FMUL, a[1].v[j], a[0].v[k])); }
        return 1;
    }
    if(!strcmp(s, "matrixCompMult")) { *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N2(N_FMUL, a[0].v[i], a[1].v[i]); return 1; }
    if(!strcmp(s, "mod")) { TAILLES(1); *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N2(N_FSUB, a[0].v[i], N2(N_FMUL, DE(1), N1(N_FFLOOR, op1('/', G_FLOAT, a[0].v[i], DE(1), line)))); return 1; }
    if(!strcmp(s, "pow")) { TAILLES(1); *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N1(N_FEXP, N2(N_FMUL, DE(1), N1(N_FLOG, a[0].v[i]))); return 1; }
    if(!strcmp(s, "atan")) { *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = atan2n(a[0].v[i], a[1].v[i]); return 1; }
    if(!strcmp(s, "step")) { n = taille(a[1].t); *r = val(a[1].t); for(i = 0; i < n; i++) r->v[i] = N3(N_SEL, N2(N_FLT, a[1].v[i], DE(0)), KF(0), KF(1)); return 1; }
    if(!strcmp(s, "reflect")) { x = N2(N_FMUL, KF(2), produit(a[1], a[0])); *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N2(N_FSUB, a[0].v[i], N2(N_FMUL, x, a[1].v[i])); return 1; }
    if(na < 3) return 0;
    if(!strcmp(s, "mix")) { TAILLES(1); TAILLES(2); *r = val(a[0].t); for(i = 0; i < n; i++) r->v[i] = N2(N_FADD, N2(N_FMUL, a[0].v[i], N2(N_FSUB, KF(1), DE(2))), N2(N_FMUL, DE(1), DE(2))); return 1; }
    if(!strcmp(s, "smoothstep")) {
        n = taille(a[2].t); *r = val(a[2].t);
        for(i = 0; i < n; i++) {
            x = N2(N_FMUL, N2(N_FSUB, a[2].v[i], DE(0)), N1(N_FRCP, N2(N_FSUB, DE(1), DE(0))));
            x = N2(N_FMIN, N2(N_FMAX, x, KF(0)), KF(1));
            r->v[i] = N2(N_FMUL, N2(N_FMUL, x, x), N2(N_FSUB, KF(3), N2(N_FMUL, KF(2), x)));
        }
        return 1;
    }
    return 0;
}

/* ---- instructions ---- */
static void exec(Noeud *n);
static void suite(Noeud *n);
static int m_ret;       /* valeur rendue par la fonction en cours */
static Type t_ret;
static int vivant(void) { return N2(N_BAND, mem[m_live], N2(N_BAND, mem[m_loop], mem[m_iter])); }

static Val appeler(Noeud *n) {
    Noeud *a, *p;
    Fonction *f, *bon = NULL;
    Val v[16], r;
    int na = 0, i, exact, sv, sm, sb, sl[3], srt; Type st;
    for(a = n->a; a; a = a->next) { if(na == 16) glErreur(n->line, "trop d'arguments"); v[na++] = eval(a); }
    for(exact = 1; exact >= 0 && bon == NULL; exact--) for(f = unite->fns; f && !bon; f = f->next) {
        if(strcmp(f->name, n->name)) continue;
        for(p = f->params, i = 0; p && i < na; p = p->next, i++)
            if(p->t.cols != v[i].t.cols || p->t.rows != v[i].t.rows || p->t.arr != v[i].t.arr || !(exact ? p->t.base == v[i].t.base : implicite(v[i].t.base, p->t.base))) break;
        if(p == NULL && i == na) bon = f;
    }
    if(bon == NULL) {
        if(!integree(n->name, v, na, n->line, &r)) glErreur(n->line, "%s : fonction inconnue, ou mauvais arguments", n->name);
        return r;
    }
    if(++profondeur > 32) glErreur(n->line, "%s : appels trop profonds", n->name);
    sv = nvars; sm = nmem; sb = base; srt = m_ret; st = t_ret; sl[0] = m_live; sl[1] = m_loop; sl[2] = m_iter;
    m_live = place(1); m_loop = place(1); m_iter = place(1); mem[m_live] = mem[m_loop] = mem[m_iter] = BK(1);
    t_ret = bon->t; m_ret = place(taille(t_ret));
    base = nvars;
    for(p = bon->params, i = 0; p; p = p->next, i++) {
        Var *w = declarer(p->name, p->t, p->qual & Q_OUT ? Q_IN | Q_OUT : p->qual & Q_CONST);
        if(!(p->qual & Q_OUT) || p->qual & Q_IN) memcpy(mem + w->off, convVal(v[i], p->t.base).v, sizeof(int) * taille(p->t));
    }
    suite(bon->body->a);
    r = val(bon->t);
    if(bon->t.base != G_VOID) for(i = 0; i < taille(r.t); i++) r.v[i] = lu(m_ret + i, r.t.base);
    for(p = bon->params, i = 0; p; p = p->next, i++) if(p->qual & Q_OUT) {
        Var *w = &vars[base + i];
        v[i].t = w->t; v[i].v = glAlloc(sizeof(int) * (taille(w->t) + 1));
        for(int k = 0; k < taille(w->t); k++) v[i].v[k] = lu(w->off + k, w->t.base);
    }
    nvars = sv; base = sb; m_ret = srt; t_ret = st; m_live = sl[0]; m_loop = sl[1]; m_iter = sl[2];
    for(p = bon->params, a = n->a, i = 0; p; p = p->next, a = a->next, i++) if(p->qual & Q_OUT) { Lieu l = lieu(a); ecrire(l, adapter(v[i], l.t, n->line)); }
    nmem = sm; profondeur--;
    return r;
}
static Val eval(Noeud *n) {
    Val a, b, r;
    int i;
    switch(n->k) {
        case E_NUM: return val1(n->t.base, n->t.base == G_BOOL ? BK(n->num) : KI(n->num));
        case E_VAR: {
            Var *v = chercher(n->name);
            if(v == NULL) glErreur(n->line, "%s : inconnu", n->name);
            r = val(v->t);
            for(i = 0; i < taille(v->t); i++) r.v[i] = lu(v->off + i, v->t.base);
            return r;
        }
        case E_CALL: return appeler(n);
        case E_CTOR: return construire(n);
        case E_FIELD: {
            int c[4];
            a = eval(n->a);
            if(n->op) { if(strcmp(n->name, "length")) glErreur(n->line, "%s inconnu", n->name); return val1(G_INT, KI(nbElements(a.t))); }
            if(a.t.arr || a.t.cols > 1 || a.t.base == G_SAMPLER) glErreur(n->line, "champ %s inconnu", n->name);
            r = val(vecteur(a.t.base, lettres(n->name, a.t.rows, c, n->line)));
            for(i = 0; i < r.t.rows; i++) r.v[i] = a.v[c[i]];
            return r;
        }
        case E_INDEX: {
            int cnt, pas, k;
            a = eval(n->a); b = eval(n->b);
            if(taille(b.t) != 1 || (b.t.base != G_INT && b.t.base != G_UINT)) glErreur(n->line, "indice entier attendu");
            cnt = nbElements(a.t); r = val(element(a.t, n->line)); pas = taille(r.t);
            if(K(b.v[0])) { uint32_t i0 = calc[b.v[0]].imm; if(i0 >= (uint32_t)cnt) { hors = 1; i0 = 0; } memcpy(r.v, a.v + i0 * pas, sizeof(int) * pas); return r; }
            if(a.t.base == G_SAMPLER) glErreur(n->line, "texture choisie par calcul : pas pris en charge");
            for(i = 0; i < pas; i++) for(r.v[i] = a.v[i], k = 1; k < cnt; k++) r.v[i] = N3(N_SEL, N2(N_IEQ, b.v[0], KI(k)), a.v[i + k * pas], r.v[i]);
            return r;
        }
        case E_UN:
            if(n->op == OP2('+','+') || n->op == OP2('-','-')) {
                Lieu l = lieu(n->a);
                r = adapter(operer(n->op & 255, lireLieu(l), val1(G_INT, KI(1)), n->line), l.t, n->line); ecrire(l, r);
                return r;
            }
            a = eval(n->a);
            if(n->op == '+') return a;
            r = val(a.t);
            if(a.t.base == G_SAMPLER || (n->op == '!') != (a.t.base == G_BOOL) || (n->op == '~' && a.t.base == G_FLOAT)) glErreur(n->line, "operation impossible");
            for(i = 0; i < taille(a.t); i++) r.v[i] = n->op == '!' ? N1(N_BNOT, a.v[i]) : n->op == '~' ? N1(N_INOT, a.v[i]) : a.t.base == G_FLOAT ? N1(N_FNEG, a.v[i]) : N2(N_ISUB, KI(0), a.v[i]);
            return r;
        case E_POST: { Lieu l = lieu(n->a); a = lireLieu(l); ecrire(l, adapter(operer(n->op & 255, a, val1(G_INT, KI(1)), n->line), l.t, n->line)); return a; }
        case E_BIN:
            /* A * B * v : v d'abord, quatre fois moins de calculs */
            if(n->op == '*') {
                Noeud *f[16], *g = n;
                int nf = 0, mats = 0;
                while(g->k == E_BIN && g->op == '*' && nf < 15) { f[nf++] = g->b; g = g->a; }
                f[nf++] = g;
                if(nf > 2) {
                    Val v[16];
                    for(i = nf - 1; i >= 0; i--) v[i] = eval(f[i]);     /* de gauche à droite */
                    for(i = nf - 1; i > 0 && v[i].t.cols > 1 && v[i].t.arr == 0 && v[i].t.base == G_FLOAT; i--) mats++;
                    if(mats == nf - 1 && v[0].t.cols == 1 && v[0].t.rows > 1) { for(r = v[0], i = 1; i < nf; i++) r = operer('*', v[i], r, n->line); return r; }
                    for(r = v[nf - 1], i = nf - 2; i >= 0; i--) r = operer('*', r, v[i], f[i]->line);
                    return r;
                }
            }
            a = eval(n->a); b = eval(n->b);
            return operer(n->op, a, b, n->line);
        case E_ASSIGN: {
            Lieu l;
            b = eval(n->b); l = lieu(n->a);
            if(n->op != '=') b = operer(n->op, lireLieu(l), b, n->line);
            if(n->op != '=' && taille(b.t) != l.n) glErreur(n->line, "types incompatibles");
            b = adapter(b, l.t, n->line); ecrire(l, b);
            return b;
        }
        case E_COND: {
            int c = evalB(n->a).v[0], ba;
            a = eval(n->b); b = eval(n->c);
            ba = a.t.base == b.t.base ? a.t.base : G_FLOAT;
            a = convVal(a, ba); b = convVal(b, ba);
            if(!memeType(a.t, b.t)) glErreur(n->line, "types incompatibles");
            r = val(a.t);
            for(i = 0; i < taille(a.t); i++) r.v[i] = N3(N_SEL, c, a.v[i], b.v[i]);
            return r;
        }
        case E_SEQ: eval(n->a); return eval(n->b);
    }
    glErreur(n->line, "expression inattendue");
}
/* Le reste d'un bloc : si un return, break ou continue a pu avoir lieu, il dépend de cette condition. */
static void suite(Noeud *n) {
    for(; n; n = n->next) {
        int l = vivant();
        if(KB(l)) { if(!calc[l].imm) return; exec(n); }
        else {
            int nb = nmem, *avant = photo(), *apres, s0 = mem[m_live], s1 = mem[m_loop], s2 = mem[m_iter];
            mem[m_live] = mem[m_loop] = mem[m_iter] = BK(1);
            suite(n);
            apres = photo();
            /* ce qui était arrêté le reste */
            apres[m_live] = N2(N_BAND, s0, apres[m_live]); apres[m_loop] = N2(N_BAND, s1, apres[m_loop]); apres[m_iter] = N2(N_BAND, s2, apres[m_iter]);
            s0 = apres[m_live]; s1 = apres[m_loop]; s2 = apres[m_iter];
            memcpy(mem, avant, sizeof(int) * nb);
            fondre(l, apres, nb);
            mem[m_live] = s0; mem[m_loop] = s1; mem[m_iter] = s2;
            return;
        }
    }
}
static int TOURS = 64;        /* boucle dont la fin n'est pas connue d'avance ; moins si le shader devient trop gros */
/* La boucle a pu finir ici : acc garde les valeurs de la première sortie, sorti dit si elle a eu lieu. */
static void sortie(int c, int nb, int **acc, int *sorti) {
    int i, *m = *acc;
    if(m == NULL) { *acc = photo(); *sorti = c; return; }
    for(i = 0; i < nb; i++) if(m[i] != mem[i]) m[i] = m[i] < 0 ? mem[i] : mem[i] < 0 ? m[i] : N3(N_SEL, *sorti, m[i], mem[i]);
    *sorti = N2(N_BOR, *sorti, c);
}
static void boucle(Noeud *n) {
    int *acc = NULL, sorti = -1, sv = nvars, sm = nmem, l0 = m_loop, i0 = m_iter, tour, nb, c, inconnue = 0, h0 = hors;
    m_loop = place(1); m_iter = place(1); mem[m_loop] = mem[m_iter] = BK(1);
    if(n->a) exec(n->a);
    for(nb = nmem, tour = 0; ; tour++) {
        int *avant;
        if(n->b && !(n->k == S_DO && tour == 0)) {
            c = evalB(n->b).v[0];
            if(KB(c)) { if(!calc[c].imm) break; }
            else { inconnue = 1; sortie(N1(N_BNOT, c), nb, &acc, &sorti); }
        }
        if(tour >= 4096) glErreur(n->line, "boucle sans fin");
        avant = photo(); hors = 0;
        exec(n->d);
        if(hors && inconnue) { memcpy(mem, avant, sizeof(int) * nb); break; }     /* indice hors du tableau : ce tour n'a jamais lieu */
        mem[m_iter] = BK(1);
        c = N2(N_BAND, mem[m_live], mem[m_loop]);
        if(KB(c)) { if(!calc[c].imm) break; }
        else { inconnue = 1; sortie(N1(N_BNOT, c), nb, &acc, &sorti); mem[m_live] = mem[m_loop] = BK(1); }
        if(n->c) eval(n->c);
        if(inconnue && tour + 1 >= TOURS) { glAvis("0:%d: avertissement : boucle limitee a %d tours\n", n->line, TOURS); break; }
    }
    hors = h0;
    if(acc) fondre(sorti, acc, nb);
    m_loop = l0; m_iter = i0; nvars = sv; nmem = sm;
}
static void exec(Noeud *n) {
    int sv = nvars, sm = nmem, i;
    switch(n->k) {
        case S_BLOCK: suite(n->a); nvars = sv; nmem = sm; return;
        case S_DECL: for(; n; n = NULL) {
            Val v;
            Type t = n->t;
            Var *w;
            if(n->a) { v = adapter(eval(n->a), t, n->line); t = v.t; }
            if(t.arr < 0 || t.base == G_VOID || t.base == G_SAMPLER) glErreur(n->line, "%s : type impossible", n->name);
            w = declarer(n->name, t, n->qual & Q_CONST);
            if(n->a) memcpy(mem + w->off, v.v, sizeof(int) * taille(t));
        } return;
        case S_EXPR: eval(n->a); return;
        case S_IF: {
            int c = evalB(n->a).v[0], *avant, *alors;
            if(KB(c)) { Noeud *q = calc[c].imm ? n->b : n->c; if(q) exec(q); nvars = sv; nmem = sm; return; }
            avant = photo(); exec(n->b); nvars = sv; nmem = sm; alors = photo();
            memcpy(mem, avant, sizeof(int) * sm);
            if(n->c) { exec(n->c); nvars = sv; nmem = sm; }
            fondre(c, alors, sm);
            return;
        }
        case S_FOR: case S_WHILE: case S_DO: boucle(n); return;
        case S_RETURN:
            if((n->a != NULL) != (t_ret.base != G_VOID)) glErreur(n->line, "return : valeur manquante ou en trop");
            if(n->a) { Val v = adapter(eval(n->a), t_ret, n->line); for(i = 0; i < taille(t_ret); i++) mem[m_ret + i] = v.v[i]; }
            mem[m_live] = BK(0); return;
        case S_BREAK: mem[m_loop] = BK(0); return;
        case S_CONTINUE: mem[m_iter] = BK(0); return;
        case S_DISCARD: if(etage != GLSL_PS) glErreur(n->line, "discard hors d'un fragment shader"); mem[m_kill] = BK(1); mem[m_live] = BK(0); return;
    }
}

/* ---- un étage ---- */
typedef struct { const char *nom; Type t; int slot; } Passage;      /* valeur passée du vertex au fragment shader */
static Passage pass[64]; static int npass;
static GlslProgramme *prog;
static int nplaces(Type t) { return t.cols * (t.arr ? t.arr : 1); }

static int uniforme(const char *nom, Type t, int line) {
    GlslUniforme *u;
    int i, n = t.arr ? t.arr : 1;
    for(i = 0; i < prog->nu; i++) if(!strcmp(prog->u[i].nom, nom)) {
        if(prog->u[i].base != t.base || prog->u[i].cols != t.cols || prog->u[i].rows != t.rows || prog->u[i].n != t.arr) glErreur(line, "%s : declare autrement dans l'autre shader", nom);
        return prog->u[i].pos;
    }
    if(prog->nu == GLSL_MAXU || strlen(nom) >= GLSL_NOM) glErreur(line, "trop d'uniformes");
    u = &prog->u[prog->nu++];
    strcpy(u->nom, nom); u->base = t.base; u->cols = t.cols; u->rows = t.rows; u->n = t.arr;
    if(t.base == G_SAMPLER) { u->pos = prog->ns; prog->ns += n; if(prog->ns > GLSL_MAXS) glErreur(line, "trop de textures"); }
    else {
        if(taille(t) >= 4) prog->mots_u = (prog->mots_u + 3) & ~3;
        u->pos = prog->mots_u; prog->mots_u += taille(t);
    }
    return u->pos;
}
static void traduire(int et, const char *src, const GlslLien *liens, int nliens, int seul, GlslCode *out) {
    Unite u;
    Noeud *n;
    Fonction *f;
    Etage e;
    Var *v;
    int i, k, p, m_pos = -1, m_coul = -1, *lu_, prises = 0, tour;
    ncalc = 0; if(table) memset(table, -1, sizeof(int) * tcap);
    nvars = nmem = nglob = base = profondeur = hors = 0; etage = et; unite = &u;
    memset(&e, 0, sizeof(e)); e.etage = et; e.garde = -1;
    glLire(src, &u);
    m_kill = place(1); m_live = place(1); m_loop = place(1); m_iter = place(1);
    mem[m_kill] = BK(0); mem[m_live] = mem[m_loop] = mem[m_iter] = BK(1);
    t_ret = (Type){ G_VOID, 1, 1, 0 }; m_ret = place(1);
    if(et == GLSL_VS) {
        declarer("gl_Position", vecteur(G_FLOAT, 4), Q_OUT); m_pos = vars[0].off; declarer("gl_PointSize", TF, Q_OUT);
        v = declarer("gl_VertexID", TI, Q_IN); mem[v->off] = brut(N_VID, -1, -1, -1, 0);
        v = declarer("gl_InstanceID", TI, Q_IN); mem[v->off] = brut(N_IID, -1, -1, -1, 0);
    } else {
        v = declarer("gl_FragColor", vecteur(G_FLOAT, 4), Q_OUT);
        v = declarer("gl_FragCoord", vecteur(G_FLOAT, 4), Q_IN); k = v->off;
        if(strstr(src, "gl_FragCoord")) {
            p = uniforme("gl_FragCoord", vecteur(G_FLOAT, 2), 0);
            for(i = 0; i < 4; i++) mem[k + i] = brut(N_FRAGC, -1, -1, -1, i);
            mem[k + 3] = N1(N_FRCP, mem[k + 3]);        /* la puce donne w, OpenGL veut 1/w */
            mem[k + 1] = N2(N_FADD, brut(N_UNI, -1, -1, -1, p), N2(N_FMUL, brut(N_UNI, -1, -1, -1, p + 1), mem[k + 1]));
        }
    }
    v = declarer("gl_FragDepth", TF, Q_OUT);
    /* deux passages : les places d'attribut imposées d'abord */
    for(tour = 0; tour < 2; tour++) for(n = u.globals; n; n = n->next) {
        int s = nplaces(n->t), loc = n->loc;
        if(et != GLSL_VS || !(n->qual & Q_IN) || n->t.arr < 0) continue;
        for(i = 0; i < nliens; i++) if(!strcmp(liens[i].nom, n->name)) loc = liens[i].pos;
        if((loc >= 0) != (tour == 0)) continue;
        if(loc < 0) for(loc = 0; loc + s <= GLSL_MAXA && (prises >> loc & ((1 << s) - 1)); loc++) ;
        if(loc + s > GLSL_MAXA || strlen(n->name) >= GLSL_NOM) glErreur(n->line, "trop d'attributs");
        prises |= ((1 << s) - 1) << loc; n->loc = loc;
    }
    for(n = u.globals; n; n = n->next) {
        Type t = n->t;
        Val init = {0};
        if(n->a) { init = adapter(eval(n->a), t, n->line); t = init.t; }
        if(t.arr < 0 || t.base == G_VOID || (t.base == G_SAMPLER && !(n->qual & Q_UNIFORM))) glErreur(n->line, "%s : type impossible", n->name);
        if(n->qual & Q_IN && n->qual & Q_OUT) n->qual &= et == GLSL_VS ? ~Q_IN : ~Q_OUT;     /* varying */
        v = declarer(n->name, t, n->qual);
        if(n->qual & Q_UNIFORM) {
            p = uniforme(n->name, t, n->line);
            for(i = 0; i < taille(t); i++) mem[v->off + i] = t.base == G_SAMPLER ? KI(p + i) : t.base == G_BOOL ? N2(N_INE, brut(N_UNI, -1, -1, -1, p + i), KI(0)) : brut(N_UNI, -1, -1, -1, p + i);
        } else if(n->qual & Q_IN && et == GLSL_VS) {
            if(prog->na < GLSL_MAXA) { GlslAttribut *a = &prog->a[prog->na++]; strcpy(a->nom, n->name); a->pos = n->loc; a->entier = t.base != G_FLOAT; }
            for(i = 0; i < taille(t); i++) mem[v->off + i] = brut(N_ATTR, -1, -1, -1, (n->loc + i / t.rows) * 4 + i % t.rows);
        } else if(n->qual & Q_IN) {
            if(npass == 64) glErreur(n->line, "trop de valeurs passees");
            pass[npass].nom = n->name; pass[npass].t = t; pass[npass].slot = -1;
            k = n->qual & Q_FLAT || t.base != G_FLOAT;
            for(i = 0; i < taille(t); i++) mem[v->off + i] = brut(N_VARY, -1, -1, -1, npass << 16 | k << 12 | (i / t.rows) * 4 + i % t.rows);
            npass++;
        } else if(n->a) memcpy(mem + v->off, init.v, sizeof(int) * taille(t));
        else if(n->qual & Q_OUT && et == GLSL_PS && n->loc <= 0 && m_coul < 0) m_coul = v->off, k = taille(t);
    }
    nglob = nvars;
    for(f = u.fns; f && !(!strcmp(f->name, "main") && f->params == NULL); f = f->next) ;
    if(f == NULL) glErreur(0, "pas de fonction main");
    base = nvars;
    suite(f->body->a);

    if(et == GLSL_VS) {
        for(i = 0; i < 4; i++) e.sorties[e.nsorties++] = lu(m_pos + i, G_FLOAT);
        if(seul) {      /* vérification : tout ce qui sort est produit */
            for(i = 0; i < nglob; i++) if(vars[i].qual & Q_OUT && vars[i].off != m_pos) for(k = 0; k < taille(vars[i].t) && e.nsorties < 4 * 32; k++) e.sorties[e.nsorties++] = lu(vars[i].off + k, vars[i].t.base);
            while(e.nsorties & 3) e.sorties[e.nsorties++] = KF(0);
        } else for(p = 0; p < npass; p++) if(pass[p].slot >= 0) {
            v = NULL;
            for(i = 0; i < nglob; i++) if(vars[i].qual & Q_OUT && !strcmp(vars[i].name, pass[p].nom)) v = &vars[i];
            if(v && !memeType(v->t, pass[p].t)) glErreur(0, "%s : types differents dans les deux shaders", v->name);
            if(v == NULL) glErreur(0, "%s : pas fourni par le vertex shader", pass[p].nom);
            for(i = 0; i < nplaces(v->t); i++) for(k = 0; k < 4; k++) e.sorties[4 + (pass[p].slot + i) * 4 + k] = k < v->t.rows ? conv(lu(v->off + i * v->t.rows + k, v->t.base), v->t.base, v->t.base == G_BOOL ? G_INT : v->t.base) : KF(0);
            if(e.nsorties < 4 + (pass[p].slot + nplaces(v->t)) * 4) e.nsorties = 4 + (pass[p].slot + nplaces(v->t)) * 4;
        }
    } else {
        int nc = 4;
        if(m_coul < 0) m_coul = chercher("gl_FragColor")->off; else for(i = 0; i < nglob; i++) if(vars[i].off == m_coul) nc = taille(vars[i].t);
        for(i = 0; i < 4; i++) e.sorties[e.nsorties++] = i < nc ? lu(m_coul + i, G_FLOAT) : KF(i == 3);
        if(!KB(mem[m_kill]) || calc[mem[m_kill]].imm) { e.garde = N1(N_BNOT, mem[m_kill]); prog->abandon = 1; }
        /* seules les valeurs vraiment lues ont une place */
        lu_ = glAlloc(ncalc); memset(lu_, 0, ncalc);
        { char *l = (char *)lu_; for(i = 0; i < 4; i++) l[e.sorties[i]] = 1; if(e.garde >= 0) l[e.garde] = 1;
          for(i = ncalc - 1; i >= 0; i--) if(l[i]) { for(k = 0; k < calc[i].n; k++) l[calc[i].a[k]] = 1; if(calc[i].op == N_FRAGC) prog->coord = 1; if(calc[i].op == N_VARY) pass[calc[i].imm >> 16].slot = 0; } }
        for(p = 0; p < npass; p++) if(pass[p].slot == 0) { pass[p].slot = prog->nparam; prog->nparam += nplaces(pass[p].t); }
        if(prog->nparam > 32) glErreur(0, "trop de valeurs passees");
        for(i = 0; i < ncalc; i++) if(calc[i].op == N_VARY && pass[calc[i].imm >> 16].slot >= 0) {
            uint32_t im = calc[i].imm;
            calc[i].imm = (im & 4096) | (pass[im >> 16].slot * 4 + (im & 4095));
            if(im & 4096) prog->plat |= 1u << ((calc[i].imm & 4095) >> 2);
        }
    }
    glGcn(&e, out);
}

static int essayer(const char *vs, const char *ps, const GlslLien *l, int nl, GlslProgramme *p, char *log, int n) {
    static char poubelle[256];
    journal = log && n > 0 ? log : poubelle; njournal = log && n > 0 ? n : sizeof(poubelle); journal[0] = 0;
    prog = p; npass = 0; memset(p, 0, sizeof(*p));
    if(__builtin_setjmp(retour)) { toutRendre(); glslLiberer(p); return -1; }
    if(ps) traduire(GLSL_PS, ps, NULL, 0, vs == NULL, &p->ps);
    if(vs) traduire(GLSL_VS, vs, l, nl, ps == NULL, &p->vs);
    toutRendre();
    return 0;
}
static int lancer(const char *vs, const char *ps, const GlslLien *l, int nl, GlslProgramme *p, char *log, int n) {
    int rc;
    for(TOURS = 64;; TOURS = TOURS == 64 ? 16 : 8) { trop_gros = 0; rc = essayer(vs, ps, l, nl, p, log, n); if(rc == 0 || !trop_gros || TOURS == 8) return rc; }
}
int glslVerifier(int et, const char *src, char *log, int n) {
    GlslProgramme p;
    int rc = lancer(et == GLSL_VS ? src : NULL, et == GLSL_PS ? src : NULL, NULL, 0, &p, log, n);
    glslLiberer(&p);
    return rc;
}
int glslLier(const char *vs, const char *ps, const GlslLien *l, int nl, GlslProgramme *p, char *log, int n) { return lancer(vs, ps, l, nl, p, log, n); }
void glslLiberer(GlslProgramme *p) { free(p->vs.code); free(p->ps.code); p->vs.code = p->ps.code = NULL; }
