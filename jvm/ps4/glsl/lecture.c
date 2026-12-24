/* GLSL : préprocesseur, mots, et arbre. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interne.h"

enum { T_FIN, T_ID, T_INT, T_UINT, T_FLOAT, T_OP };
typedef struct { int k, line, op, esp; const char *s; uint32_t num; } Mot;       /* esp : précédé d'un espace */
typedef struct Macro { const char *name; int fn, np, busy; const char *par[16]; Mot *m; int n; struct Macro *next; } Macro;
static Macro *macros;
static Mot *mots; static int nmots, cap, pos;

static void ajouter(Mot m) {
    if(nmots == cap) {
        Mot *n = glAlloc(sizeof(Mot) * (cap = cap ? cap * 2 : 1024));
        if(nmots) memcpy(n, mots, nmots * sizeof(Mot));
        mots = n;
    }
    mots[nmots++] = m;
}
static char *copie(const char *s, size_t n) { char *p = glAlloc(n + 1); memcpy(p, s, n); p[n] = 0; return p; }
#define ALPHA(c) (((c) | 32) >= 'a' && ((c) | 32) <= 'z' || (c) == '_')
#define CHIFFRE(c) ((c) >= '0' && (c) <= '9')

/* Lit un mot de la ligne ; T_FIN à la fin de la ligne. */
static const char *mot(const char *p, int line, Mot *m) {
    const char *d;
    m->line = line; m->k = T_FIN; m->op = 0; m->s = ""; m->num = 0; m->esp = 0;
    while(*p == ' ' || *p == '\t' || *p == '\r') { p++; m->esp = 1; }
    if(*p == 0 || *p == '\n') return p;
    d = p;
    if(ALPHA(*p)) {
        while(ALPHA(*p) || CHIFFRE(*p)) p++;
        m->k = T_ID; m->s = copie(d, p - d);
        return p;
    }
    if(CHIFFRE(*p) || (*p == '.' && CHIFFRE(p[1]))) {
        char *f;
        if(*p == '0' && (p[1] | 32) == 'x') { m->num = strtoul(p, &f, 16); m->k = T_INT; p = f; }
        else {
            while(CHIFFRE(*p)) p++;
            if(*p == '.' || (*p | 32) == 'e') {
                float v = strtof(d, &f);
                memcpy(&m->num, &v, 4); m->k = T_FLOAT; p = f;
                if((*p | 32) == 'l') p++;
                if((*p | 32) == 'f') p++;
                return p;
            }
            if((*p | 32) == 'f') { float v = strtof(d, NULL); memcpy(&m->num, &v, 4); m->k = T_FLOAT; return p + 1; }
            m->num = strtoul(d, NULL, *d == '0' ? 8 : 10); m->k = T_INT;
        }
        if((*p | 32) == 'u') { m->k = T_UINT; p++; }
        return p;
    }
    m->k = T_OP; m->op = (unsigned char)*p++;
    if(*p == '=' && strchr("+-*/%<>=!&|^", m->op)) m->op = OP2(m->op, *p++);
    else if((m->op == '+' || m->op == '-' || m->op == '&' || m->op == '|' || m->op == '<' || m->op == '>' || m->op == '^') && *p == m->op) {
        m->op = OP2(m->op, *p++);
        if((m->op == OP2('<', '<') || m->op == OP2('>', '>')) && *p == '=') { p++; m->op = m->op << 8 | '='; }
    }
    return p;
}
static Macro *macro(const char *s) { Macro *m; for(m = macros; m && strcmp(m->name, s); m = m->next) ; return m; }

