/* Interpréteur minimal.
 *
 * STUBS de la bibliothèque standard (aucune classe du JDK n'est chargée) ;
 * ils sont reconnus par les noms et descripteurs lus dans la constant pool :
 *   getstatic     java/lang/System.out            -> référence PrintStream
 *   new           java/lang/StringBuilder         -> tampon C de taille fixe
 *   new           exceptions de la table exc_classes -> classe + message
 *   invokespecial java/lang/StringBuilder.<init>()V   -> rien à faire
 *   invokespecial java/lang/Object.<init>()V          -> rien à faire
 *   invokespecial <init>()V et <init>(String)V des exceptions connues
 *   invokevirtual java/lang/StringBuilder.append(String), append(I), append(Z)
 *   invokevirtual java/lang/StringBuilder.toString()
 *   invokevirtual java/io/PrintStream.println(String), println(I), println(Z)
 *                 et println()
 *   invokevirtual getMessage() des exceptions connues
 *
 * Une seule classe utilisateur est chargée : celle qui contient main. Ses
 * champs, ses méthodes et ses instances sont gérés ; elle ne peut hériter
 * que de java/lang/Object. Types gérés : int, boolean, byte, short, char
 * (tous stockés comme int), références et int[].
 * Tout le reste provoque une erreur explicite.
 *
 * Les chaînes sont écrites telles quelles, en "modified UTF-8" (JVMS 4.4.7) :
 * identique à l'UTF-8 sauf pour U+0000 et les caractères hors du BMP. */
#include <string.h>
#include "interp.h"

#define ACC_STATIC 0x0008

enum kind { V_NONE, V_INT, V_NULL, V_STR, V_SB, V_STDOUT, V_OBJ, V_ARR, V_EXC };

/* Exceptions connues, avec leur classe parente (indice dans la table). */
enum exc_id { E_THROWABLE, E_EXCEPTION, E_RUNTIME, E_ARITH, E_NPE, E_INDEX,
              E_ARRAY_INDEX, E_NEG_SIZE, E_COUNT };

static const struct {
    const char *name;
    int parent;
} exc_classes[E_COUNT] = {
    { "java/lang/Throwable", -1 },
    { "java/lang/Exception", E_THROWABLE },
    { "java/lang/RuntimeException", E_EXCEPTION },
    { "java/lang/ArithmeticException", E_RUNTIME },
    { "java/lang/NullPointerException", E_RUNTIME },
    { "java/lang/IndexOutOfBoundsException", E_RUNTIME },
    { "java/lang/ArrayIndexOutOfBoundsException", E_INDEX },
    { "java/lang/NegativeArraySizeException", E_RUNTIME }
};

typedef struct {
    enum kind kind;
    int32_t i;          /* V_INT : valeur ; V_SB, V_OBJ, V_ARR, V_EXC : indice */
    const char *s;      /* V_STR */
    size_t n;           /* V_STR : longueur */
} value;

typedef struct {
    size_t len;
    char buf[INTERP_SB_CAP];
} builder;

typedef struct {
    size_t start;       /* première case dans arr_cells */
    int32_t len;
} int_array;

typedef struct {
    int cls;            /* enum exc_id */
    value msg;          /* V_STR ou V_NULL */
    int msg_unknown;    /* le message du JDK n'est pas reproduit */
} exception;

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
    /* champs de la classe : valeur si statique, rang dans l'objet sinon */
    value statics[INTERP_FIELD_MAX];
    int field_slot[INTERP_FIELD_MAX];
    int inst_fields;               /* champs par instance */
    value obj_cells[INTERP_OBJ_CELLS];  /* objet i : à partir de i * inst_fields */
    int obj_count;
    int32_t arr_cells[INTERP_ARR_CELLS];
    size_t arr_used;
    int_array arr[INTERP_ARR_MAX];
    int arr_count;
    exception exc[INTERP_EXC_MAX];
    int exc_count;
    value pending;                 /* exception en cours de propagation */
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
    if (!cp_is(m, idx, CP_CLASS)) return 0;
    idx = m->cf->cp[idx].ref1;
    return cp_is(m, idx, CP_UTF8) ? idx : 0;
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

