/* Interpréteur minimal.
 *
 * STUBS de la bibliothèque standard (aucune classe du JDK n'est chargée) ;
 * ils sont reconnus par les noms et descripteurs lus dans la constant pool :
 *   getstatic     java/lang/System.out            -> référence PrintStream
 *   new           java/lang/StringBuilder         -> tampon C de taille fixe
 *   invokespecial java/lang/StringBuilder.<init>()V   -> rien à faire
 *   invokespecial java/lang/Object.<init>()V          -> rien à faire
 *   invokevirtual java/lang/StringBuilder.append(String) et append(I)
 *   invokevirtual java/lang/StringBuilder.toString()
 *   invokevirtual java/io/PrintStream.println(String), println(I), println()
 * Tout le reste provoque une erreur explicite.
 *
 * Les chaînes sont écrites telles quelles, en "modified UTF-8" (JVMS 4.4.7) :
 * identique à l'UTF-8 sauf pour U+0000 et les caractères hors du BMP. */
#include <string.h>
#include "interp.h"

#define ACC_STATIC 0x0008

enum kind { V_NONE, V_INT, V_NULL, V_STR, V_SB, V_STDOUT };

typedef struct {
    enum kind kind;
    int32_t i;          /* V_INT : valeur ; V_SB : indice du tampon */
    const char *s;      /* V_STR */
    size_t n;           /* V_STR : longueur */
} value;

typedef struct {
    size_t len;
    char buf[INTERP_SB_CAP];
} builder;

typedef struct {
    const classfile *cf;
    const attribute *attrs;
    const uint8_t *data;
    FILE *out;
    size_t cp_off[INTERP_CP_MAX];  /* position du corps de chaque entrée */
    builder sb[INTERP_SB_MAX];
    int sb_count;
    char arena[INTERP_ARENA_CAP];
    size_t arena_len;
} vm;

/* Référence symbolique résolue (Fieldref / Methodref). */
typedef struct {
    uint16_t class_name, name, desc;  /* index d'entrées UTF8 */
} memref;

static int fail(const char *msg) {
    fprintf(stderr, "interp : %s\n", msg);
    return -1;
}

static uint16_t be16(const uint8_t *p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

/* Relit la constant pool (déjà validée par classfile_parse) pour noter la
 * position de chaque entrée. */
static int index_pool(vm *m, size_t len) {
    size_t p = 10;  /* magic, minor, major, cp_count */
    uint16_t i;

    if (m->cf->cp_count > INTERP_CP_MAX) return fail("constant pool trop grande");
    for (i = 1; i < m->cf->cp_count; i++) {
        uint8_t tag = m->cf->cp[i].tag;
        size_t size;
        if (p >= len) return fail("constant pool tronquée");
        p++;
        m->cp_off[i] = p;
        switch (tag) {
        case CP_UTF8:          size = 2u + m->cf->cp[i].utf8_len; break;
        case CP_LONG:
        case CP_DOUBLE:        size = 8; break;
        case CP_CLASS:
        case CP_STRING:
        case CP_METHOD_TYPE:
        case CP_MODULE:
        case CP_PACKAGE:       size = 2; break;
        case CP_METHOD_HANDLE: size = 3; break;
        default:               size = 4; break;
        }
        if (size > len - p) return fail("constant pool tronquée");
        p += size;
        if (tag == CP_LONG || tag == CP_DOUBLE) m->cp_off[++i] = 0;
    }
    return 0;
}

static int cp_is(const vm *m, uint16_t idx, uint8_t tag) {
    return idx > 0 && idx < m->cf->cp_count && m->cf->cp[idx].tag == tag;
}

/* Index UTF8 du nom d'une entrée CP_CLASS, ou 0. */
static uint16_t class_name(const vm *m, uint16_t idx) {
    return cp_is(m, idx, CP_CLASS) ? m->cf->cp[idx].ref1 : 0;
}

static int resolve(const vm *m, uint16_t idx, uint8_t tag, memref *r) {
    const uint8_t *p;
    uint16_t nat;

    if (!cp_is(m, idx, tag)) return fail("référence de membre invalide");
    p = m->data + m->cp_off[idx];
    r->class_name = class_name(m, be16(p));
    nat = be16(p + 2);
    if (!r->class_name || !cp_is(m, nat, CP_NAME_AND_TYPE))
        return fail("référence de membre invalide");
    p = m->data + m->cp_off[nat];
    r->name = be16(p);
    r->desc = be16(p + 2);
    if (!cp_is(m, r->name, CP_UTF8) || !cp_is(m, r->desc, CP_UTF8))
        return fail("NameAndType invalide");
    return 0;
}

static int ref_is(const vm *m, const memref *r, const char *cls,
                  const char *name, const char *desc) {
    return classfile_utf8_eq(m->cf, r->class_name, cls) &&
           classfile_utf8_eq(m->cf, r->name, name) &&
           classfile_utf8_eq(m->cf, r->desc, desc);
}

static int utf8_same(const vm *m, uint16_t a, uint16_t b) {
    const cp_entry *x, *y;
    if (!cp_is(m, a, CP_UTF8) || !cp_is(m, b, CP_UTF8)) return 0;
    x = &m->cf->cp[a];
    y = &m->cf->cp[b];
    return x->utf8_len == y->utf8_len &&
           memcmp(x->utf8, y->utf8, x->utf8_len) == 0;
}

/* Nombre d'arguments d'un descripteur (JVMS 4.3.3). long et double (deux
 * slots) et float ne sont pas gérés. */
static int parse_desc(const vm *m, uint16_t desc, int *nargs, char *ret) {
    const uint8_t *d = m->cf->cp[desc].utf8;
    size_t len = m->cf->cp[desc].utf8_len, p = 1;
    int n = 0;

    if (len < 3 || d[0] != '(') return -1;
    while (p < len && d[p] != ')') {
        while (p < len && d[p] == '[') p++;
        if (p >= len) return -1;
        if (d[p] == 'L') {
            while (p < len && d[p] != ';') p++;
            if (p >= len) return -1;
        } else if (!strchr("IZBCS", d[p]) || d[p] == 0) {
            if (d[p - 1] != '[') return -1;
        }
        p++;
        n++;
    }
    if (p + 1 >= len) return -1;
    *nargs = n;
    *ret = (char)d[p + 1];
    return 0;
}

static int sb_append(builder *b, const char *s, size_t n) {
    if (n > INTERP_SB_CAP - b->len) return fail("StringBuilder plein");
    memcpy(b->buf + b->len, s, n);
    b->len += n;
    return 0;
}

static int execute(vm *m, const member *method, const value *args, int nargs,
                   int depth, value *result);

/* Macros locales à execute : toute erreur quitte la fonction. */
#define NEED(n)  do { if (pc + (n) > code.code_length) \
                          return fail("instruction tronquée"); } while (0)