/* Remplace les macros de m[0..n-1] ; le résultat va à la suite de mots. */
static void etendre(Mot *m, int n) {
    int i, j;
    for(i = 0; i < n; i++) {
        Macro *d = m[i].k == T_ID ? macro(m[i].s) : NULL;
        if(d == NULL || d->busy || (d->fn && !(i + 1 < n && m[i + 1].op == '('))) {
            if(m[i].k == T_ID && !strcmp(m[i].s, "__LINE__")) { m[i].k = T_INT; m[i].num = m[i].line; }
            if(m[i].k == T_ID && !strcmp(m[i].s, "__VERSION__")) { m[i].k = T_INT; m[i].num = 150; }
            ajouter(m[i]);
            continue;
        }
        if(!d->fn) { Mot *c = glAlloc(sizeof(Mot) * (d->n + 1)); memcpy(c, d->m, sizeof(Mot) * d->n); for(j = 0; j < d->n; j++) c[j].line = m[i].line; d->busy = 1; etendre(c, d->n); d->busy = 0; continue; }
        {
            int from[16], len[16], na = 0, depth = 0, k, tot = 0;
            Mot *c;
            for(j = i + 2, from[0] = j; j < n; j++) {
                if(m[j].op == '(') depth++;
                else if(m[j].op == ')' && depth-- == 0) break;
                else if(m[j].op == ',' && depth == 0) { if(na >= 15) glErreur(m[i].line, "trop d'arguments"); len[na] = j - from[na]; from[++na] = j + 1; }
            }
            if(j >= n) glErreur(m[i].line, "macro %s non fermee", d->name);
            len[na] = j - from[na]; na++;
            if(na != d->np && !(d->np == 0 && len[0] == 0)) glErreur(m[i].line, "macro %s : %d arguments au lieu de %d", d->name, na, d->np);
            for(k = 0; k < na; k++) tot += len[k];
            c = glAlloc(sizeof(Mot) * (d->n * (tot + 1) + 1)); tot = 0;
            for(k = 0; k < d->n; k++) {
                int q;
                for(q = 0; q < d->np && !(d->m[k].k == T_ID && !strcmp(d->m[k].s, d->par[q])); q++) ;
                if(q < d->np) { memcpy(c + tot, m + from[q], sizeof(Mot) * len[q]); tot += len[q]; } else c[tot++] = d->m[k];
            }
            for(k = 0; k < tot; k++) c[k].line = m[i].line;
            d->busy = 1; etendre(c, tot); d->busy = 0;
            i = j;
        }
    }
}

/* condition de #if */
static int cpos;
static long cunaire(void);
static int prio(int op) {
    switch(op) {
        case OP2('|','|'): return 1; case OP2('&','&'): return 2; case '|': return 3; case '^': return 4; case '&': return 5;
        case OP2('=','='): case OP2('!','='): return 6; case '<': case '>': case OP2('<','='): case OP2('>','='): return 7;
        case OP2('<','<'): case OP2('>','>'): return 8; case '+': case '-': return 9; case '*': case '/': case '%': return 10;
        case OP2('^','^'): return 1;
    }
    return 0;
}
static long cbin(int min) {
    long a = cunaire();
    while(cpos < nmots && prio(mots[cpos].op) >= min) {
        int op = mots[cpos].op; long b;
        cpos++; b = cbin(prio(op) + 1);
        switch(op) {
            case OP2('|','|'): a = a || b; break; case OP2('&','&'): a = a && b; break; case '|': a |= b; break; case '^': a ^= b; break; case '&': a &= b; break;
            case OP2('=','='): a = a == b; break; case OP2('!','='): a = a != b; break; case '<': a = a < b; break; case '>': a = a > b; break;
            case OP2('<','='): a = a <= b; break; case OP2('>','='): a = a >= b; break; case OP2('<','<'): a <<= b; break; case OP2('>','>'): a >>= b; break;
            case '+': a += b; break; case '-': a -= b; break; case '*': a *= b; break; case '/': a = b ? a / b : 0; break; case '%': a = b ? a % b : 0; break;
        }
    }
    return a;
}
static long cunaire(void) {
    Mot m;
    if(cpos >= nmots) return 0;
    m = mots[cpos++];
    if(m.op == '!') return !cunaire();
    if(m.op == '-') return -cunaire();
    if(m.op == '+') return cunaire();
    if(m.op == '~') return ~cunaire();
    if(m.op == '(') { long v = cbin(1); cpos++; return v; }
    return m.k == T_INT ? (long)m.num : 0;
}
static int condition(const char *p, int line) {
    Mot *l = glAlloc(sizeof(Mot) * 256), m;
    int n = 0, old = nmots, r;
    for(;;) {
        p = mot(p, line, &m);
        if(m.k == T_FIN || n == 256) break;
        if(m.k == T_ID && !strcmp(m.s, "defined")) {
            int par = 0;
            p = mot(p, line, &m);
            if(m.op == '(') { par = 1; p = mot(p, line, &m); }
            m.num = macro(m.s) != NULL; m.k = T_INT;
            if(par) { Mot f; p = mot(p, line, &f); }
        }
        l[n++] = m;
    }
    etendre(l, n);
    cpos = old; r = cbin(1) != 0;
    nmots = old;
    return r;
}