/* Copie `n` octets dans l'arène et en fait une String. */
static int new_string(vm *m, const char *s, size_t n, value *v) {
    /* au moins un octet : deux String distinctes ont deux adresses distinctes */
    size_t need = n ? n : 1;
    if (need > INTERP_ARENA_CAP - m->arena_len)
        return fail("mémoire de chaînes épuisée");
    memcpy(m->arena + m->arena_len, s, n);
    memset(v, 0, sizeof *v);
    v->kind = V_STR;
    v->s = m->arena + m->arena_len;
    v->n = n;
    m->arena_len += need;
    return 0;
}

/* Valeur par défaut d'un champ (JVMS 2.3, 2.4) ; V_NONE si type non géré. */
static value default_value(const vm *m, uint16_t desc) {
    value v;
    memset(&v, 0, sizeof v);
    if (cp_is(m, desc, CP_UTF8) && m->cf->cp[desc].utf8_len > 0) {
        switch (m->cf->cp[desc].utf8[0]) {
        case 'I': case 'Z': case 'B': case 'S': case 'C': v.kind = V_INT; break;
        case 'L': case '[': v.kind = V_NULL; break;
        default: break;
        }
    }
    return v;
}

/* Constante int ou String de la pool (ldc, ConstantValue). */
static int load_const(const vm *m, uint16_t idx, value *v) {
    memset(v, 0, sizeof *v);
    if (cp_is(m, idx, CP_STRING)) {
        uint16_t u = m->cf->cp[idx].ref1;
        if (!cp_is(m, u, CP_UTF8)) return fail("chaîne invalide");
        v->kind = V_STR;
        v->s = (const char *)m->cf->cp[u].utf8;
        v->n = m->cf->cp[u].utf8_len;
    } else if (cp_is(m, idx, CP_INTEGER)) {
        v->kind = V_INT;
        v->i = (int32_t)m->cf->cp[idx].value;
    } else {
        return fail("constante de type non géré");
    }
    return 0;
}

/* Attribue un rang aux champs d'instance et initialise les statiques. */
static int init_fields(vm *m) {
    uint16_t k, j;

    if (m->cf->field_count > INTERP_FIELD_MAX) return fail("trop de champs");
    for (k = 0; k < m->cf->field_count; k++) {
        const member *f = &m->cf->fields[k];
        if (!(f->access_flags & ACC_STATIC)) {
            m->field_slot[k] = m->inst_fields++;
            continue;
        }
        m->statics[k] = default_value(m, f->desc_idx);
        if (m->statics[k].kind == V_NONE) continue;  /* erreur à l'accès */
        for (j = 0; j < f->attr_count; j++) {
            const attribute *a = &m->attrs[f->attr_start + j];
            if (!classfile_utf8_eq(m->cf, a->name_idx, "ConstantValue")) continue;
            if (a->length != 2) return fail("ConstantValue invalide");
            if (load_const(m, be16(a->data), &m->statics[k]) != 0) return -1;
        }
    }
    return 0;
}

static int new_object(vm *m, value *v) {
    int k, base;

    if (!classfile_utf8_eq(m->cf, class_name(m, m->cf->super_class),
                           "java/lang/Object"))
        return fail("new : héritage non géré");
    if (m->obj_count >= INTERP_OBJ_MAX ||
        (m->obj_count + 1) * m->inst_fields > INTERP_OBJ_CELLS)
        return fail("mémoire d'objets épuisée");
    base = m->obj_count * m->inst_fields;
    for (k = 0; k < m->cf->field_count; k++) {
        const member *f = &m->cf->fields[k];
        if (!(f->access_flags & ACC_STATIC))
            m->obj_cells[base + m->field_slot[k]] = default_value(m, f->desc_idx);
    }
    v->kind = V_OBJ;
    v->i = m->obj_count++;
    return 0;
}

/* Indice d'une classe dans exc_classes, ou -1. */
static int exc_find(const vm *m, uint16_t name) {
    int k;
    for (k = 0; k < E_COUNT; k++)
        if (classfile_utf8_eq(m->cf, name, exc_classes[k].name)) return k;
    return -1;
}

/* Crée une exception ; `msg` peut être NULL. */
static int new_exc(vm *m, int cls, const char *msg, value *v) {
    exception *e;
    if (m->exc_count >= INTERP_EXC_MAX) return fail("trop d'exceptions");
    e = &m->exc[m->exc_count];
    memset(e, 0, sizeof *e);
    e->cls = cls;
    e->msg.kind = V_NULL;
    if (msg && new_string(m, msg, strlen(msg), &e->msg) != 0) return -1;
    memset(v, 0, sizeof *v);
    v->kind = V_EXC;
    v->i = m->exc_count++;
    return 0;
}