#define PUSH(v)  do { if (sp >= code.max_stack) \
                          return fail("débordement de pile"); \
                      stack[sp++] = (v); } while (0)
#define POP(v)   do { if (sp <= 0) return fail("pile vide"); \
                      (v) = stack[--sp]; } while (0)
#define POPK(v, k) do { POP(v); if ((v).kind != (k)) \
                          return fail("type d'opérande inattendu"); } while (0)

static int execute(vm *m, const member *method, const value *args, int nargs,
                   int depth, value *result) {
    code_attr code;
    value stack[INTERP_STACK_MAX];
    value locals[INTERP_LOCALS_MAX];
    value a, b, v;
    uint32_t pc = 0;
    int sp = 0, i;

    if (depth >= INTERP_DEPTH_MAX) return fail("pile d'appels trop profonde");
    if (classfile_get_code(m->cf, method, m->attrs, &code) != 0)
        return fail("méthode sans attribut Code");
    if (code.max_stack > INTERP_STACK_MAX ||
        code.max_locals > INTERP_LOCALS_MAX || nargs > code.max_locals)
        return fail("frame trop grande ou incohérente");

    memset(locals, 0, sizeof locals);
    for (i = 0; i < nargs; i++) locals[i] = args[i];

    for (;;) {
        uint8_t op;
        NEED(1);
        op = code.code[pc++];
        memset(&v, 0, sizeof v);

        if (op >= 0x02 && op <= 0x08) {          /* iconst_m1 .. iconst_5 */
            v.kind = V_INT;
            v.i = (int32_t)op - 3;
            PUSH(v);
            continue;
        }

        /* iload, aload, istore, astore et leurs formes _0.._3 */
        if (op == 0x15 || op == 0x19 || (op >= 0x1a && op <= 0x1d) ||
            (op >= 0x2a && op <= 0x2d) || op == 0x36 || op == 0x3a ||
            (op >= 0x3b && op <= 0x3e) || (op >= 0x4b && op <= 0x4e)) {
            int store = op >= 0x36;
            int is_int = op == 0x15 || op == 0x36 ||
                         (op >= 0x1a && op <= 0x1d) ||
                         (op >= 0x3b && op <= 0x3e);
            int slot;
            if (op == 0x15 || op == 0x19 || op == 0x36 || op == 0x3a) {
                NEED(1);
                slot = code.code[pc++];
            } else if (op >= 0x4b) slot = op - 0x4b;
            else if (op >= 0x3b) slot = op - 0x3b;
            else if (op >= 0x2a) slot = op - 0x2a;
            else slot = op - 0x1a;
            if (slot >= code.max_locals) return fail("variable locale hors limites");
            if (store) {
                POP(v);
                if ((v.kind == V_INT) != is_int) return fail("type à stocker inattendu");
                locals[slot] = v;
            } else {
                v = locals[slot];
                if (v.kind == V_NONE || (v.kind == V_INT) != is_int)
                    return fail("type de variable locale inattendu");
                PUSH(v);
            }
            continue;
        }

        switch (op) {
        case 0x10:                                       /* bipush */
            NEED(1);
            v.kind = V_INT;
            v.i = (int8_t)code.code[pc++];
            PUSH(v);
            break;
        case 0x11:                                       /* sipush */
            NEED(2);
            v.kind = V_INT;
            v.i = (int16_t)be16(code.code + pc);
            pc += 2;
            PUSH(v);
            break;
        case 0x12: {                                     /* ldc */
            uint16_t idx;
            NEED(1);
            idx = code.code[pc++];
            if (cp_is(m, idx, CP_STRING)) {
                uint16_t u = m->cf->cp[idx].ref1;
                if (!cp_is(m, u, CP_UTF8)) return fail("chaîne invalide");
                v.kind = V_STR;
                v.s = (const char *)m->cf->cp[u].utf8;
                v.n = m->cf->cp[u].utf8_len;
            } else if (cp_is(m, idx, CP_INTEGER)) {
                const uint8_t *p = m->data + m->cp_off[idx];
                v.kind = V_INT;
                v.i = (int32_t)(((uint32_t)be16(p) << 16) | be16(p + 2));
            } else {
                return fail("ldc : constante non gérée");
            }
            PUSH(v);
            break;
        }
        case 0x57:                                       /* pop */
            POP(v);
            break;
        case 0x59:                                       /* dup */
            POP(v);
            PUSH(v);
            PUSH(v);
            break;
        case 0x60:                                       /* iadd */
        case 0x64:                                       /* isub */
        case 0x68: {                                     /* imul */
            /* calcul non signé : débordement modulo 2^32 comme en Java */
            uint32_t x, y;
            POPK(b, V_INT);
            POPK(a, V_INT);
            x = (uint32_t)a.i;
            y = (uint32_t)b.i;
            v.kind = V_INT;
            v.i = (int32_t)(op == 0x60 ? x + y : op == 0x64 ? x - y : x * y);
            PUSH(v);
            break;
        }
        case 0xac:                                       /* ireturn */
            POPK(v, V_INT);
            *result = v;
            return 0;
        case 0xb1:                                       /* return */
            result->kind = V_NONE;
            return 0;
        case 0xb2: {                                     /* getstatic */
            memref r;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_FIELDREF, &r) != 0) return -1;
            pc += 2;
            if (!ref_is(m, &r, "java/lang/System", "out", "Ljava/io/PrintStream;"))
                return fail("getstatic : champ non géré");
            v.kind = V_STDOUT;
            PUSH(v);
            break;
        }
        case 0xbb:                                       /* new */
            NEED(2);
            if (!classfile_utf8_eq(m->cf, class_name(m, be16(code.code + pc)),
                                   "java/lang/StringBuilder"))
                return fail("new : classe non gérée");
            pc += 2;
            if (m->sb_count >= INTERP_SB_MAX) return fail("trop de StringBuilder");
            m->sb[m->sb_count].len = 0;
            v.kind = V_SB;
            v.i = m->sb_count++;
            PUSH(v);
            break;
        case 0xb7: {                                     /* invokespecial */
            memref r;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_METHODREF, &r) != 0) return -1;
            pc += 2;
            POP(v);
            if (!((v.kind == V_SB &&
                   ref_is(m, &r, "java/lang/StringBuilder", "<init>", "()V")) ||
                  ref_is(m, &r, "java/lang/Object", "<init>", "()V")))
                return fail("invokespecial : méthode non gérée");
            break;
        }
        case 0xb6: {                                     /* invokevirtual */
            memref r;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_METHODREF, &r) != 0) return -1;
            pc += 2;
            if (ref_is(m, &r, "java/lang/StringBuilder", "append",
                       "(Ljava/lang/String;)Ljava/lang/StringBuilder;")) {
                POP(a);
                POPK(b, V_SB);
                if (a.kind == V_NULL) { a.s = "null"; a.n = 4; }
                else if (a.kind != V_STR) return fail("append : String attendue");
                if (sb_append(&m->sb[b.i], a.s, a.n) != 0) return -1;
                PUSH(b);
            } else if (ref_is(m, &r, "java/lang/StringBuilder", "append",
                              "(I)Ljava/lang/StringBuilder;")) {
                char num[16];
                POPK(a, V_INT);
                POPK(b, V_SB);
                sprintf(num, "%ld", (long)a.i);
                if (sb_append(&m->sb[b.i], num, strlen(num)) != 0) return -1;
                PUSH(b);
            } else if (ref_is(m, &r, "java/lang/StringBuilder", "toString",
                              "()Ljava/lang/String;")) {
                const builder *s;
                POPK(b, V_SB);
                s = &m->sb[b.i];
                if (s->len > INTERP_ARENA_CAP - m->arena_len)
                    return fail("mémoire de chaînes épuisée");
                memcpy(m->arena + m->arena_len, s->buf, s->len);
                v.kind = V_STR;
                v.s = m->arena + m->arena_len;
                v.n = s->len;
                m->arena_len += s->len;
                PUSH(v);
            } else if (ref_is(m, &r, "java/io/PrintStream", "println",
                              "(Ljava/lang/String;)V")) {
                POP(a);
                POPK(b, V_STDOUT);
                if (a.kind == V_NULL) { a.s = "null"; a.n = 4; }
                else if (a.kind != V_STR) return fail("println : String attendue");
                fwrite(a.s, 1, a.n, m->out);
                fputc('\n', m->out);
            } else if (ref_is(m, &r, "java/io/PrintStream", "println", "(I)V")) {
                POPK(a, V_INT);
                POPK(b, V_STDOUT);
                fprintf(m->out, "%ld\n", (long)a.i);
            } else if (ref_is(m, &r, "java/io/PrintStream", "println", "()V")) {
                POPK(b, V_STDOUT);
                fputc('\n', m->out);
            } else {
                return fail("invokevirtual : méthode non gérée");
            }
            break;
        }
        case 0xb8: {                                     /* invokestatic */
            memref r;
            const member *target = NULL;
            int n, k;
            char ret;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_METHODREF, &r) != 0) return -1;
            pc += 2;
            if (!utf8_same(m, r.class_name, class_name(m, m->cf->this_class)))
                return fail("invokestatic : classe externe non gérée");
            for (k = 0; k < m->cf->method_count; k++) {
                const member *c = &m->cf->methods[k];
                if ((c->access_flags & ACC_STATIC) &&
                    utf8_same(m, c->name_idx, r.name) &&
                    utf8_same(m, c->desc_idx, r.desc)) {
                    target = c;
                    break;
                }
            }
            if (!target) return fail("invokestatic : méthode introuvable");
            if (parse_desc(m, r.desc, &n, &ret) != 0 || n > sp)
                return fail("invokestatic : descripteur non géré");
            sp -= n;
            v.kind = V_NONE;
            /* les arguments sont au sommet de la pile, dans l'ordre */
            if (execute(m, target, stack + sp, n, depth + 1, &v) != 0) return -1;
            if ((ret == 'V') != (v.kind == V_NONE))
                return fail("type de retour incohérent");
            if (ret != 'V') PUSH(v);
            break;
        }
        default:
            fprintf(stderr, "interp : opcode 0x%02x non géré (pc=%lu)\n",
                    op, (unsigned long)(pc - 1));
            return -1;
        }
    }
}

int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out) {
    static vm m;  /* trop gros pour la pile d'un petit système */
    value arg, result;
    uint16_t k;

    memset(&m, 0, sizeof m);
    m.cf = cf;
    m.attrs = attrs;
    m.data = data;
    m.out = out;
    if (index_pool(&m, len) != 0) return -1;

    memset(&arg, 0, sizeof arg);
    memset(&result, 0, sizeof result);
    arg.kind = V_NULL;  /* String[] args : pas encore de tableaux */

    for (k = 0; k < cf->method_count; k++) {
        const member *c = &cf->methods[k];
        if ((c->access_flags & ACC_STATIC) &&
            classfile_utf8_eq(cf, c->name_idx, "main") &&
            classfile_utf8_eq(cf, c->desc_idx, "([Ljava/lang/String;)V"))
            return execute(&m, c, &arg, 1, 0, &result);
    }
    return fail("méthode main introuvable");
}