static void preparer(const char *src) {
    size_t n = strlen(src), i, o = 0;
    char *s = glAlloc(n + 2);
    const char *p;
    int line = 1, prof = 0, muet[32] = {0}, pris[32] = {0}, ncour = 0, lcap = 0;
    Mot *cour = NULL;
    /* commentaires et lignes coupées */
    for(i = 0; i < n; ) {
        if(src[i] == '/' && src[i + 1] == '/') while(i < n && src[i] != '\n') i++;
        else if(src[i] == '/' && src[i + 1] == '*') {
            for(i += 2; i < n && !(src[i] == '*' && src[i + 1] == '/'); i++) if(src[i] == '\n') s[o++] = '\n';
            i += 2; s[o++] = ' ';
            if(o > n) o = n;
        }
        else if(src[i] == '\\' && src[i + 1] == '\n') i += 2;
        else s[o++] = src[i++];
    }
    s[o] = 0;
#define MUET (prof > 0 && muet[prof])
    for(p = s; *p; line++) {
        Mot m;
        const char *q = p;
        while(*q == ' ' || *q == '\t' || *q == '\r') q++;
        if(*q == '#') {
            q = mot(q + 1, line, &m);
            /* les lignes déjà lues passent avant la définition */
            if(ncour) { etendre(cour, ncour); ncour = 0; }
            if(!strcmp(m.s, "ifdef") || !strcmp(m.s, "ifndef") || !strcmp(m.s, "if")) {
                int c, dehors = MUET;
                if(prof == 31) glErreur(line, "trop de #if");
                if(m.s[2] == 0) c = dehors ? 0 : condition(q, line);
                else { int non = m.s[2] == 'n'; mot(q, line, &m); c = (macro(m.s) != NULL) != non; }
                prof++; muet[prof] = dehors || !c; pris[prof] = dehors || c;
            } else if(!strcmp(m.s, "elif") || !strcmp(m.s, "else")) {
                if(prof == 0) glErreur(line, "#%s sans #if", m.s);
                if(pris[prof]) muet[prof] = 1;
                else if(m.s[2] == 's' || condition(q, line)) { muet[prof] = 0; pris[prof] = 1; }
            } else if(!strcmp(m.s, "endif")) { if(prof == 0) glErreur(line, "#endif sans #if"); prof--; }
            else if(MUET) ;
            else if(!strcmp(m.s, "define")) {
                Macro *d = glAlloc(sizeof(*d));
                Mot *l = glAlloc(sizeof(Mot) * 1024);
                memset(d, 0, sizeof(*d));
                q = mot(q, line, &m); d->name = m.s; d->m = l;
                if(*q == '(') {
                    d->fn = 1; q = mot(q, line, &m);
                    for(;;) { q = mot(q, line, &m); if(m.k == T_ID && d->np < 16) d->par[d->np++] = m.s; else if(m.op != ',') break; }
                }
                for(;;) { q = mot(q, line, &m); if(m.k == T_FIN) break; if(d->n == 1024) glErreur(line, "macro trop longue"); l[d->n++] = m; }
                d->next = macros; macros = d;
            } else if(!strcmp(m.s, "undef")) { Macro **d; mot(q, line, &m); for(d = &macros; *d; ) if(!strcmp((*d)->name, m.s)) *d = (*d)->next; else d = &(*d)->next; }
            else if(!strcmp(m.s, "error")) glErreur(line, "#error%.60s", q);
        } else if(!MUET) {
            for(;;) {
                q = mot(q, line, &m);
                if(m.k == T_FIN) break;
                if(ncour == lcap) { Mot *c = glAlloc(sizeof(Mot) * (lcap = lcap ? lcap * 2 : 1024)); if(ncour) memcpy(c, cour, ncour * sizeof(Mot)); cour = c; }
                cour[ncour++] = m;
            }
        }
        while(*p && *p != '\n') p++;
        if(*p) p++;
    }
    if(prof) glErreur(line, "#if sans #endif");
    if(ncour) etendre(cour, ncour);
    { Mot fin = {0}; fin.line = line; fin.s = "fin du texte"; ajouter(fin); }
}