/* NullPointerException levée par la VM : le JDK lui donne un message détaillé
 * qui n'est pas reproduit ici. */
static int new_npe(vm *m, value *v) {
    if (new_exc(m, E_NPE, NULL, v) != 0) return -1;
    m->exc[v->i].msg_unknown = 1;
    return 0;
}

/* Cherche un gestionnaire pour l'exception `cls` levée à `pc` (JVMS 2.10).
 * La table suit le code ; ses bornes ont été vérifiées par
 * classfile_get_code. Retourne 1 si trouvé, 0 sinon, -1 si erreur. */
static int find_handler(const vm *m, const code_attr *code, uint32_t pc,
                        int cls, uint32_t *handler) {
    const uint8_t *t = code->code + code->code_length;
    uint16_t n = be16(t), k;

    for (k = 0, t += 2; k < n; k++, t += 8) {
        uint16_t type = be16(t + 6);
        if (pc < be16(t) || pc >= be16(t + 2)) continue;
        if (type != 0) {
            /* une classe inconnue ne peut pas correspondre : toutes les
             * parentes des exceptions connues sont dans la table */
            int want = exc_find(m, class_name(m, type)), c = cls;
            if (want < 0) continue;
            while (c >= 0 && c != want) c = exc_classes[c].parent;
            if (c < 0) continue;
        }
        *handler = be16(t + 4);
        if (*handler >= code->code_length) return fail("gestionnaire invalide");
        return 1;
    }
    return 0;
}

/* Indice du champ de la classe utilisateur désigné par `r`, ou -1. */
static int find_field(const vm *m, const memref *r, int is_static) {
    int k;
    if (!utf8_same(m, r->class_name, class_name(m, m->cf->this_class)))
        return fail("champ d'une classe externe non géré");
    for (k = 0; k < m->cf->field_count; k++) {
        const member *f = &m->cf->fields[k];
        if (!(f->access_flags & ACC_STATIC) == !is_static &&
            utf8_same(m, f->name_idx, r->name) &&
            utf8_same(m, f->desc_idx, r->desc))
            return k;
    }
    return fail("champ introuvable");
}

/* Vérifie qu'une valeur est compatible avec le descripteur d'un champ. */
static int check_field(const vm *m, const memref *r, const value *v) {
    enum kind d = default_value(m, r->desc).kind;
    if (d == V_NONE) return fail("champ long, float ou double non géré");
    if (v->kind == V_NONE || (d == V_INT) != (v->kind == V_INT))
        return fail("type de champ inattendu");
    return 0;
}

static int same_ref(const value *a, const value *b) {
    if (a->kind != b->kind) return 0;
    if (a->kind == V_STR) return a->s == b->s && a->n == b->n;
    return a->i == b->i;
}

/* execute retourne 0 si OK, -1 en cas d'erreur, 1 si une exception Java sort
 * de la méthode (elle est alors dans m->pending). */
static int execute(vm *m, const member *method, const value *args, int nargs,
                   int depth, value *result);

/* Appelle une méthode de la classe utilisateur. Les arguments (et `this` pour
 * une méthode d'instance) sont retirés de la pile. Mêmes retours qu'execute,
 * avec 1 aussi pour un appel sur null. `v` vaut V_NONE après un appel void. */