/* ---- arbre ---- */
#define M (mots[pos])
static int est(int op) { return M.k == T_OP && M.op == op; }
static int estMot(const char *s) { return M.k == T_ID && !strcmp(M.s, s); }
static int prendre(int op) { if(est(op)) { pos++; return 1; } return 0; }
static int prendreMot(const char *s) { if(estMot(s)) { pos++; return 1; } return 0; }
static void exiger(int op) {
    if(!prendre(op)) glErreur(M.line, "« %c » attendu, trouve « %s%c »", op, M.s, M.k == T_OP ? (M.op > 255 ? M.op >> 8 : M.op) : ' ');
}
static Noeud *nd(int k) { Noeud *n = glAlloc(sizeof(*n)); memset(n, 0, sizeof(*n)); n->k = k; n->line = M.line; return n; }
static const char *nom(void) { if(M.k != T_ID) glErreur(M.line, "nom attendu"); return mots[pos++].s; }

static int nomType(const char *s, Type *t) {
    static const struct { const char *s; Type t; } T[] = {
        {"void",{G_VOID,1,1}},{"bool",{G_BOOL,1,1}},{"int",{G_INT,1,1}},{"uint",{G_UINT,1,1}},{"float",{G_FLOAT,1,1}},{"double",{G_FLOAT,1,1}},
        {"vec2",{G_FLOAT,1,2}},{"vec3",{G_FLOAT,1,3}},{"vec4",{G_FLOAT,1,4}},{"ivec2",{G_INT,1,2}},{"ivec3",{G_INT,1,3}},{"ivec4",{G_INT,1,4}},
        {"uvec2",{G_UINT,1,2}},{"uvec3",{G_UINT,1,3}},{"uvec4",{G_UINT,1,4}},{"bvec2",{G_BOOL,1,2}},{"bvec3",{G_BOOL,1,3}},{"bvec4",{G_BOOL,1,4}},
        {"mat2",{G_FLOAT,2,2}},{"mat3",{G_FLOAT,3,3}},{"mat4",{G_FLOAT,4,4}},{"mat2x2",{G_FLOAT,2,2}},{"mat3x3",{G_FLOAT,3,3}},{"mat4x4",{G_FLOAT,4,4}},
        {"mat2x3",{G_FLOAT,2,3}},{"mat2x4",{G_FLOAT,2,4}},{"mat3x2",{G_FLOAT,3,2}},{"mat3x4",{G_FLOAT,3,4}},{"mat4x2",{G_FLOAT,4,2}},{"mat4x3",{G_FLOAT,4,3}},
        {"sampler2D",{G_SAMPLER,1,1}} };
    unsigned i;
    for(i = 0; i < sizeof(T) / sizeof(*T); i++) if(!strcmp(s, T[i].s)) { *t = T[i].t; return 1; }
    if(!strncmp(s, "sampler", 7) || !strncmp(s, "isampler", 8) || !strncmp(s, "usampler", 8) || !strcmp(s, "struct")) glErreur(M.line, "%s : pas pris en charge", s);
    return 0;
}
static Noeud *expr(void), *affect(void);
static int entier(Noeud *n);
static void crochets(Type *t) {
    if(prendre('[')) {
        if(prendre(']')) { t->arr = -1; return; }
        t->arr = entier(affect());
        if(t->arr <= 0) glErreur(M.line, "taille de tableau invalide");
        exiger(']');
    }
}
/* Taille de tableau : calcul simple sur des entiers écrits. */
static int entier(Noeud *n) {
    if(n->k == E_NUM && n->t.base != G_FLOAT) return n->num;
    if(n->k == E_BIN) { int a = entier(n->a), b = entier(n->b); switch(n->op) { case '+': return a + b; case '-': return a - b; case '*': return a * b; case '/': return b ? a / b : 0; } }
    glErreur(n->line, "taille de tableau : un nombre est attendu");
}
static Noeud *args(int fin) {
    Noeud *l = NULL, **q = &l;
    if(prendre(fin)) return NULL;
    if(estMot("void")) { pos++; exiger(fin); return NULL; }
    do { *q = affect(); q = &(*q)->next; } while(prendre(','));
    exiger(fin);
    return l;
}
static Noeud *primaire(void) {
    Noeud *n;
    Type t;
    if(prendre('(')) { n = expr(); exiger(')'); if(n->next) glErreur(n->line, "liste inattendue"); return n; }
    if(M.k == T_INT || M.k == T_UINT || M.k == T_FLOAT) {
        n = nd(E_NUM); n->num = M.num; n->t = (Type){ M.k == T_FLOAT ? G_FLOAT : M.k == T_INT ? G_INT : G_UINT, 1, 1, 0 };
        pos++; return n;
    }
    if(estMot("true") || estMot("false")) { n = nd(E_NUM); n->t = (Type){ G_BOOL, 1, 1, 0 }; n->num = M.s[0] == 't'; pos++; return n; }
    if(M.k != T_ID) glErreur(M.line, "expression attendue");
    if(nomType(M.s, &t)) { n = nd(E_CTOR); pos++; crochets(&t); exiger('('); n->t = t; n->a = args(')'); return n; }
    if(mots[pos + 1].op == '(') { n = nd(E_CALL); n->name = nom(); pos++; n->a = args(')'); return n; }
    n = nd(E_VAR); n->name = nom();
    return n;
}
static Noeud *suffixe(void) {
    Noeud *n = primaire(), *m;
    for(;;) {
        if(prendre('[')) { m = nd(E_INDEX); m->a = n; m->b = expr(); exiger(']'); n = m; }
        else if(prendre('.')) { m = nd(E_FIELD); m->a = n; m->name = nom(); if(prendre('(')) { exiger(')'); m->op = 1; } n = m; }
        else if(est(OP2('+','+')) || est(OP2('-','-'))) { m = nd(E_POST); m->op = mots[pos++].op; m->a = n; n = m; }
        else return n;
    }
}
static Noeud *unaire(void) {
    if(est('-') || est('+') || est('!') || est('~') || est(OP2('+','+')) || est(OP2('-','-'))) { Noeud *n = nd(E_UN); n->op = mots[pos++].op; n->a = unaire(); return n; }
    return suffixe();
}
static int prioExpr(int op) {       /* en GLSL ^^ est entre || et && */
    if(op == OP2('|','|')) return 1;
    if(op == OP2('^','^')) return 2;
    return prio(op) ? prio(op) + 1 : 0;
}
static Noeud *binaire(int min) {
    Noeud *a = unaire(), *n;
    while(M.k == T_OP && prioExpr(M.op) >= min) { n = nd(E_BIN); n->op = mots[pos++].op; n->a = a; n->b = binaire(prioExpr(n->op) + 1); a = n; }
    return a;
}
static Noeud *affect(void) {
    Noeud *a = binaire(1), *n;
    if(est('?')) { n = nd(E_COND); pos++; n->a = a; n->b = expr(); exiger(':'); n->c = affect(); return n; }
    if(M.k == T_OP && (M.op == '=' || ((M.op & 255) == '=' && !prio(M.op)))) { n = nd(E_ASSIGN); n->op = mots[pos++].op >> 8; if(n->op == 0) n->op = '='; n->a = a; n->b = affect(); return n; }
    return a;
}
static Noeud *expr(void) {
    Noeud *a = affect(), *n;
    while(est(',')) { n = nd(E_SEQ); pos++; n->a = a; n->b = affect(); a = n; }
    return a;
}