static int call_user(vm *m, const memref *r, int is_static, value *stack,
                     int *sp, int depth, value *v) {
    const member *target = NULL;
    int n, k, rc;
    char ret;

    memset(v, 0, sizeof *v);
    if (!utf8_same(m, r->class_name, class_name(m, m->cf->this_class))) {
        fprintf(stderr, "interp : méthode externe non gérée : %.*s.%.*s%.*s\n",
                (int)m->cf->cp[r->class_name].utf8_len,
                (const char *)m->cf->cp[r->class_name].utf8,
                (int)m->cf->cp[r->name].utf8_len,
                (const char *)m->cf->cp[r->name].utf8,
                (int)m->cf->cp[r->desc].utf8_len,
                (const char *)m->cf->cp[r->desc].utf8);
        return -1;
    }
    for (k = 0; k < m->cf->method_count; k++) {
        const member *c = &m->cf->methods[k];
        if (!(c->access_flags & ACC_STATIC) == !is_static &&
            utf8_same(m, c->name_idx, r->name) &&
            utf8_same(m, c->desc_idx, r->desc)) {
            target = c;
            break;
        }
    }
    if (!target) return fail("méthode introuvable");
    if (parse_desc(m, r->desc, &n, &ret) != 0)
        return fail("descripteur de méthode non géré");
    if (!is_static) n++;
    if (n > *sp) return fail("pile vide");
    *sp -= n;
    if (!is_static && stack[*sp].kind != V_OBJ) {
        if (stack[*sp].kind != V_NULL) return fail("receveur inattendu");
        return new_npe(m, &m->pending) != 0 ? -1 : 1;
    }
    /* les arguments sont au sommet de la pile, dans l'ordre */
    rc = execute(m, target, stack + *sp, n, depth + 1, v);
    if (rc != 0) return rc;
    if ((ret == 'V') != (v->kind == V_NONE))
        return fail("type de retour incohérent");
    return 0;
}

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
/* Lève une exception Java depuis l'instruction courante. */
#define THROW(cls, msg) do { if (new_exc(m, (cls), (msg), &v) != 0) return -1; \
                             goto throw_exc; } while (0)
#define THROW_NPE() do { if (new_npe(m, &v) != 0) return -1; \
                         goto throw_exc; } while (0)

static int execute(vm *m, const member *method, const value *args, int nargs,
                   int depth, value *result) {
    code_attr code;
    value stack[INTERP_STACK_MAX];
    value locals[INTERP_LOCALS_MAX];
    value a, b, v;
    uint32_t pc = 0, op_pc, handler;
    int sp = 0, i, rc;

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
        op_pc = pc;
        op = code.code[pc++];
        memset(&v, 0, sizeof v);

        if (op >= 0x02 && op <= 0x08) {          /* iconst_m1 .. iconst_5 */
            v.kind = V_INT;
            v.i = (int32_t)op - 3;
            PUSH(v);
            continue;
        }

        /* ifeq .. if_acmpne, goto, ifnull, ifnonnull */
        if ((op >= 0x99 && op <= 0xa7) || op == 0xc6 || op == 0xc7) {
            int taken;
            NEED(2);
            if (op == 0xa7) {
                taken = 1;
            } else if (op >= 0xc6) {
                POP(a);
                if (a.kind == V_INT || a.kind == V_NONE)
                    return fail("référence attendue");
                taken = (a.kind == V_NULL) == (op == 0xc6);
            } else if (op >= 0xa5) {
                POP(b);
                POP(a);
                if (a.kind == V_INT || a.kind == V_NONE ||
                    b.kind == V_INT || b.kind == V_NONE)
                    return fail("référence attendue");
                taken = same_ref(&a, &b) == (op == 0xa5);
            } else {
                int32_t y = 0;
                if (op >= 0x9f) {                /* if_icmp* : deux opérandes */
                    POPK(b, V_INT);
                    y = b.i;
                }
                POPK(a, V_INT);
                switch (op >= 0x9f ? op - 0x9f : op - 0x99) {
                case 0:  taken = a.i == y; break;
                case 1:  taken = a.i != y; break;
                case 2:  taken = a.i < y;  break;
                case 3:  taken = a.i >= y; break;
                case 4:  taken = a.i > y;  break;
                default: taken = a.i <= y; break;
                }
            }
            if (taken) {
                /* décalage signé, relatif au début de l'instruction */
                long t = (long)op_pc + (int16_t)be16(code.code + pc);
                if (t < 0 || t >= (long)code.code_length)
                    return fail("saut hors du code");
                pc = (uint32_t)t;
            } else {
                pc += 2;
            }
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
        case 0x00:                                       /* nop */
            break;
        case 0x01:                                       /* aconst_null */
            v.kind = V_NULL;
            PUSH(v);
            break;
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
        case 0x12:                                       /* ldc */
        case 0x13: {                                     /* ldc_w */
            uint16_t idx;
            NEED(op == 0x12 ? 1 : 2);
            idx = op == 0x12 ? code.code[pc] : be16(code.code + pc);
            pc += op == 0x12 ? 1 : 2;
            if (load_const(m, idx, &v) != 0) return -1;
            PUSH(v);
            break;
        }
        case 0x2e:                                       /* iaload */
        case 0x4f: {                                     /* iastore */
            const int_array *t;
            int32_t *cell;
            if (op == 0x4f) POPK(v, V_INT);
            POPK(b, V_INT);
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_ARR) return fail("tableau int attendu");
            t = &m->arr[a.i];
            if (b.i < 0 || b.i >= t->len) {
                char msg[64];
                sprintf(msg, "Index %ld out of bounds for length %ld",
                        (long)b.i, (long)t->len);
                THROW(E_ARRAY_INDEX, msg);
            }
            cell = &m->arr_cells[t->start + (size_t)b.i];
            if (op == 0x4f) {
                *cell = v.i;
            } else {
                v.kind = V_INT;
                v.i = *cell;
                PUSH(v);
            }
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
        case 0x5a:                                       /* dup_x1 */
            POP(b);
            POP(a);
            PUSH(b);
            PUSH(a);
            PUSH(b);
            break;
        case 0x5b:                                       /* dup_x2 */
            POP(b);
            POP(a);
            POP(v);
            PUSH(b);
            PUSH(v);
            PUSH(a);
            PUSH(b);
            break;
        case 0x5c:                                       /* dup2 */
            POP(b);
            POP(a);
            PUSH(a);
            PUSH(b);
            PUSH(a);
            PUSH(b);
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
        case 0x6c:                                       /* idiv */
        case 0x70:                                       /* irem */
            POPK(b, V_INT);
            POPK(a, V_INT);
            if (b.i == 0) THROW(E_ARITH, "/ by zero");
            v.kind = V_INT;
            if (b.i == -1)  /* MIN_VALUE / -1 déborde : indéfini en C */
                v.i = op == 0x6c ? (int32_t)(0u - (uint32_t)a.i) : 0;
            else
                v.i = op == 0x6c ? a.i / b.i : a.i % b.i;
            PUSH(v);
            break;
        case 0x74:                                       /* ineg */
            POPK(v, V_INT);
            v.i = (int32_t)(0u - (uint32_t)v.i);
            PUSH(v);
            break;
        case 0x78:                                       /* ishl */
        case 0x7a:                                       /* ishr */
        case 0x7c:                                       /* iushr */
        case 0x7e:                                       /* iand */
        case 0x80:                                       /* ior */
        case 0x82: {                                     /* ixor */
            uint32_t x, n;
            POPK(b, V_INT);
            POPK(a, V_INT);
            x = (uint32_t)a.i;
            n = (uint32_t)b.i & 31u;
            v.kind = V_INT;
            switch (op) {
            case 0x78: x <<= n; break;
            case 0x7a: x = a.i < 0 ? ~(~x >> n) : x >> n; break;
            case 0x7c: x >>= n; break;
            case 0x7e: x &= (uint32_t)b.i; break;
            case 0x80: x |= (uint32_t)b.i; break;
            default:   x ^= (uint32_t)b.i; break;
            }
            v.i = (int32_t)x;
            PUSH(v);
            break;
        }
        case 0x84:                                       /* iinc */
        case 0xc4: {                                     /* wide iinc */
            int slot, delta;
            if (op == 0x84) {
                NEED(2);
                slot = code.code[pc];
                delta = (int8_t)code.code[pc + 1];
                pc += 2;
            } else {
                NEED(5);
                if (code.code[pc] != 0x84) return fail("wide : forme non gérée");
                slot = be16(code.code + pc + 1);
                delta = (int16_t)be16(code.code + pc + 3);
                pc += 5;
            }
            if (slot >= code.max_locals || locals[slot].kind != V_INT)
                return fail("iinc : variable locale invalide");
            locals[slot].i = (int32_t)((uint32_t)locals[slot].i + (uint32_t)delta);
            break;
        }
        case 0xb0:                                       /* areturn */
            POP(v);
            if (v.kind == V_INT || v.kind == V_NONE)
                return fail("référence attendue");
            *result = v;
            return 0;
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
            if (ref_is(m, &r, "java/lang/System", "out", "Ljava/io/PrintStream;")) {
                v.kind = V_STDOUT;
            } else {
                int f = find_field(m, &r, 1);
                if (f < 0) return -1;
                v = m->statics[f];
                if (check_field(m, &r, &v) != 0) return -1;
            }
            PUSH(v);
            break;
        }
        case 0xb3: {                                     /* putstatic */
            memref r;
            int f;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_FIELDREF, &r) != 0) return -1;
            pc += 2;
            if ((f = find_field(m, &r, 1)) < 0) return -1;
            POP(v);
            if (check_field(m, &r, &v) != 0) return -1;
            m->statics[f] = v;
            break;
        }
        case 0xb4:                                       /* getfield */
        case 0xb5: {                                     /* putfield */
            memref r;
            value *cell;
            int f;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_FIELDREF, &r) != 0) return -1;
            pc += 2;
            if ((f = find_field(m, &r, 0)) < 0) return -1;
            if (op == 0xb5) POP(v);
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_OBJ) return fail("objet attendu");
            cell = &m->obj_cells[a.i * m->inst_fields + m->field_slot[f]];
            if (op == 0xb4) v = *cell;
            if (check_field(m, &r, &v) != 0) return -1;
            if (op == 0xb5) *cell = v;
            else PUSH(v);
            break;
        }
        case 0xbb: {                                     /* new */
            uint16_t cls;
            int e;
            NEED(2);
            cls = class_name(m, be16(code.code + pc));
            pc += 2;
            if (classfile_utf8_eq(m->cf, cls, "java/lang/StringBuilder")) {
                if (m->sb_count >= INTERP_SB_MAX) return fail("trop de StringBuilder");
                m->sb[m->sb_count].len = 0;
                v.kind = V_SB;
                v.i = m->sb_count++;
            } else if (utf8_same(m, cls, class_name(m, m->cf->this_class))) {
                if (new_object(m, &v) != 0) return -1;
            } else if ((e = exc_find(m, cls)) >= 0) {
                if (new_exc(m, e, NULL, &v) != 0) return -1;
            } else {
                return fail("new : classe non gérée");
            }
            PUSH(v);
            break;
        }
        case 0xbc:                                       /* newarray */
            NEED(1);
            if (code.code[pc++] != 10) return fail("newarray : seul int est géré");
            POPK(a, V_INT);
            if (a.i < 0) {
                char msg[16];
                sprintf(msg, "%ld", (long)a.i);
                THROW(E_NEG_SIZE, msg);
            }
            if (m->arr_count >= INTERP_ARR_MAX ||
                (size_t)a.i > INTERP_ARR_CELLS - m->arr_used)
                return fail("mémoire de tableaux épuisée");
            /* les cases sont déjà à zéro : elles ne sont jamais réutilisées */
            m->arr[m->arr_count].start = m->arr_used;
            m->arr[m->arr_count].len = a.i;
            m->arr_used += (size_t)a.i;
            v.kind = V_ARR;
            v.i = m->arr_count++;
            PUSH(v);
            break;
        case 0xbe:                                       /* arraylength */
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_ARR) return fail("tableau int attendu");
            v.kind = V_INT;
            v.i = m->arr[a.i].len;
            PUSH(v);
            break;
        case 0xbf:                                       /* athrow */
            POP(v);
            if (v.kind == V_NULL) THROW_NPE();
            if (v.kind != V_EXC) return fail("athrow : exception attendue");
            goto throw_exc;
        case 0xb7: {                                     /* invokespecial */
            memref r;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_METHODREF, &r) != 0) return -1;
            pc += 2;
            if (ref_is(m, &r, "java/lang/StringBuilder", "<init>", "()V")) {
                POPK(a, V_SB);
            } else if (ref_is(m, &r, "java/lang/Object", "<init>", "()V")) {
                POPK(a, V_OBJ);
            } else if (exc_find(m, r.class_name) >= 0 &&
                       classfile_utf8_eq(m->cf, r.name, "<init>")) {
                if (classfile_utf8_eq(m->cf, r.desc, "(Ljava/lang/String;)V")) {
                    POP(b);
                    if (b.kind != V_STR && b.kind != V_NULL)
                        return fail("String attendue");
                    POPK(a, V_EXC);
                    m->exc[a.i].msg = b;
                } else if (classfile_utf8_eq(m->cf, r.desc, "()V")) {
                    POPK(a, V_EXC);
                } else {
                    return fail("constructeur d'exception non géré");
                }
            } else {
                rc = call_user(m, &r, 0, stack, &sp, depth, &v);
                if (rc < 0) return -1;
                if (rc > 0) { v = m->pending; goto throw_exc; }
                if (v.kind != V_NONE) PUSH(v);
            }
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
                POPK(b, V_SB);
                if (new_string(m, m->sb[b.i].buf, m->sb[b.i].len, &v) != 0)
                    return -1;
                PUSH(v);
            } else if (ref_is(m, &r, "java/lang/StringBuilder", "append",
                              "(Z)Ljava/lang/StringBuilder;")) {
                POPK(a, V_INT);
                POPK(b, V_SB);
                if (sb_append(&m->sb[b.i], a.i ? "true" : "false",
                              a.i ? 4 : 5) != 0) return -1;
                PUSH(b);
            } else if (ref_is(m, &r, "java/io/PrintStream", "println", "(Z)V")) {
                POPK(a, V_INT);
                POPK(b, V_STDOUT);
                fputs(a.i ? "true\n" : "false\n", m->out);
            } else if (exc_find(m, r.class_name) >= 0 &&
                       classfile_utf8_eq(m->cf, r.name, "getMessage") &&
                       classfile_utf8_eq(m->cf, r.desc, "()Ljava/lang/String;")) {
                POP(a);
                if (a.kind == V_NULL) THROW_NPE();
                if (a.kind != V_EXC) return fail("exception attendue");
                if (m->exc[a.i].msg_unknown)
                    return fail("getMessage : message de NullPointerException non géré");
                PUSH(m->exc[a.i].msg);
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
                rc = call_user(m, &r, 0, stack, &sp, depth, &v);
                if (rc < 0) return -1;
                if (rc > 0) { v = m->pending; goto throw_exc; }
                if (v.kind != V_NONE) PUSH(v);
            }
            break;
        }
        case 0xb8: {                                     /* invokestatic */
            memref r;
            NEED(2);
            if (resolve(m, be16(code.code + pc), CP_METHODREF, &r) != 0) return -1;
            pc += 2;
            rc = call_user(m, &r, 1, stack, &sp, depth, &v);
            if (rc < 0) return -1;
            if (rc > 0) { v = m->pending; goto throw_exc; }
            if (v.kind != V_NONE) PUSH(v);
            break;
        }
        default:
            fprintf(stderr, "interp : opcode 0x%02x non géré (pc=%lu)\n",
                    op, (unsigned long)op_pc);
            return -1;
        }
        continue;