static int qualif(int *loc) {
    int q = 0, avant;
    *loc = -1;
    do {
        avant = pos;
        if(prendreMot("const")) q |= Q_CONST;
        else if(prendreMot("in") || prendreMot("attribute")) q |= Q_IN;
        else if(prendreMot("out")) q |= Q_OUT;
        else if(prendreMot("varying")) q |= Q_IN | Q_OUT;
        else if(prendreMot("inout")) q |= Q_IN | Q_OUT;
        else if(prendreMot("uniform")) q |= Q_UNIFORM;
        else if(prendreMot("flat")) q |= Q_FLAT;
        else if(prendreMot("smooth") || prendreMot("centroid") || prendreMot("invariant") || prendreMot("highp") || prendreMot("mediump") || prendreMot("lowp") || prendreMot("precise")) ;
        else if(prendreMot("layout")) {
            exiger('(');
            while(!prendre(')')) { int l = estMot("location"); if(M.k == T_FIN) glErreur(M.line, "layout non ferme"); pos++; if(l && prendre('=')) *loc = M.num; }
        }
    } while(pos != avant);
    return q;
}
static int debutDecl(void) {
    Type t;
    static const char *const q[] = { "const", "highp", "mediump", "lowp", "precise", "struct", 0 };
    int i;
    for(i = 0; q[i]; i++) if(estMot(q[i])) return 1;
    return M.k == T_ID && nomType(M.s, &t) && mots[pos + 1].k == T_ID ? 1 : M.k == T_ID && nomType(M.s, &t) && mots[pos + 1].op == '[' ? 2 : 0;
}
/* Suite de variables après le type ; chaque nœud S_DECL en déclare une. */
static Noeud *variables(Type t, int q, int loc) {
    Noeud *l = NULL, **f = &l;
    do {
        Noeud *n = nd(S_DECL);
        n->t = t; n->qual = q; n->loc = loc; n->name = nom();
        crochets(&n->t);
        if(prendre('=')) {
            if(prendre('{')) { n->a = nd(E_CTOR); n->a->t = n->t; n->a->a = args('}'); }
            else n->a = affect();
        }
        *f = n; f = &n->next;
    } while(prendre(','));
    exiger(';');
    return l;
}
static Type typeDe(void) {
    Type t;
    if(M.k != T_ID || !nomType(M.s, &t)) glErreur(M.line, "type attendu, trouve « %s »", M.s);
    pos++; crochets(&t);
    return t;
}
static Noeud *instr(void);
static Noeud *bloc(void) {
    Noeud *n = nd(S_BLOCK), **f = &n->a;
    while(!prendre('}')) { if(M.k == T_FIN) glErreur(M.line, "accolade non fermee"); *f = instr(); while(*f) f = &(*f)->next; }
    return n;
}
static Noeud *declOuExpr(void) {
    int d = debutDecl(), loc;
    if(d == 2) {        /* type[] nom, ou constructeur type[](...) */
        int k = pos + 1;
        while(mots[k].k != T_FIN && mots[k].op != ']') k++;
        if(mots[k + 1].k != T_ID) d = 0;
    }
    if(d) { int q = qualif(&loc); Type t = typeDe(); return variables(t, q, loc); }
    { Noeud *n = nd(S_EXPR); n->a = expr(); exiger(';'); return n; }
}
static Noeud *instr(void) {
    Noeud *n;
    if(prendre('{')) return bloc();
    if(prendre(';')) return nd(S_BLOCK);
    if(estMot("if")) { n = nd(S_IF); pos++; exiger('('); n->a = expr(); exiger(')'); n->b = instr(); if(prendreMot("else")) n->c = instr(); return n; }
    if(estMot("for")) {
        n = nd(S_FOR); pos++; exiger('(');
        if(!prendre(';')) n->a = declOuExpr();
        if(!est(';')) n->b = expr();
        exiger(';');
        if(!est(')')) n->c = expr();
        exiger(')'); n->d = instr(); return n;
    }
    if(estMot("while")) { n = nd(S_WHILE); pos++; exiger('('); n->b = expr(); exiger(')'); n->d = instr(); return n; }
    if(estMot("do")) { n = nd(S_DO); pos++; n->d = instr(); if(!prendreMot("while")) glErreur(M.line, "while attendu"); exiger('('); n->b = expr(); exiger(')'); exiger(';'); return n; }
    if(estMot("return")) { n = nd(S_RETURN); pos++; if(!est(';')) n->a = expr(); exiger(';'); return n; }
    if(estMot("break")) { n = nd(S_BREAK); pos++; exiger(';'); return n; }
    if(estMot("continue")) { n = nd(S_CONTINUE); pos++; exiger(';'); return n; }
    if(estMot("discard")) { n = nd(S_DISCARD); pos++; exiger(';'); return n; }
    if(estMot("switch")) glErreur(M.line, "switch : pas pris en charge");
    return declOuExpr();
}