throw_exc:                       /* `v` contient l'exception levée à op_pc */
        rc = find_handler(m, &code, op_pc, m->exc[v.i].cls, &handler);
        if (rc < 0) return -1;
        if (rc == 0) {
            m->pending = v;
            return 1;
        }
        sp = 0;
        PUSH(v);
        pc = handler;
    }
}

/* Affiche l'exception non attrapée comme le JDK, sans la trace d'appels. */
static void report_uncaught(const vm *m) {
    const exception *e = &m->exc[m->pending.i];
    const char *p;

    fputs("Exception in thread \"main\" ", stderr);
    for (p = exc_classes[e->cls].name; *p; p++)
        fputc(*p == '/' ? '.' : *p, stderr);
    if (e->msg.kind == V_STR)
        fprintf(stderr, ": %.*s", (int)e->msg.n, e->msg.s);
    fputc('\n', stderr);
}

/* Exécute une méthode statique (<clinit> ou main) ; 1 si elle est absente. */
static int run_static(vm *m, const char *name, const char *desc,
                      const value *args, int nargs) {
    value result;
    uint16_t k;
    int rc;

    memset(&result, 0, sizeof result);
    for (k = 0; k < m->cf->method_count; k++) {
        const member *c = &m->cf->methods[k];
        if (!(c->access_flags & ACC_STATIC) ||
            !classfile_utf8_eq(m->cf, c->name_idx, name) ||
            !classfile_utf8_eq(m->cf, c->desc_idx, desc)) continue;
        rc = execute(m, c, args, nargs, 0, &result);
        if (rc > 0) report_uncaught(m);
        return rc == 0 ? 0 : -1;
    }
    return 1;
}

int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out) {
    static vm m;  /* trop gros pour la pile d'un petit système */
    value arg;
    int rc;

    memset(&m, 0, sizeof m);
    m.cf = cf;
    m.attrs = attrs;
    m.data = data;
    m.out = out;
    if (index_pool(&m, len) != 0 || init_fields(&m) != 0) return -1;

    if (run_static(&m, "<clinit>", "()V", NULL, 0) < 0) return -1;

    memset(&arg, 0, sizeof arg);
    arg.kind = V_NULL;  /* String[] args : tableaux de références non gérés */
    rc = run_static(&m, "main", "([Ljava/lang/String;)V", &arg, 1);
    return rc > 0 ? fail("méthode main introuvable") : rc;
}