void glLire(const char *src, Unite *u) {
    Noeud **g = &u->globals;
    Fonction **f = &u->fns;
    macros = NULL; mots = NULL; nmots = cap = pos = 0;
    u->globals = NULL; u->fns = NULL;
    preparer(src);
    while(M.k != T_FIN) {
        int q, loc;
        Type t;
        if(prendre(';')) continue;
        if(prendreMot("precision")) { while(!prendre(';')) { if(M.k == T_FIN) glErreur(M.line, "« ; » attendu"); pos++; } continue; }
        q = qualif(&loc);
        if(q == 0 && prendre(';')) continue;                /* layout(...) in; */
        if(M.k == T_ID && mots[pos + 1].op == '{') glErreur(M.line, "bloc %s : pas pris en charge", M.s);
        if(q && (est(';'))) { pos++; continue; }
        if((q & ~Q_FLAT) == 0 && M.k == T_ID && !strncmp(M.s, "gl_", 3)) { pos++; exiger(';'); continue; }   /* invariant gl_Position; */
        t = typeDe();
        if(M.k == T_ID && mots[pos + 1].op == '(') {
            Fonction *fn = glAlloc(sizeof(*fn));
            Noeud **p = &fn->params;
            memset(fn, 0, sizeof(*fn));
            fn->name = nom(); fn->t = t; pos++;
            if(estMot("void") && mots[pos + 1].op == ')') pos++;
            while(!prendre(')')) {
                Noeud *n = nd(S_DECL);
                n->qual = qualif(&loc); n->t = typeDe();
                n->name = M.k == T_ID ? nom() : ""; crochets(&n->t);
                if(!est(')')) exiger(',');
                *p = n; p = &n->next;
            }
            if(prendre(';')) continue;                      /* annonce seule */
            exiger('{'); fn->body = bloc();
            *f = fn; f = &fn->next;
        } else { *g = variables(t, q, loc); while(*g) g = &(*g)->next; }
    }
}
