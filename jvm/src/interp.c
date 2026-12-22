/* Interpréteur minimal.
 *
 * Les classes autres que la classe main sont chargées à la demande par le
 * chargeur fourni (interp_set_loader) et leur bytecode est exécuté. Les
 * chaînes, les exceptions et les tableaux sont de vrais objets : String a ses
 * champs `value` et `coder`, une exception est une instance de sa classe.
 *
 * STUBS par type de valeur (le bytecode du JDK n'est pas exécuté) :
 *   java/lang/System.out     référence PrintStream : println(String), (I), (Z)
 *                            et println(). Le vrai champ est rempli par
 *                            System.initPhase1, qui demande le système de
 *                            fichiers, les propriétés et les threads.
 *   java/lang/StringBuilder  tampon C de taille fixe : <init>(), append(String),
 *                            append(I), append(Z), toString().
 *   java/lang/Object.<init>  rien à faire.
 *
 * STUBS de méthodes : table `stubs` plus bas, avec la raison de chacun.
 *
 * Types gérés : int, boolean, byte, short, char (tous stockés comme int),
 * références, tableaux de boolean, byte, char, int et de références. long,
 * float et double se limitent à ce que demandent les initialiseurs du JDK
 * rencontrés : constantes, champs, arguments et résultats d'appel, i2l, ladd,
 * land, lshl, dreturn.
 * Tout le reste provoque une erreur explicite.
 *
 * Écart avec la JVM : une exception qui sort d'un <clinit> arrête le programme
 * (pas d'ExceptionInInitializerError). */
#include <string.h>
#include "interp.h"

#define ACC_PRIVATE   0x0002
#define ACC_STATIC    0x0008
#define ACC_NATIVE    0x0100
#define ACC_INTERFACE 0x0200
#define ACC_ABSTRACT  0x0400

/* long et double occupent deux valeurs (pile, variables locales, champs) : le
 * mot de poids fort, V_LONG ou V_DOUBLE, puis le mot de poids faible, V_LOW.
 * float et double sont gardés sous forme de bits IEEE 754.
 * Tout ce qui suit V_INT est une référence. */
enum kind { V_NONE, V_FLOAT, V_LONG, V_DOUBLE, V_LOW,
            V_INT, V_NULL, V_REF, V_SB, V_STDOUT, V_CLASS };

typedef struct {
    enum kind kind;
    int32_t i;    /* V_INT : valeur ; V_REF, V_SB, V_CLASS : indice */
} value;

static int is_ref(const value *v) { return v->kind > V_INT; }
static int is_wide(const value *v) { return v->kind == V_LONG || v->kind == V_DOUBLE; }

/* Assemble ou sépare les deux mots d'un long ou d'un double. */
static uint64_t wide_bits(const value *hi, const value *lo) {
    return (uint64_t)(uint32_t)hi->i << 32 | (uint32_t)lo->i;
}

static void set_wide(value v[2], enum kind kind, uint64_t bits) {
    v[0].kind = kind;
    v[0].i = (int32_t)(uint32_t)(bits >> 32);
    v[1].kind = V_LOW;
    v[1].i = (int32_t)(uint32_t)(bits & 0xffffffffu);
}

typedef struct {
    size_t len;
    uint16_t buf[INTERP_SB_CAP];
} builder;

typedef struct {
    int cls;
    size_t start;     /* dans cells, ou dans bytes (tableau de primitifs) */
    int32_t len;      /* nombre de champs, ou longueur du tableau */
    int msg_unknown;  /* exception dont le message du JDK n'est pas reproduit */
} object;

enum init_state { INIT_NO, INIT_RUNNING, INIT_DONE };

typedef struct {
    const char *name;       /* forme interne, non terminée par '\0' */
    size_t name_len;
    const classfile *cf;    /* NULL : tableau, primitif ou version réduite */
    classfile own;          /* stockage de *cf pour les classes chargées */
    const attribute *attrs;
    const uint8_t *data;
    size_t cp_base;         /* première entrée dans cp_cache */
    size_t field_base;      /* premier champ dans field_slot */
    int super;              /* indice de classe, ou -1 */
    size_t iface_start;     /* interfaces directes, dans ifaces */
    int iface_count;
    int inst_cells;         /* champs par instance, hérités compris */
    char elem;              /* tableau : 1er caractère du type d'élément */
    int elem_cls;           /* tableau de références : classe des éléments */
    int has_stubs;          /* au moins une entrée dans `stubs` */
    enum init_state init;
} class_info;

/* Résultat de la résolution d'une entrée de constant pool ; a = 0 si elle
 * n'est pas encore résolue. Class : a = classe + 1. String : a = objet + 1.
 * Fieldref, Methodref : a = classe déclarante + 1, b = rang du membre ;
 * a = -1 pour System.out. */
typedef struct {
    int32_t a, b;
} cp_ref;

typedef struct {
    const uint8_t *utf8;
    size_t n;
    int32_t obj;
} interned;

typedef struct {
    FILE *out;
    interp_loader load;
    void *load_ctx;

    class_info cls[INTERP_CLASS_MAX];
    int cls_count;
    uint8_t class_bytes[INTERP_CLASS_BYTES];
    size_t class_bytes_used;
    cp_entry cp[INTERP_CP_POOL];
    size_t cp_used;
    cp_ref cp_cache[INTERP_CP_POOL];
    size_t cp_cache_used;
    member members[INTERP_MEMBER_POOL];
    size_t members_used;
    attribute attrs[INTERP_ATTR_POOL];
    size_t attrs_used;
    int32_t field_slot[INTERP_MEMBER_POOL]; /* rang dans l'objet, ou case de
                                             * cells pour un champ statique */
    size_t field_slot_used;
    int ifaces[INTERP_IFACE_POOL];
    size_t ifaces_used;
    char names[INTERP_NAME_BYTES];
    size_t names_used;

    builder sb[INTERP_SB_MAX];
    int sb_count;
    object obj[INTERP_OBJ_MAX];
    int obj_count;
    value cells[INTERP_CELLS];
    size_t cells_used;
    uint8_t bytes[INTERP_BYTES];
    size_t bytes_used;
    interned intern[INTERP_INTERN_MAX];
    int intern_count;
    uint16_t units[65536];         /* décodage d'un littéral (u2 octets max) */

    int object_cls, string_cls;
    int str_value, str_coder;      /* rangs des champs de String */
    value pending;                 /* exception en cours de propagation */
} vm;

/* Référence symbolique (Fieldref / Methodref) : index dans la constant pool. */
typedef struct {
    uint16_t cls;               /* CP_CLASS */
    uint16_t name, desc;        /* CP_UTF8 */
} memref;

static interp_loader user_loader;
static void *user_loader_ctx;

void interp_set_loader(interp_loader load, void *ctx) {
    user_loader = load;
    user_loader_ctx = ctx;
}

static int fail(const char *msg) {
    fprintf(stderr, "interp : %s\n", msg);
    return -1;
}

static int fail_name(const char *msg, const char *name, size_t n) {
    fprintf(stderr, "interp : %s : %.*s\n", msg, (int)n, name);
    return -1;
}

static uint16_t be16(const uint8_t *p) {
    return (uint16_t)((p[0] << 8) | p[1]);
}

/* --- Constant pool -------------------------------------------------------- */

static int cp_is(const classfile *cf, uint16_t idx, uint8_t tag) {
    return idx > 0 && idx < cf->cp_count && cf->cp[idx].tag == tag;
}

/* Index UTF8 du nom d'une entrée CP_CLASS, ou 0. */
static uint16_t class_name(const classfile *cf, uint16_t idx) {
    if (!cp_is(cf, idx, CP_CLASS)) return 0;
    idx = cf->cp[idx].ref1;
    return cp_is(cf, idx, CP_UTF8) ? idx : 0;
}

/* Position dans le fichier de l'entrée `stop` de la constant pool (déjà validée
 * par classfile_parse), ou de sa fin si stop vaut cp_count. */
static size_t pool_offset(const classfile *cf, uint16_t stop) {
    size_t p = 10;  /* magic, minor, major, cp_count */
    uint16_t i;
    for (i = 1; i < stop; i++) {
        switch (cf->cp[i].tag) {
        case CP_UTF8:          p += 3u + cf->cp[i].utf8_len; break;
        case CP_LONG:
        case CP_DOUBLE:        p += 9; i++; break;
        case CP_CLASS:
        case CP_STRING:
        case CP_METHOD_TYPE:
        case CP_MODULE:
        case CP_PACKAGE:       p += 3; break;
        case CP_METHOD_HANDLE: p += 4; break;
        default:               p += 5; break;
        }
    }
    return p;
}

static int read_memref(const classfile *cf, uint16_t idx, memref *r) {
    uint16_t nat;
    if (!cp_is(cf, idx, CP_FIELDREF) && !cp_is(cf, idx, CP_METHODREF) &&
        !cp_is(cf, idx, CP_INTERFACE_METHODREF))
        return fail("référence de membre invalide");
    r->cls = cf->cp[idx].ref1;
    nat = cf->cp[idx].ref2;
    if (!class_name(cf, r->cls) || !cp_is(cf, nat, CP_NAME_AND_TYPE))
        return fail("référence de membre invalide");
    r->name = cf->cp[nat].ref1;
    r->desc = cf->cp[nat].ref2;
    if (!cp_is(cf, r->name, CP_UTF8) || !cp_is(cf, r->desc, CP_UTF8))
        return fail("NameAndType invalide");
    return 0;
}

static int member_is(const classfile *cf, const memref *r,
                     const char *name, const char *desc) {
    return classfile_utf8_eq(cf, r->name, name) &&
           classfile_utf8_eq(cf, r->desc, desc);
}

static int ref_is(const classfile *cf, const memref *r, const char *cls,
                  const char *name, const char *desc) {
    return classfile_utf8_eq(cf, class_name(cf, r->cls), cls) &&
           member_is(cf, r, name, desc);
}

/* Compare deux UTF8, éventuellement de deux classes différentes. */
static int utf8_same(const classfile *ca, uint16_t a,
                     const classfile *cb, uint16_t b) {
    const cp_entry *x, *y;
    if (!cp_is(ca, a, CP_UTF8) || !cp_is(cb, b, CP_UTF8)) return 0;
    x = &ca->cp[a];
    y = &cb->cp[b];
    return x->utf8_len == y->utf8_len &&
           memcmp(x->utf8, y->utf8, x->utf8_len) == 0;
}

static int fail_ref(const char *msg, const classfile *cf, const memref *r) {
    const cp_entry *c = &cf->cp[class_name(cf, r->cls)];
    const cp_entry *n = &cf->cp[r->name], *d = &cf->cp[r->desc];
    fprintf(stderr, "interp : %s : %.*s.%.*s %.*s\n", msg,
            (int)c->utf8_len, (const char *)c->utf8,
            (int)n->utf8_len, (const char *)n->utf8,
            (int)d->utf8_len, (const char *)d->utf8);
    return -1;
}

/* Nombre d'arguments d'un descripteur (JVMS 4.3.3). long et double
 * comptent pour deux. */
static int parse_desc(const classfile *cf, uint16_t desc, int *nargs, char *ret) {
    const uint8_t *d = cf->cp[desc].utf8;
    size_t len = cf->cp[desc].utf8_len, p = 1;
    int n = 0;

    if (len < 3 || d[0] != '(') return -1;
    while (p < len && d[p] != ')') {
        while (p < len && d[p] == '[') p++;
        if (p >= len) return -1;
        if (d[p] == 'L') {
            while (p < len && d[p] != ';') p++;
            if (p >= len) return -1;
        } else if ((d[p] == 'J' || d[p] == 'D') && d[p - 1] != '[') {
            n++;
        }
        p++;
        n++;
    }
    if (p + 1 >= len) return -1;
    *nargs = n;
    *ret = (char)d[p + 1];
    return 0;
}

/* --- Classes --------------------------------------------------------------- */

static int class_is(const vm *m, int c, const char *name) {
    return m->cls[c].name_len == strlen(name) &&
           memcmp(m->cls[c].name, name, m->cls[c].name_len) == 0;
}

static int find_class(vm *m, const char *name, size_t n);

static int find_class_z(vm *m, const char *name) {
    return find_class(m, name, strlen(name));
}

/* Classe désignée par une entrée CP_CLASS, ou -1. */
static int resolve_class(vm *m, int c, uint16_t idx) {
    const class_info *ci = &m->cls[c];
    const cp_entry *e;
    cp_ref *cache;
    int r;

    if (!class_name(ci->cf, idx)) return fail("référence de classe invalide");
    cache = &m->cp_cache[ci->cp_base + idx];
    if (cache->a > 0) return cache->a - 1;
    e = &ci->cf->cp[class_name(ci->cf, idx)];
    r = find_class(m, (const char *)e->utf8, e->utf8_len);
    if (r >= 0) cache->a = r + 1;
    return r;
}

/* s est-elle t, une sous-classe de t ou une implémentation de t ? (JVMS,
 * instanceof) */
static int is_assignable(const vm *m, int s, int t) {
    const class_info *a = &m->cls[s], *b = &m->cls[t];
    int k;

    if (s == t || t == m->object_cls) return 1;
    if (a->elem && b->elem)
        return a->elem_cls >= 0 && b->elem_cls >= 0 &&
               is_assignable(m, a->elem_cls, b->elem_cls);
    if (a->elem)
        return class_is(m, t, "java/lang/Cloneable") ||
               class_is(m, t, "java/io/Serializable");
    if (a->super >= 0 && is_assignable(m, a->super, t)) return 1;
    for (k = 0; k < a->iface_count; k++)
        if (is_assignable(m, m->ifaces[a->iface_start + (size_t)k], t)) return 1;
    return 0;
}

/* Valeur par défaut d'un champ (JVMS 2.3, 2.4), premier mot ; V_NONE si le
 * descripteur est invalide. */
static value default_value(const classfile *cf, uint16_t desc) {
    value v;
    memset(&v, 0, sizeof v);
    if (cp_is(cf, desc, CP_UTF8) && cf->cp[desc].utf8_len > 0) {
        switch (cf->cp[desc].utf8[0]) {
        case 'I': case 'Z': case 'B': case 'S': case 'C': v.kind = V_INT; break;
        case 'L': case '[': v.kind = V_NULL; break;
        case 'J': v.kind = V_LONG; break;
        case 'D': v.kind = V_DOUBLE; break;
        case 'F': v.kind = V_FLOAT; break;
        default: break;
        }
    }
    return v;
}

/* Met un champ à sa valeur par défaut. Retourne son nombre de cases. */
static int clear_field(value *cell, const classfile *cf, uint16_t desc) {
    cell[0] = default_value(cf, desc);
    if (!is_wide(&cell[0])) return 1;
    set_wide(cell, cell[0].kind, 0);
    return 2;
}

/* --- Objets, tableaux et chaînes ------------------------------------------- */

static int alloc_object(vm *m, int cls, size_t start, int32_t len, value *v) {
    object *o;
    if (m->obj_count >= INTERP_OBJ_MAX) return fail("trop d'objets");
    o = &m->obj[m->obj_count];
    o->cls = cls;
    o->start = start;
    o->len = len;
    o->msg_unknown = 0;
    v->kind = V_REF;
    v->i = m->obj_count++;
    return 0;
}

/* Instance dont tous les champs, hérités compris, ont leur valeur par défaut. */
static int new_object(vm *m, int cls, value *v) {
    const class_info *ci = &m->cls[cls];
    size_t base = m->cells_used;
    int c;

    if ((size_t)ci->inst_cells > INTERP_CELLS - base)
        return fail("mémoire d'objets épuisée");
    for (c = cls; c >= 0; c = m->cls[c].super) {
        const classfile *cf = m->cls[c].cf;
        uint16_t k;
        if (!cf) continue;
        for (k = 0; k < cf->field_count; k++)
            if (!(cf->fields[k].access_flags & ACC_STATIC))
                clear_field(&m->cells[base + (size_t)
                                      m->field_slot[m->cls[c].field_base + k]],
                            cf, cf->fields[k].desc_idx);
    }
    m->cells_used += (size_t)ci->inst_cells;
    return alloc_object(m, cls, base, ci->inst_cells, v);
}

/* Taille d'un élément de tableau de primitifs, 0 si non géré. */
static size_t elem_size(char elem) {
    switch (elem) {
    case 'Z': case 'B': return 1;
    case 'C':           return 2;
    case 'I':           return 4;
    default:            return 0;
    }
}

static int is_ref_elem(char elem) { return elem == 'L' || elem == '['; }

/* `len` doit être positif ou nul. */
static int new_array(vm *m, int cls, int32_t len, value *v) {
    char elem = m->cls[cls].elem;
    size_t size = elem_size(elem), start;
    int32_t k;

    if (is_ref_elem(elem)) {
        start = m->cells_used;
        if ((size_t)len > INTERP_CELLS - start)
            return fail("mémoire de tableaux épuisée");
        for (k = 0; k < len; k++) {
            m->cells[start + (size_t)k].kind = V_NULL;
            m->cells[start + (size_t)k].i = 0;
        }
        m->cells_used += (size_t)len;
    } else {
        if (size == 0) return fail("type de tableau non géré");
        start = (m->bytes_used + 3) & ~(size_t)3;
        if (start > INTERP_BYTES || (size_t)len > (INTERP_BYTES - start) / size)
            return fail("mémoire de tableaux épuisée");
        /* déjà à zéro : les octets ne sont jamais réutilisés */
        m->bytes_used = start + (size_t)len * size;
    }
    return alloc_object(m, cls, start, len, v);
}

/* `k` doit être dans les bornes. */
static value load_elem(const vm *m, const object *o, int32_t k) {
    const uint8_t *p;
    uint16_t c;
    value v;

    v.kind = V_INT;
    switch (m->cls[o->cls].elem) {
    case 'Z': case 'B':
        v.i = (int8_t)m->bytes[o->start + (size_t)k];
        return v;
    case 'C':
        p = m->bytes + o->start + (size_t)k * 2;
        memcpy(&c, p, 2);
        v.i = c;
        return v;
    case 'I':
        p = m->bytes + o->start + (size_t)k * 4;
        memcpy(&v.i, p, 4);
        return v;
    default:
        return m->cells[o->start + (size_t)k];
    }
}

static void store_elem(vm *m, const object *o, int32_t k, value v) {
    uint16_t c = (uint16_t)v.i;
    switch (m->cls[o->cls].elem) {
    case 'Z': m->bytes[o->start + (size_t)k] = (uint8_t)(v.i & 1); break;
    case 'B': m->bytes[o->start + (size_t)k] = (uint8_t)v.i; break;
    case 'C': memcpy(m->bytes + o->start + (size_t)k * 2, &c, 2); break;
    case 'I': memcpy(m->bytes + o->start + (size_t)k * 4, &v.i, 4); break;
    default:  m->cells[o->start + (size_t)k] = v; break;
    }
}

/* Crée une String à partir d'unités UTF-16 : un octet par caractère si tous
 * sont < 256 (coder 0), sinon deux octets petit-boutistes (coder 1, accord
 * avec le stub StringUTF16.isBigEndian). */
static int new_string(vm *m, const uint16_t *s, size_t n, value *v) {
    value arr, coder;
    size_t k;
    uint8_t *p;
    int cls;

    coder.kind = V_INT;
    coder.i = 0;
    for (k = 0; k < n; k++) if (s[k] > 0xff) coder.i = 1;
    if ((cls = find_class_z(m, "[B")) < 0 ||
        new_array(m, cls, (int32_t)(n << coder.i), &arr) != 0) return -1;
    p = m->bytes + m->obj[arr.i].start;
    for (k = 0; k < n; k++) {
        if (coder.i) {
            p[2 * k] = (uint8_t)(s[k] & 0xff);
            p[2 * k + 1] = (uint8_t)(s[k] >> 8);
        } else {
            p[k] = (uint8_t)s[k];
        }
    }
    if (new_object(m, m->string_cls, v) != 0) return -1;
    m->cells[m->obj[v->i].start + (size_t)m->str_value] = arr;
    m->cells[m->obj[v->i].start + (size_t)m->str_coder] = coder;
    return 0;
}

static int new_string_ascii(vm *m, const char *s, value *v) {
    size_t n = strlen(s), k;
    for (k = 0; k < n; k++) m->units[k] = (uint8_t)s[k];
    return new_string(m, m->units, n, v);
}

/* Décode du "modified UTF-8" (JVMS 4.4.7) dans m->units. */
static int decode_utf8(vm *m, const uint8_t *s, size_t n, size_t *count) {
    size_t p = 0, k = 0;
    while (p < n) {
        unsigned b = s[p];
        if (b < 0x80) {
            m->units[k++] = (uint16_t)b;
            p++;
        } else if ((b & 0xe0) == 0xc0 && n - p >= 2) {
            m->units[k++] = (uint16_t)((b & 0x1f) << 6 | (s[p + 1] & 0x3f));
            p += 2;
        } else if ((b & 0xf0) == 0xe0 && n - p >= 3) {
            m->units[k++] = (uint16_t)((b & 0x0f) << 12 |
                                       (s[p + 1] & 0x3f) << 6 | (s[p + 2] & 0x3f));
            p += 3;
        } else {
            return fail("chaîne invalide");
        }
    }
    *count = k;
    return 0;
}

/* String unique pour chaque littéral de même contenu (JVMS 5.1). */
static int literal(vm *m, const uint8_t *utf8, size_t n, value *v) {
    interned *t;
    size_t count;
    int k;

    v->kind = V_REF;
    for (k = 0; k < m->intern_count; k++) {
        t = &m->intern[k];
        if (t->n == n && memcmp(t->utf8, utf8, n) == 0) {
            v->i = t->obj;
            return 0;
        }
    }
    if (m->string_cls < 0) return fail("littéral avant le chargement de String");
    if (m->intern_count >= INTERP_INTERN_MAX) return fail("trop de littéraux String");
    if (decode_utf8(m, utf8, n, &count) != 0 ||
        new_string(m, m->units, count, v) != 0) return -1;
    t = &m->intern[m->intern_count++];
    t->utf8 = utf8;
    t->n = n;
    t->obj = v->i;
    return 0;
}

/* Contenu d'une String. */
typedef struct {
    const uint8_t *p;
    size_t n;             /* unités UTF-16 */
    int coder;
} text;

static int get_text(const vm *m, const value *v, text *t) {
    const value *arr, *coder;
    if (v->kind != V_REF || m->obj[v->i].cls != m->string_cls)
        return fail("String attendue");
    arr = &m->cells[m->obj[v->i].start + (size_t)m->str_value];
    coder = &m->cells[m->obj[v->i].start + (size_t)m->str_coder];
    if (arr->kind != V_REF) return fail("String non initialisée");
    t->p = m->bytes + m->obj[arr->i].start;
    t->coder = coder->i != 0;
    t->n = (size_t)m->obj[arr->i].len >> t->coder;
    return 0;
}

static unsigned text_at(const text *t, size_t k) {
    return t->coder ? t->p[2 * k] | (unsigned)t->p[2 * k + 1] << 8 : t->p[k];
}

/* Écrit en UTF-8 ; un demi-codet isolé devient '?', comme dans le JDK. */
static void print_text(const text *t, FILE *f) {
    size_t k;
    for (k = 0; k < t->n; k++) {
        unsigned long c = text_at(t, k);
        if (c >= 0xd800 && c <= 0xdfff) {
            unsigned d = k + 1 < t->n ? text_at(t, k + 1) : 0;
            if (c <= 0xdbff && d >= 0xdc00 && d <= 0xdfff) {
                c = 0x10000 + ((c - 0xd800) << 10) + (d - 0xdc00);
                k++;
            } else {
                c = '?';
            }
        }
        if (c < 0x80) {
            fputc((int)c, f);
        } else if (c < 0x800) {
            fputc((int)(0xc0 | c >> 6), f);
            fputc((int)(0x80 | (c & 0x3f)), f);
        } else if (c < 0x10000) {
            fputc((int)(0xe0 | c >> 12), f);
            fputc((int)(0x80 | (c >> 6 & 0x3f)), f);
            fputc((int)(0x80 | (c & 0x3f)), f);
        } else {
            fputc((int)(0xf0 | c >> 18), f);
            fputc((int)(0x80 | (c >> 12 & 0x3f)), f);
            fputc((int)(0x80 | (c >> 6 & 0x3f)), f);
            fputc((int)(0x80 | (c & 0x3f)), f);
        }
    }
}

/* Constante de la pool (ldc, ldc2_w, ConstantValue). v[1] ne sert que pour long
 * et double. */
static int load_const(vm *m, int c, uint16_t idx, value v[2]) {
    const classfile *cf = m->cls[c].cf;
    memset(v, 0, 2 * sizeof *v);
    if (cp_is(cf, idx, CP_STRING)) {
        cp_ref *cache = &m->cp_cache[m->cls[c].cp_base + idx];
        uint16_t u = cf->cp[idx].ref1;
        if (cache->a > 0) {
            v->kind = V_REF;
            v->i = cache->a - 1;
            return 0;
        }
        if (!cp_is(cf, u, CP_UTF8)) return fail("chaîne invalide");
        if (literal(m, cf->cp[u].utf8, cf->cp[u].utf8_len, v) != 0) return -1;
        cache->a = v->i + 1;
    } else if (cp_is(cf, idx, CP_LONG) || cp_is(cf, idx, CP_DOUBLE)) {
        /* le parseur ne garde pas la valeur : relue dans le fichier */
        const uint8_t *p = m->cls[c].data + pool_offset(cf, idx) + 1;
        uint64_t bits = 0;
        int k;
        for (k = 0; k < 8; k++) bits = bits << 8 | p[k];
        set_wide(v, cf->cp[idx].tag == CP_LONG ? V_LONG : V_DOUBLE, bits);
    } else if (cp_is(cf, idx, CP_INTEGER) || cp_is(cf, idx, CP_FLOAT)) {
        v->kind = cf->cp[idx].tag == CP_INTEGER ? V_INT : V_FLOAT;
        v->i = (int32_t)cf->cp[idx].value;
    } else if (cp_is(cf, idx, CP_CLASS)) {
        v->kind = V_CLASS;
        if ((v->i = resolve_class(m, c, idx)) < 0) return -1;
    } else {
        return fail("constante de type non géré");
    }
    return 0;
}

/* --- Chargement des classes ------------------------------------------------ */

static int add_class(vm *m, const char *name, size_t n) {
    class_info *ci;
    if (m->cls_count >= INTERP_CLASS_MAX) return fail("trop de classes");
    ci = &m->cls[m->cls_count];
    memset(ci, 0, sizeof *ci);
    ci->name = name;
    ci->name_len = n;
    ci->super = -1;
    ci->elem_cls = -1;
    return m->cls_count++;
}

/* Copie un nom dans m->names : prefix + name + suffix. NULL si plein. */
static const char *make_name(vm *m, const char *prefix, const char *name,
                             size_t n, const char *suffix, size_t *len) {
    size_t a = strlen(prefix), b = strlen(suffix);
    char *dst = m->names + m->names_used;
    if (n > INTERP_NAME_BYTES || a + n + b > INTERP_NAME_BYTES - m->names_used) {
        fail("mémoire des noms de classes épuisée");
        return NULL;
    }
    memcpy(dst, prefix, a);
    memcpy(dst + a, name, n);
    memcpy(dst + a + n, suffix, b);
    *len = a + n + b;
    m->names_used += *len;
    return dst;
}

/* Classe dont les éléments sont de la classe `elem`. */
static int array_of(vm *m, int elem) {
    const class_info *e = &m->cls[elem];
    size_t len, mark = m->names_used;
    const char *name = make_name(m, e->elem ? "[" : "[L", e->name, e->name_len,
                                 e->elem ? "" : ";", &len);
    int before = m->cls_count, c;
    if (!name) return -1;
    c = find_class(m, name, len);
    if (m->cls_count == before) m->names_used = mark;  /* existait déjà */
    return c;
}

static int new_array_class(vm *m, const char *name, size_t n) {
    int elem_cls = -1, c;

    if (n < 2) return fail("nom de classe invalide");
    if (name[1] == '[') {
        if ((elem_cls = find_class(m, name + 1, n - 1)) < 0) return -1;
    } else if (name[1] == 'L') {
        if (n < 4 || name[n - 1] != ';') return fail("nom de classe invalide");
        if ((elem_cls = find_class(m, name + 2, n - 3)) < 0) return -1;
    }
    if ((c = add_class(m, name, n)) < 0) return -1;
    m->cls[c].elem = name[1];
    m->cls[c].elem_cls = elem_cls;
    m->cls[c].super = m->object_cls;
    m->cls[c].init = INIT_DONE;
    return c;
}

static int has_stubs(const class_info *ci);

/* Charge la superclasse et les interfaces, attribue un rang aux champs
 * d'instance et initialise les statiques. */
static int link_class(vm *m, int c) {
    class_info *ci = &m->cls[c];
    const classfile *cf = ci->cf;
    const uint8_t *p = ci->data + pool_offset(cf, cf->cp_count) + 6;
    uint16_t k, j, n = be16(p);

    if (cf->cp_count > INTERP_CP_POOL - m->cp_cache_used)
        return fail("trop d'entrées de constant pool");
    ci->cp_base = m->cp_cache_used;
    m->cp_cache_used += cf->cp_count;
    ci->has_stubs = has_stubs(ci);

    if (cf->super_class != 0) {
        if ((ci->super = resolve_class(m, c, cf->super_class)) < 0) return -1;
        ci->inst_cells = m->cls[ci->super].inst_cells;
    }
    if (n > INTERP_IFACE_POOL - m->ifaces_used) return fail("trop d'interfaces");
    ci->iface_start = m->ifaces_used;
    m->ifaces_used += n;
    for (k = 0; k < n; k++) {
        int i = resolve_class(m, c, be16(p + 2 + 2 * (size_t)k));
        if (i < 0) return -1;
        m->ifaces[ci->iface_start + k] = i;
        ci->iface_count++;
    }

    if (cf->field_count > INTERP_MEMBER_POOL - m->field_slot_used)
        return fail("trop de champs");
    ci->field_base = m->field_slot_used;
    m->field_slot_used += cf->field_count;
    for (k = 0; k < cf->field_count; k++) {
        const member *f = &cf->fields[k];
        value *cell, init[2];
        if (!(f->access_flags & ACC_STATIC)) {
            m->field_slot[ci->field_base + k] = ci->inst_cells;
            ci->inst_cells += clear_field(init, cf, f->desc_idx);
            continue;
        }
        if (INTERP_CELLS - m->cells_used < 2) return fail("mémoire d'objets épuisée");
        m->field_slot[ci->field_base + k] = (int32_t)m->cells_used;
        cell = &m->cells[m->cells_used];
        m->cells_used += (size_t)clear_field(cell, cf, f->desc_idx);
        for (j = 0; j < f->attr_count; j++) {
            const attribute *a = &ci->attrs[f->attr_start + j];
            if (!classfile_utf8_eq(cf, a->name_idx, "ConstantValue")) continue;
            if (a->length != 2) return fail("ConstantValue invalide");
            if (load_const(m, c, be16(a->data), init) != 0) return -1;
            if (is_wide(&init[0]) != is_wide(cell))
                return fail("ConstantValue d'un autre type que le champ");
            cell[0] = init[0];
            if (is_wide(cell)) cell[1] = init[1];
        }
    }
    return 0;
}

static uint16_t clamp16(size_t n) { return (uint16_t)(n > 65535 ? 65535 : n); }

/* Lit et décode une classe avec le chargeur. */
static int load_class(vm *m, const char *name, size_t n) {
    char zname[INTERP_NAME_MAX];
    uint8_t *data = m->class_bytes + m->class_bytes_used;
    size_t len = 0;
    classfile_mem mem;
    class_info *ci;
    const cp_entry *e;
    int rc, c;

    if (n >= sizeof zname) return fail("nom de classe trop long");
    memcpy(zname, name, n);
    zname[n] = '\0';
    if (!m->load) return fail_name("classe absente (aucun chargeur)", name, n);
    rc = m->load(m->load_ctx, zname, data,
                 INTERP_CLASS_BYTES - m->class_bytes_used, &len);
    if (rc > 0) return fail_name("classe introuvable", name, n);
    if (rc < 0) return fail_name("échec du chargement de la classe", name, n);

    if ((c = add_class(m, name, n)) < 0) return -1;
    ci = &m->cls[c];
    mem.cp = m->cp + m->cp_used;
    mem.cp_max = clamp16(INTERP_CP_POOL - m->cp_used);
    mem.fields = m->members + m->members_used;
    mem.field_max = clamp16(INTERP_MEMBER_POOL - m->members_used);
    /* les méthodes suivent les champs : leur nombre n'est connu qu'après, on
     * les lit donc d'abord dans la seconde moitié de l'espace libre */
    mem.field_max = (uint16_t)(mem.field_max / 2);
    mem.methods = mem.fields + mem.field_max;
    mem.method_max = mem.field_max;
    mem.attrs = m->attrs + m->attrs_used;
    mem.attr_max = clamp16(INTERP_ATTR_POOL - m->attrs_used);
    if ((rc = classfile_parse(data, len, &ci->own, &mem)) != 0) {
        fprintf(stderr, "interp : classe %s illisible ou trop grande (code %d)\n",
                zname, rc);
        return -1;
    }
    ci->own.methods = mem.fields + ci->own.field_count;
    memmove(ci->own.methods, mem.methods,
            ci->own.method_count * sizeof *mem.methods);
    ci->cf = &ci->own;
    ci->attrs = mem.attrs;
    ci->data = data;
    if (!class_name(ci->cf, ci->own.this_class)) return fail("this_class invalide");
    e = &ci->own.cp[class_name(ci->cf, ci->own.this_class)];
    if (e->utf8_len != n || memcmp(e->utf8, name, n) != 0)
        return fail_name("le fichier contient une autre classe", name, n);
    ci->name = (const char *)e->utf8;   /* durée de vie : toute l'exécution */

    m->class_bytes_used += len;
    m->cp_used += ci->own.cp_count;
    m->members_used += (size_t)ci->own.field_count + ci->own.method_count;
    m->attrs_used += (size_t)ci->own.attr_start + ci->own.attr_count;
    return link_class(m, c) != 0 ? -1 : c;
}

/* Indice de la classe `name`, chargée si besoin ; -1 en cas d'erreur. `name`
 * doit rester valide pendant toute l'exécution. */
static int find_class(vm *m, const char *name, size_t n) {
    int c;
    for (c = 0; c < m->cls_count; c++)
        if (m->cls[c].name_len == n && memcmp(m->cls[c].name, name, n) == 0)
            return c;
    if (n > 0 && name[0] == '[') return new_array_class(m, name, n);
    return load_class(m, name, n);
}

/* --- Résolution des membres ------------------------------------------------ */

/* Cherche un champ dans la classe, ses interfaces puis ses superclasses
 * (JVMS 5.4.3.2). Retourne la classe déclarante, ou -1. */
static int lookup_field(const vm *m, int c, const classfile *rcf,
                        const memref *r, int *rank) {
    const class_info *ci = &m->cls[c];
    int k, d;

    for (k = 0; ci->cf && k < ci->cf->field_count; k++) {
        const member *f = &ci->cf->fields[k];
        if (utf8_same(ci->cf, f->name_idx, rcf, r->name) &&
            utf8_same(ci->cf, f->desc_idx, rcf, r->desc)) {
            *rank = k;
            return c;
        }
    }
    for (k = 0; k < ci->iface_count; k++) {
        d = lookup_field(m, m->ifaces[ci->iface_start + (size_t)k], rcf, r, rank);
        if (d >= 0) return d;
    }
    return ci->super >= 0 ? lookup_field(m, ci->super, rcf, r, rank) : -1;
}

/* Résout un Fieldref. Retourne la classe déclarante, -1 en cas d'erreur, ou
 * -2 pour System.out (stub, permis seulement si is_static). */
static int resolve_field(vm *m, int c, uint16_t idx, int is_static, memref *r,
                         int *rank) {
    const classfile *cf = m->cls[c].cf;
    cp_ref *cache;
    int d;

    if (!cp_is(cf, idx, CP_FIELDREF)) return fail("référence de champ invalide");
    if (read_memref(cf, idx, r) != 0) return -1;
    cache = &m->cp_cache[m->cls[c].cp_base + idx];
    if (cache->a == 0) {
        if (ref_is(cf, r, "java/lang/System", "out", "Ljava/io/PrintStream;")) {
            cache->a = -1;
        } else {
            if ((d = resolve_class(m, c, r->cls)) < 0) return -1;
            if ((d = lookup_field(m, d, cf, r, rank)) < 0)
                return fail_ref("champ introuvable", cf, r);
            cache->a = d + 1;
            cache->b = *rank;
        }
    }
    if (cache->a < 0)
        return is_static ? -2 : fail("System.out : accès non géré");
    d = cache->a - 1;
    *rank = cache->b;
    if (!(m->cls[d].cf->fields[*rank].access_flags & ACC_STATIC) != !is_static)
        return fail_ref("champ statique ou non, au contraire de l'attendu", cf, r);
    return d;
}

/* Cherche une méthode déclarée par la classe `c` elle-même. */
static const member *own_method(const vm *m, int c, const classfile *rcf,
                                uint16_t name, uint16_t desc) {
    const classfile *cf = m->cls[c].cf;
    int k;
    for (k = 0; cf && k < cf->method_count; k++)
        if (utf8_same(cf, cf->methods[k].name_idx, rcf, name) &&
            utf8_same(cf, cf->methods[k].desc_idx, rcf, desc))
            return &cf->methods[k];
    return NULL;
}

/* Cherche dans les interfaces de `c` et de ses superclasses. Une méthode par
 * défaut passe avant une abstraite, et la plus spécifique avant les autres
 * (JVMS 5.4.3.3). *best vaut -1 au départ. */
static void lookup_iface(const vm *m, int c, const classfile *rcf,
                         uint16_t name, uint16_t desc,
                         int *best, const member **found) {
    for (; c >= 0; c = m->cls[c].super) {
        const class_info *ci = &m->cls[c];
        int k;
        for (k = 0; k < ci->iface_count; k++) {
            int i = m->ifaces[ci->iface_start + (size_t)k];
            const member *t = own_method(m, i, rcf, name, desc);
            if (t && !(t->access_flags & (ACC_STATIC | ACC_PRIVATE))) {
                int abs_new = (t->access_flags & ACC_ABSTRACT) != 0;
                int abs_old = *best >= 0 && ((*found)->access_flags & ACC_ABSTRACT);
                if (*best < 0 || (abs_old && !abs_new) ||
                    (!abs_old == !abs_new && is_assignable(m, i, *best))) {
                    *best = i;
                    *found = t;
                }
            }
            lookup_iface(m, i, rcf, name, desc, best, found);
        }
    }
}

/* Cherche une méthode : superclasses d'abord, puis interfaces. Retourne la
 * classe déclarante, ou -1. `instance_only` ignore les méthodes statiques et
 * privées (sélection virtuelle, JVMS 5.4.6). */
static int lookup_method(const vm *m, int c, const classfile *rcf,
                         uint16_t name, uint16_t desc, int instance_only,
                         const member **found) {
    int s, best = -1;
    for (s = c; s >= 0; s = m->cls[s].super) {
        const member *t = own_method(m, s, rcf, name, desc);
        if (t && !(instance_only &&
                   (t->access_flags & (ACC_STATIC | ACC_PRIVATE)))) {
            *found = t;
            return s;
        }
    }
    lookup_iface(m, c, rcf, name, desc, &best, found);
    if (best < 0 && m->object_cls >= 0 &&
        (*found = own_method(m, m->object_cls, rcf, name, desc)) != NULL)
        best = m->object_cls;   /* receveur statique de type interface */
    return best;
}

static int resolve_method(vm *m, int c, uint16_t idx, const memref *r,
                          const member **found) {
    const classfile *cf = m->cls[c].cf;
    cp_ref *cache = &m->cp_cache[m->cls[c].cp_base + idx];
    int d;

    if (cache->a == 0) {
        if ((d = resolve_class(m, c, r->cls)) < 0) return -1;
        if ((d = lookup_method(m, d, cf, r->name, r->desc, 0, found)) < 0)
            return fail_ref("méthode introuvable", cf, r);
        cache->a = d + 1;
        cache->b = (int32_t)(*found - m->cls[d].cf->methods);
    }
    d = cache->a - 1;
    *found = &m->cls[d].cf->methods[cache->b];
    return d;
}

/* Vérifie qu'une valeur est compatible avec le descripteur d'un champ. */
static int check_field(const classfile *cf, const memref *r, const value *v) {
    enum kind d = default_value(cf, r->desc).kind;
    if (d == V_NULL ? !is_ref(v) : v->kind != d || d == V_NONE)
        return fail_ref("type de champ inattendu", cf, r);
    return 0;
}

/* Classe à l'exécution d'une référence non nulle, ou -1. */
static int class_of(vm *m, const value *v) {
    switch (v->kind) {
    case V_REF:    return m->obj[v->i].cls;
    case V_SB:     return find_class_z(m, "java/lang/StringBuilder");
    case V_STDOUT: return find_class_z(m, "java/io/PrintStream");
    case V_CLASS:  return find_class_z(m, "java/lang/Class");
    default:       return fail("référence attendue");
    }
}

static int same_ref(const value *a, const value *b) {
    return a->kind == b->kind && (a->kind == V_NULL || a->i == b->i);
}

/* --- Appels et exceptions -------------------------------------------------- */

/* execute et invoke retournent 0 si OK, -1 en cas d'erreur, 1 si une exception
 * Java sort de la méthode (elle est alors dans m->pending). result pointe sur
 * deux valeurs (la seconde sert pour long et double) ; result[0] vaut V_NONE
 * après un appel void. */
static int execute(vm *m, int cls, const member *method, const value *args,
                   int nargs, int depth, value *result);
static int invoke(vm *m, int cls, const member *method, const value *args,
                  int nargs, int depth, value *result);

/* Méthode déclarée par `c`, cherchée avec des chaînes C. */
static const member *method_z(const vm *m, int c, const char *name,
                              const char *desc) {
    const classfile *cf = m->cls[c].cf;
    int k;
    for (k = 0; cf && k < cf->method_count; k++)
        if (classfile_utf8_eq(cf, cf->methods[k].name_idx, name) &&
            classfile_utf8_eq(cf, cf->methods[k].desc_idx, desc))
            return &cf->methods[k];
    return NULL;
}

/* Rang dans l'objet d'un champ d'instance déclaré par `c`, ou -1. */
static int instance_slot(const vm *m, int c, const char *name) {
    const classfile *cf = m->cls[c].cf;
    int k;
    for (k = 0; cf && k < cf->field_count; k++)
        if (!(cf->fields[k].access_flags & ACC_STATIC) &&
            classfile_utf8_eq(cf, cf->fields[k].name_idx, name))
            return m->field_slot[m->cls[c].field_base + (size_t)k];
    return -1;
}

/* Affiche m->pending comme le JDK, sans la trace d'appels. */
static void report_uncaught(vm *m) {
    const object *o = &m->obj[m->pending.i];
    const class_info *ci = &m->cls[o->cls];
    int c = find_class_z(m, "java/lang/Throwable");
    int slot = c >= 0 ? instance_slot(m, c, "detailMessage") : -1;
    text t;
    size_t k;

    fputs("Exception in thread \"main\" ", stderr);
    for (k = 0; k < ci->name_len; k++)
        fputc(ci->name[k] == '/' ? '.' : ci->name[k], stderr);
    if (slot >= 0 && m->cells[o->start + (size_t)slot].kind == V_REF &&
        get_text(m, &m->cells[o->start + (size_t)slot], &t) == 0) {
        fputs(": ", stderr);
        print_text(&t, stderr);
    }
    fputc('\n', stderr);
}

/* Initialise une classe et ses superclasses (JVMS 5.5). */
static int init_class(vm *m, int c, int depth) {
    class_info *ci = &m->cls[c];
    const member *clinit;
    value r[2];
    int rc;

    if (ci->init != INIT_NO) return 0;
    ci->init = INIT_RUNNING;
    if (ci->super >= 0 && !(ci->cf && (ci->cf->access_flags & ACC_INTERFACE)) &&
        init_class(m, ci->super, depth) != 0) return -1;
    if ((clinit = method_z(m, c, "<clinit>", "()V")) != NULL) {
        rc = execute(m, c, clinit, NULL, 0, depth + 1, r);
        if (rc > 0) {
            report_uncaught(m);
            rc = fail_name("exception dans l'initialisation de la classe",
                           ci->name, ci->name_len);
        }
        if (rc != 0) return -1;
    }
    ci->init = INIT_DONE;
    return 0;
}

/* Lève une exception de la VM : crée l'objet et exécute son constructeur.
 * `msg` peut être NULL ; `known` = 0 si le JDK aurait un message détaillé qui
 * n'est pas reproduit. Retourne 1 (exception dans m->pending) ou -1. */
static int vm_throw(vm *m, const char *cls, const char *msg, int known, int depth) {
    const member *init;
    value args[2], r[2];
    int c = find_class_z(m, cls), rc;

    if (c < 0 || init_class(m, c, depth) != 0) return -1;
    init = method_z(m, c, "<init>", msg ? "(Ljava/lang/String;)V" : "()V");
    if (!init) return fail("constructeur d'exception introuvable");
    if (new_object(m, c, &args[0]) != 0) return -1;
    if (msg && new_string_ascii(m, msg, &args[1]) != 0) return -1;
    m->obj[args[0].i].msg_unknown = !known;
    rc = invoke(m, c, init, args, msg ? 2 : 1, depth, r);
    if (rc != 0) return rc;
    m->pending = args[0];
    return 1;
}

static int throw_npe(vm *m, int depth) {
    return vm_throw(m, "java/lang/NullPointerException", NULL, 0, depth);
}

/* Cherche un gestionnaire pour une exception de classe `exc` levée à `pc`
 * (JVMS 2.10). La table suit le code ; ses bornes ont été vérifiées par
 * classfile_get_code. Les superclasses de l'exception sont déjà chargées : la
 * comparaison par nom évite de charger la classe attrapée.
 * Retourne 1 si trouvé, 0 sinon, -1 si erreur. */
static int find_handler(const vm *m, const classfile *cf, const code_attr *code,
                        uint32_t pc, int exc, uint32_t *handler) {
    const uint8_t *t = code->code + code->code_length;
    uint16_t n = be16(t), k;

    for (k = 0, t += 2; k < n; k++, t += 8) {
        uint16_t type = be16(t + 6);
        if (pc < be16(t) || pc >= be16(t + 2)) continue;
        if (type != 0) {
            uint16_t name = class_name(cf, type);
            int c = exc;
            if (!name) return fail("gestionnaire invalide");
            while (c >= 0 && !(cf->cp[name].utf8_len == m->cls[c].name_len &&
                               memcmp(cf->cp[name].utf8, m->cls[c].name,
                                      m->cls[c].name_len) == 0))
                c = m->cls[c].super;
            if (c < 0) continue;
        }
        *handler = be16(t + 4);
        if (*handler >= code->code_length) return fail("gestionnaire invalide");
        return 1;
    }
    return 0;
}

/* --- Stubs de méthodes ----------------------------------------------------- */

enum stub_id { S_NOP, S_FALSE, S_NULL, S_THIS, S_GET_CLASS, S_HASH, S_CLONE,
               S_PRIMITIVE_CLASS, S_ARRAYCOPY, S_GET_MESSAGE, S_BITS,
               S_ARRAY_BASE, S_ARRAY_SCALE };

static const struct {
    const char *cls, *name, *desc;
    enum stub_id id;
} stubs[] = {
    /* méthodes natives : pas de bytecode à exécuter */
    { "java/lang/Object", "getClass", "()Ljava/lang/Class;", S_GET_CLASS },
    { "java/lang/Object", "hashCode", "()I", S_HASH },
    { "java/lang/Object", "clone", "()Ljava/lang/Object;", S_CLONE },
    { "java/lang/Class", "registerNatives", "()V", S_NOP },
    { "java/lang/Class", "getPrimitiveClass",
      "(Ljava/lang/String;)Ljava/lang/Class;", S_PRIMITIVE_CLASS },
    { "java/lang/System", "registerNatives", "()V", S_NOP },
    { "java/lang/System", "arraycopy",
      "(Ljava/lang/Object;ILjava/lang/Object;II)V", S_ARRAYCOPY },
    { "java/lang/Float", "floatToRawIntBits", "(F)I", S_BITS },
    { "java/lang/Double", "doubleToRawLongBits", "(D)J", S_BITS },
    { "java/lang/Double", "longBitsToDouble", "(J)D", S_BITS },
    { "java/lang/StringUTF16", "isBigEndian", "()Z", S_FALSE },
    { "java/lang/NullPointerException", "getExtendedNPEMessage",
      "()Ljava/lang/String;", S_NULL },
    { "jdk/internal/misc/CDS", "isDumpingClassList0", "()Z", S_FALSE },
    { "jdk/internal/misc/CDS", "isDumpingArchive0", "()Z", S_FALSE },
    { "jdk/internal/misc/CDS", "isSharingEnabled0", "()Z", S_FALSE },
    /* Unsafe.<clinit> calcule ses constantes ; les accès mémoire d'Unsafe ne
     * sont pas gérés, la position 16 (HotSpot 64 bits) n'est donc qu'indicative */
    { "jdk/internal/misc/Unsafe", "registerNatives", "()V", S_NOP },
    { "jdk/internal/misc/Unsafe", "arrayBaseOffset0",
      "(Ljava/lang/Class;)I", S_ARRAY_BASE },
    { "jdk/internal/misc/Unsafe", "arrayIndexScale0",
      "(Ljava/lang/Class;)I", S_ARRAY_SCALE },
    { "jdk/internal/misc/VM", "initialize", "()V", S_NOP },
    /* pas d'archive CDS : les classes s'initialisent normalement */
    { "jdk/internal/misc/CDS", "initializeFromArchive",
      "(Ljava/lang/Class;)V", S_NOP },
    /* bytecode remplacé : demanderait le chargeur de classes Java ;
     * assertions désactivées, comme par défaut dans le JDK */
    { "java/lang/Class", "desiredAssertionStatus", "()Z", S_FALSE },
    /* bytecode remplacé : lève une exception tant que System.initPhase1 n'a
     * pas tourné ; null = propriété non définie */
    { "jdk/internal/misc/VM", "getSavedProperty",
      "(Ljava/lang/String;)Ljava/lang/String;", S_NULL },
    /* bytecode remplacé : la trace d'appels n'est pas enregistrée */
    { "java/lang/Throwable", "fillInStackTrace",
      "()Ljava/lang/Throwable;", S_THIS },
    /* erreur explicite si le message n'est pas reproduit, sinon bytecode */
    { "java/lang/Throwable", "getMessage", "()Ljava/lang/String;", S_GET_MESSAGE }
};

#define STUB_COUNT ((int)(sizeof stubs / sizeof stubs[0]))

static int has_stubs(const class_info *ci) {
    int k;
    for (k = 0; k < STUB_COUNT; k++)
        if (strlen(stubs[k].cls) == ci->name_len &&
            memcmp(stubs[k].cls, ci->name, ci->name_len) == 0) return 1;
    return 0;
}

/* Object.clone, pour les tableaux seulement. */
static int stub_clone(vm *m, const value *self, value *v) {
    object o;
    int32_t k;
    if (self->kind != V_REF || !m->cls[m->obj[self->i].cls].elem)
        return fail("Object.clone : seuls les tableaux sont gérés");
    o = m->obj[self->i];
    if (new_array(m, o.cls, o.len, v) != 0) return -1;
    for (k = 0; k < o.len; k++)
        store_elem(m, &m->obj[v->i], k, load_elem(m, &o, k));
    return 0;
}

/* System.arraycopy ; messages d'erreur de HotSpot. */
static int stub_arraycopy(vm *m, const value *a, int depth) {
    const object *s, *d;
    int32_t sp = a[1].i, dp = a[3].i, n = a[4].i, k;
    char msg[128], ts[32], td[32];
    const char *type;
    int se, de;

    if (a[0].kind == V_NULL || a[2].kind == V_NULL) return throw_npe(m, depth);
    if (a[0].kind != V_REF || a[2].kind != V_REF) return fail("arraycopy : tableau attendu");
    s = &m->obj[a[0].i];
    d = &m->obj[a[2].i];
    se = m->cls[s->cls].elem;
    de = m->cls[d->cls].elem;
    if (!se || !de || is_ref_elem((char)se) != is_ref_elem((char)de) ||
        (!is_ref_elem((char)se) && se != de))
        return fail("arraycopy : ArrayStoreException non gérée");
    type = is_ref_elem((char)se) ? "object array" : se == 'I' ? "int" :
           se == 'C' ? "char" : se == 'B' ? "byte" : "boolean";
    sprintf(ts, "%s[%ld]", type, (long)s->len);
    sprintf(td, "%s[%ld]", type, (long)d->len);
    msg[0] = '\0';
    if (sp < 0)
        sprintf(msg, "arraycopy: source index %ld out of bounds for %s", (long)sp, ts);
    else if (dp < 0)
        sprintf(msg, "arraycopy: destination index %ld out of bounds for %s", (long)dp, td);
    else if (n < 0)
        sprintf(msg, "arraycopy: length %ld is negative", (long)n);
    else if ((uint32_t)sp + (uint32_t)n > (uint32_t)s->len)
        sprintf(msg, "arraycopy: last source index %lu out of bounds for %s",
                (unsigned long)((uint32_t)sp + (uint32_t)n), ts);
    else if ((uint32_t)dp + (uint32_t)n > (uint32_t)d->len)
        sprintf(msg, "arraycopy: last destination index %lu out of bounds for %s",
                (unsigned long)((uint32_t)dp + (uint32_t)n), td);
    if (msg[0])
        return vm_throw(m, "java/lang/ArrayIndexOutOfBoundsException", msg, 1, depth);

    if (is_ref_elem((char)se) && !is_assignable(m, s->cls, d->cls)) {
        for (k = 0; k < n; k++) {
            value v = load_elem(m, s, sp + k);
            int c;
            if (v.kind == V_NULL) continue;
            if ((c = class_of(m, &v)) < 0) return -1;
            if (!is_assignable(m, c, m->cls[d->cls].elem_cls))
                return fail("arraycopy : ArrayStoreException non gérée");
        }
    }
    if (a[0].i == a[2].i && sp < dp)      /* recouvrement : copie à rebours */
        for (k = n; k-- > 0;) store_elem(m, d, dp + k, load_elem(m, s, sp + k));
    else
        for (k = 0; k < n; k++) store_elem(m, d, dp + k, load_elem(m, s, sp + k));
    return 0;
}

/* Class.getPrimitiveClass("int") : entrée de classe portant ce nom. Le nom ne
 * peut pas entrer en conflit avec une classe : ce sont des mots réservés. */
static int stub_primitive_class(vm *m, const value *name, value *v) {
    char z[16];
    const char *copy;
    text t;
    size_t k, len;
    int c;

    if (get_text(m, name, &t) != 0) return -1;
    if (t.n >= sizeof z) return fail("getPrimitiveClass : nom invalide");
    for (k = 0; k < t.n; k++) z[k] = (char)text_at(&t, k);
    z[t.n] = '\0';
    v->kind = V_CLASS;
    for (c = 0; c < m->cls_count; c++)
        if (class_is(m, c, z)) { v->i = c; return 0; }
    if (!(copy = make_name(m, "", z, t.n, "", &len))) return -1;
    if ((v->i = add_class(m, copy, len)) < 0) return -1;
    m->cls[v->i].init = INIT_DONE;
    return 0;
}

/* Exécute le stub d'une méthode. Mêmes retours qu'invoke, plus 2 s'il n'y a
 * pas de stub. */
static int call_stub(vm *m, int cls, const member *mt, const value *args,
                     int depth, value *v) {
    const classfile *cf = m->cls[cls].cf;
    int k;

    for (k = 0; k < STUB_COUNT; k++)
        if (class_is(m, cls, stubs[k].cls) &&
            classfile_utf8_eq(cf, mt->name_idx, stubs[k].name) &&
            classfile_utf8_eq(cf, mt->desc_idx, stubs[k].desc)) break;
    if (k == STUB_COUNT) return 2;

    memset(v, 0, 2 * sizeof *v);
    switch (stubs[k].id) {
    case S_NOP:   return 0;
    case S_FALSE: v->kind = V_INT; return 0;
    case S_NULL:  v->kind = V_NULL; return 0;
    case S_THIS:  *v = args[0]; return 0;
    case S_BITS:  /* mêmes bits, autre type */
        if (args[0].kind == V_FLOAT) {
            v->kind = V_INT;
            v->i = args[0].i;
        } else {
            set_wide(v, args[0].kind == V_LONG ? V_DOUBLE : V_LONG,
                     wide_bits(&args[0], &args[1]));
        }
        return 0;
    case S_GET_CLASS:
        v->kind = V_CLASS;
        return (v->i = class_of(m, &args[0])) < 0 ? -1 : 0;
    case S_HASH:  /* valeur quelconque mais stable, comme dans le JDK */
        v->kind = V_INT;
        v->i = args[0].i * 16 + (int32_t)args[0].kind;
        return 0;
    case S_ARRAY_BASE:
        v->kind = V_INT;
        v->i = 16;
        return 0;
    case S_ARRAY_SCALE:
        if (args[1].kind != V_CLASS || !m->cls[args[1].i].elem)
            return fail("arrayIndexScale : classe de tableau attendue");
        v->kind = V_INT;
        switch (m->cls[args[1].i].elem) {
        case 'Z': case 'B': v->i = 1; break;
        case 'C': case 'S': v->i = 2; break;
        case 'J': case 'D': v->i = 8; break;
        default:            v->i = 4; break;   /* références compressées */
        }
        return 0;
    case S_CLONE:           return stub_clone(m, &args[0], v);
    case S_PRIMITIVE_CLASS: return stub_primitive_class(m, &args[0], v);
    case S_ARRAYCOPY:       return stub_arraycopy(m, args, depth);
    case S_GET_MESSAGE:
        if (args[0].kind == V_REF && m->obj[args[0].i].msg_unknown)
            return fail_name("getMessage : message détaillé du JDK non géré",
                             m->cls[m->obj[args[0].i].cls].name,
                             m->cls[m->obj[args[0].i].cls].name_len);
        return 2;
    }
    return 2;
}

static int invoke(vm *m, int cls, const member *method, const value *args,
                  int nargs, int depth, value *result) {
    if (m->cls[cls].has_stubs || (method->access_flags & ACC_NATIVE)) {
        int rc = call_stub(m, cls, method, args, depth, result);
        if (rc != 2) return rc;
    }
    if (method->access_flags & (ACC_NATIVE | ACC_ABSTRACT)) {
        const classfile *cf = m->cls[cls].cf;
        fprintf(stderr, "interp : méthode native ou abstraite non gérée : "
                "%.*s.%.*s %.*s\n",
                (int)m->cls[cls].name_len, m->cls[cls].name,
                (int)cf->cp[method->name_idx].utf8_len,
                (const char *)cf->cp[method->name_idx].utf8,
                (int)cf->cp[method->desc_idx].utf8_len,
                (const char *)cf->cp[method->desc_idx].utf8);
        return -1;
    }
    return execute(m, cls, method, args, nargs, depth + 1, result);
}

/* Stubs de StringBuilder et de PrintStream : args[0] est le receveur. */
static int sb_append(builder *b, const text *t) {
    size_t k;
    if (t->n > INTERP_SB_CAP - b->len) return fail("StringBuilder plein");
    for (k = 0; k < t->n; k++) b->buf[b->len++] = (uint16_t)text_at(t, k);
    return 0;
}

static int call_builtin(vm *m, const classfile *cf, const memref *r,
                        const value *args, value *v) {
    char num[16];
    text t;
    int is_sb = args[0].kind == V_SB;

    if (is_sb && member_is(cf, r, "<init>", "()V")) return 0;
    if (is_sb && member_is(cf, r, "toString", "()Ljava/lang/String;"))
        return new_string(m, m->sb[args[0].i].buf, m->sb[args[0].i].len, v);
    if (!is_sb && member_is(cf, r, "println", "()V")) {
        fputc('\n', m->out);
        return 0;
    }

    /* texte de l'argument */
    if (member_is(cf, r, is_sb ? "append" : "println",
                  is_sb ? "(Ljava/lang/String;)Ljava/lang/StringBuilder;"
                        : "(Ljava/lang/String;)V")) {
        if (args[1].kind == V_NULL) strcpy(num, "null");
        else if (get_text(m, &args[1], &t) != 0) return -1;
    } else if (member_is(cf, r, is_sb ? "append" : "println",
                         is_sb ? "(I)Ljava/lang/StringBuilder;" : "(I)V")) {
        sprintf(num, "%ld", (long)args[1].i);
    } else if (member_is(cf, r, is_sb ? "append" : "println",
                         is_sb ? "(Z)Ljava/lang/StringBuilder;" : "(Z)V")) {
        strcpy(num, args[1].i ? "true" : "false");
    } else {
        return fail_ref("méthode non gérée", cf, r);
    }
    if (args[1].kind != V_REF) {
        t.p = (const uint8_t *)num;
        t.n = strlen(num);
        t.coder = 0;
    }
    if (is_sb) {
        *v = args[0];
        return sb_append(&m->sb[args[0].i], &t);
    }
    print_text(&t, m->out);
    fputc('\n', m->out);
    return 0;
}

/* invokevirtual, invokespecial, invokestatic, invokeinterface. Les arguments
 * (et le receveur) sont retirés de la pile. Mêmes retours qu'invoke. */
static int call_method(vm *m, int cls, uint8_t op, uint16_t idx, value *stack,
                       int *sp, int depth, value *v) {
    const classfile *cf = m->cls[cls].cf;
    const member *mt = NULL;
    const value *args;
    memref r;
    int n, d, rc;
    char ret;

    memset(v, 0, 2 * sizeof *v);
    if (cp_is(cf, idx, CP_FIELDREF)) return fail("référence de méthode invalide");
    if (read_memref(cf, idx, &r) != 0) return -1;
    if (parse_desc(cf, r.desc, &n, &ret) != 0)
        return fail_ref("descripteur de méthode non géré", cf, &r);
    if (op != 0xb8) n++;
    if (n > *sp) return fail("pile vide");
    *sp -= n;
    args = stack + *sp;

    if (op == 0xb8) {
        if ((d = resolve_method(m, cls, idx, &r, &mt)) < 0) return -1;
        if (!(mt->access_flags & ACC_STATIC))
            return fail_ref("invokestatic : méthode d'instance", cf, &r);
        if (init_class(m, d, depth) != 0) return -1;
    } else {
        if (args[0].kind == V_NULL) return throw_npe(m, depth);
        if (!is_ref(&args[0])) return fail("receveur inattendu");
        if (ref_is(cf, &r, "java/lang/Object", "<init>", "()V")) return 0;
        if (args[0].kind == V_SB || args[0].kind == V_STDOUT) {
            rc = call_builtin(m, cf, &r, args, v);
            goto done;
        }
        if ((d = resolve_method(m, cls, idx, &r, &mt)) < 0) return -1;
        if (mt->access_flags & ACC_STATIC)
            return fail_ref("méthode statique inattendue", cf, &r);
        if (op == 0xb7) {
            /* appel super.x() : la recherche part de la superclasse directe */
            if (!classfile_utf8_eq(cf, r.name, "<init>") && d != cls &&
                m->cls[cls].super >= 0 &&
                !(m->cls[d].cf->access_flags & ACC_INTERFACE))
                d = lookup_method(m, m->cls[cls].super, cf, r.name, r.desc, 1, &mt);
        } else if (!(mt->access_flags & ACC_PRIVATE)) {
            int c = class_of(m, &args[0]);
            if (c < 0) return -1;
            d = lookup_method(m, c, cf, r.name, r.desc, 1, &mt);
        }
        if (d < 0) return fail_ref("méthode introuvable", cf, &r);
    }
    /* les arguments sont au sommet de la pile, dans l'ordre */
    rc = invoke(m, d, mt, args, n, depth, v);
done:
    if (rc != 0) return rc;
    if (ret == 'V' ? v->kind != V_NONE : ret == 'J' ? v->kind != V_LONG :
        ret == 'D' ? v->kind != V_DOUBLE : ret == 'F' ? v->kind != V_FLOAT :
        ret == 'L' || ret == '[' ? !is_ref(v) : v->kind != V_INT)
        return fail_ref("type de retour incohérent", cf, &r);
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
/* Champ, constante ou résultat : le second mot suit si le type est large. */
#define PUSHW(v) do { PUSH((v)[0]); if (is_wide(&(v)[0])) PUSH((v)[1]); } while (0)
#define POPW(v)  do { POP((v)[0]); if ((v)[0].kind == V_LOW) { \
                          (v)[1] = (v)[0]; POP((v)[0]); } } while (0)
/* Lève une exception Java depuis l'instruction courante. */
#define THROW(cls, msg) do { \
        if (vm_throw(m, (cls), (msg), 1, depth) < 0) return -1; \
        goto throw_exc; } while (0)
#define THROW_NPE() do { if (throw_npe(m, depth) < 0) return -1; \
                         goto throw_exc; } while (0)

static int execute(vm *m, int cls, const member *method, const value *args,
                   int nargs, int depth, value *result) {
    const classfile *cf = m->cls[cls].cf;
    code_attr code;
    value stack[INTERP_STACK_MAX];
    value locals[INTERP_LOCALS_MAX];
    value a, b, v, w[2];
    uint32_t pc = 0, op_pc, handler;
    int sp = 0, i, rc;

    if (depth >= INTERP_DEPTH_MAX) return fail("pile d'appels trop profonde");
    if (classfile_get_code(cf, method, m->cls[cls].attrs, &code) != 0)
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
                if (!is_ref(&a))
                    return fail("référence attendue");
                taken = (a.kind == V_NULL) == (op == 0xc6);
            } else if (op >= 0xa5) {
                POP(b);
                POP(a);
                if (!is_ref(&a) ||
                    !is_ref(&b))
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
                if (is_int ? v.kind != V_INT : !is_ref(&v)) return fail("type à stocker inattendu");
                locals[slot] = v;
            } else {
                v = locals[slot];
                if (is_int ? v.kind != V_INT : !is_ref(&v))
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
        case 0x13:                                       /* ldc_w */
        case 0x14: {                                     /* ldc2_w */
            uint16_t idx;
            NEED(op == 0x12 ? 1 : 2);
            idx = op == 0x12 ? code.code[pc] : be16(code.code + pc);
            pc += op == 0x12 ? 1 : 2;
            if (load_const(m, cls, idx, w) != 0) return -1;
            PUSHW(w);
            break;
        }
        case 0x2e: case 0x32: case 0x33: case 0x34:      /* i, a, b, caload */
        case 0x4f: case 0x53: case 0x54: case 0x55: {    /* i, a, b, castore */
            int store = op >= 0x4f;
            int which = store ? op - 0x4f : op - 0x2e;   /* 0 i, 4 a, 5 b, 6 c */
            const object *t;
            char elem;
            if (store) {
                POP(v);
                if (which == 4 ? !is_ref(&v) : v.kind != V_INT)
                    return fail("type d'opérande inattendu");
            }
            POPK(b, V_INT);
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_REF) return fail("tableau attendu");
            t = &m->obj[a.i];
            elem = m->cls[t->cls].elem;
            if (which == 0 ? elem != 'I' : which == 4 ? !is_ref_elem(elem) :
                which == 5 ? elem != 'B' && elem != 'Z' : elem != 'C')
                return fail("type de tableau inattendu");
            if (b.i < 0 || b.i >= t->len) {
                char msg[64];
                sprintf(msg, "Index %ld out of bounds for length %ld",
                        (long)b.i, (long)t->len);
                THROW("java/lang/ArrayIndexOutOfBoundsException", msg);
            }
            if (!store) {
                v = load_elem(m, t, b.i);
                PUSH(v);
                break;
            }
            if (which == 4 && v.kind != V_NULL) {
                int c = class_of(m, &v);
                if (c < 0) return -1;
                if (!is_assignable(m, c, m->cls[t->cls].elem_cls)) {
                    char msg[INTERP_NAME_MAX];
                    size_t k, n = m->cls[c].name_len;
                    if (n >= sizeof msg) return fail("nom de classe trop long");
                    for (k = 0; k < n; k++)
                        msg[k] = m->cls[c].name[k] == '/' ? '.' : m->cls[c].name[k];
                    msg[n] = '\0';
                    THROW("java/lang/ArrayStoreException", msg);
                }
            }
            store_elem(m, t, b.i, v);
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
            if (b.i == 0) THROW("java/lang/ArithmeticException", "/ by zero");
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
        case 0x61:                                       /* ladd */
        case 0x7f: {                                     /* land */
            uint64_t x, y;
            POPK(b, V_LOW);
            POPK(a, V_LONG);
            y = wide_bits(&a, &b);
            POPK(b, V_LOW);
            POPK(a, V_LONG);
            x = wide_bits(&a, &b);
            set_wide(w, V_LONG, op == 0x61 ? x + y : x & y);
            PUSHW(w);
            break;
        }
        case 0x79:                                       /* lshl */
            POPK(v, V_INT);
            POPK(b, V_LOW);
            POPK(a, V_LONG);
            set_wide(w, V_LONG, wide_bits(&a, &b) << ((uint32_t)v.i & 63u));
            PUSHW(w);
            break;
        case 0x85:                                       /* i2l */
            POPK(v, V_INT);
            set_wide(w, V_LONG, (uint64_t)(int64_t)v.i);
            PUSHW(w);
            break;
        case 0x91:                                       /* i2b */
            POPK(v, V_INT);
            v.i = (int8_t)(v.i & 0xff);
            PUSH(v);
            break;
        case 0x92:                                       /* i2c */
            POPK(v, V_INT);
            v.i &= 0xffff;
            PUSH(v);
            break;
        case 0xb0:                                       /* areturn */
            POP(v);
            if (!is_ref(&v))
                return fail("référence attendue");
            *result = v;
            return 0;
        case 0xac:                                       /* ireturn */
            POPK(v, V_INT);
            *result = v;
            return 0;
        case 0xaf:                                       /* dreturn */
            POPK(result[1], V_LOW);
            POPK(result[0], V_DOUBLE);
            return 0;
        case 0xb1:                                       /* return */
            result->kind = V_NONE;
            return 0;
        case 0xb2:                                       /* getstatic */
        case 0xb3: {                                     /* putstatic */
            memref r;
            value *cell;
            int d, rank = 0;
            NEED(2);
            d = resolve_field(m, cls, be16(code.code + pc), 1, &r, &rank);
            pc += 2;
            if (d == -2) {
                if (op == 0xb3) {
                    /* System.<clinit> met out à null : ignoré, le stub reste */
                    POP(v);
                    if (v.kind != V_NULL)
                        return fail("System.out : écriture non gérée");
                    break;
                }
                v.kind = V_STDOUT;
                PUSH(v);
                break;
            }
            if (d < 0 || init_class(m, d, depth) != 0) return -1;
            cell = &m->cells[m->field_slot[m->cls[d].field_base + (size_t)rank]];
            if (op == 0xb3) POPW(w);
            else memcpy(w, cell, (is_wide(cell) ? 2 : 1) * sizeof *cell);
            if (check_field(cf, &r, &w[0]) != 0) return -1;
            if (op == 0xb2) PUSHW(w);
            else memcpy(cell, w, (is_wide(cell) ? 2 : 1) * sizeof *cell);
            break;
        }
        case 0xb4:                                       /* getfield */
        case 0xb5: {                                     /* putfield */
            memref r;
            value *cell;
            int d, rank = 0;
            NEED(2);
            d = resolve_field(m, cls, be16(code.code + pc), 0, &r, &rank);
            pc += 2;
            if (d < 0) return -1;
            if (op == 0xb5) POPW(w);
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_REF || !is_assignable(m, m->obj[a.i].cls, d))
                return fail_ref("objet d'une autre classe", cf, &r);
            cell = &m->cells[m->obj[a.i].start +
                   (size_t)m->field_slot[m->cls[d].field_base + (size_t)rank]];
            if (op == 0xb4) memcpy(w, cell, (is_wide(cell) ? 2 : 1) * sizeof *cell);
            if (check_field(cf, &r, &w[0]) != 0) return -1;
            if (op == 0xb4) PUSHW(w);
            else memcpy(cell, w, (is_wide(cell) ? 2 : 1) * sizeof *cell);
            break;
        }
        case 0xbb: {                                     /* new */
            uint16_t idx;
            int c;
            NEED(2);
            idx = be16(code.code + pc);
            pc += 2;
            if (classfile_utf8_eq(cf, class_name(cf, idx), "java/lang/StringBuilder")) {
                if (m->sb_count >= INTERP_SB_MAX) return fail("trop de StringBuilder");
                m->sb[m->sb_count].len = 0;
                v.kind = V_SB;
                v.i = m->sb_count++;
            } else {
                if ((c = resolve_class(m, cls, idx)) < 0 ||
                    init_class(m, c, depth) != 0) return -1;
                if (m->cls[c].elem ||
                    (m->cls[c].cf && (m->cls[c].cf->access_flags &
                                      (ACC_INTERFACE | ACC_ABSTRACT))))
                    return fail("new : classe abstraite ou tableau");
                if (new_object(m, c, &v) != 0) return -1;
            }
            PUSH(v);
            break;
        }
        case 0xbc:                                       /* newarray */
        case 0xbd: {                                     /* anewarray */
            int c;
            if (op == 0xbc) {
                uint8_t t;
                NEED(1);
                t = code.code[pc++];
                if (t != 4 && t != 5 && t != 8 && t != 10)
                    return fail("newarray : type d'élément non géré");
                c = find_class_z(m, t == 4 ? "[Z" : t == 5 ? "[C" :
                                    t == 8 ? "[B" : "[I");
            } else {
                NEED(2);
                c = resolve_class(m, cls, be16(code.code + pc));
                pc += 2;
                if (c >= 0) c = array_of(m, c);
            }
            if (c < 0) return -1;
            POPK(a, V_INT);
            if (a.i < 0) {
                char msg[16];
                sprintf(msg, "%ld", (long)a.i);
                THROW("java/lang/NegativeArraySizeException", msg);
            }
            if (new_array(m, c, a.i, &v) != 0) return -1;
            PUSH(v);
            break;
        }
        case 0xbe:                                       /* arraylength */
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind != V_REF || !m->cls[m->obj[a.i].cls].elem)
                return fail("tableau attendu");
            v.kind = V_INT;
            v.i = m->obj[a.i].len;
            PUSH(v);
            break;
        case 0xbf:                                       /* athrow */
            POP(v);
            if (v.kind == V_NULL) THROW_NPE();
            if (v.kind != V_REF) return fail("athrow : exception attendue");
            m->pending = v;
            goto throw_exc;
        case 0xc0:                                       /* checkcast */
        case 0xc1: {                                     /* instanceof */
            int s, t, ok;
            NEED(2);
            t = resolve_class(m, cls, be16(code.code + pc));
            pc += 2;
            if (t < 0) return -1;
            POP(a);
            if (!is_ref(&a)) return fail("référence attendue");
            ok = 0;
            if (a.kind != V_NULL) {
                if ((s = class_of(m, &a)) < 0) return -1;
                ok = is_assignable(m, s, t);
            }
            if (op == 0xc1) {
                v.kind = V_INT;
                v.i = ok;
                PUSH(v);
            } else {
                if (!ok && a.kind != V_NULL) {
                    if (vm_throw(m, "java/lang/ClassCastException", NULL, 0,
                                 depth) < 0) return -1;
                    goto throw_exc;
                }
                PUSH(a);
            }
            break;
        }
        case 0xc2:                                       /* monitorenter */
        case 0xc3:                                       /* monitorexit */
            /* un seul thread : un verrou ne bloque jamais */
            POP(a);
            if (a.kind == V_NULL) THROW_NPE();
            if (a.kind == V_INT) return fail("référence attendue");
            break;
        case 0xb6:                                       /* invokevirtual */
        case 0xb7:                                       /* invokespecial */
        case 0xb8:                                       /* invokestatic */
        case 0xb9: {                                     /* invokeinterface */
            uint16_t idx;
            NEED(op == 0xb9 ? 4 : 2);
            idx = be16(code.code + pc);
            pc += op == 0xb9 ? 4 : 2;
            rc = call_method(m, cls, op, idx, stack, &sp, depth, w);
            if (rc < 0) return -1;
            if (rc > 0) goto throw_exc;
            if (w[0].kind != V_NONE) PUSHW(w);
            break;
        }
        default:
            fprintf(stderr, "interp : opcode 0x%02x non géré (pc=%lu, méthode "
                    "%.*s.%.*s)\n", op, (unsigned long)op_pc,
                    (int)m->cls[cls].name_len, m->cls[cls].name,
                    (int)cf->cp[method->name_idx].utf8_len,
                    (const char *)cf->cp[method->name_idx].utf8);
            return -1;
        }
        continue;

throw_exc:                       /* m->pending : l'exception levée à op_pc */
        v = m->pending;
        rc = find_handler(m, cf, &code, op_pc, m->obj[v.i].cls, &handler);
        if (rc < 0) return -1;
        if (rc == 0) return 1;
        sp = 0;
        PUSH(v);
        pc = handler;
    }
}

/* Classe de base sans chargeur : pas de méthodes, `cells` champs. */
static int add_reduced_class(vm *m, const char *name, int cells) {
    int c = add_class(m, name, strlen(name));
    if (c < 0) return -1;
    m->cls[c].super = m->object_cls;
    m->cls[c].inst_cells = cells;
    m->cls[c].init = INIT_DONE;
    return c;
}

/* Charge et initialise java/lang/Object et java/lang/String. */
static int init_base(vm *m) {
    m->object_cls = m->string_cls = -1;
    if (!m->load) {
        m->object_cls = add_reduced_class(m, "java/lang/Object", 0);
        m->string_cls = add_reduced_class(m, "java/lang/String", 2);
        m->str_value = 0;
        m->str_coder = 1;
        return 0;
    }
    if ((m->object_cls = find_class_z(m, "java/lang/Object")) < 0 ||
        (m->string_cls = find_class_z(m, "java/lang/String")) < 0) return -1;
    m->str_value = instance_slot(m, m->string_cls, "value");
    m->str_coder = instance_slot(m, m->string_cls, "coder");
    if (m->str_value < 0 || m->str_coder < 0)
        return fail("java/lang/String : champs value et coder attendus");
    return init_class(m, m->string_cls, 0);
}

int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out) {
    static vm m;  /* trop gros pour la pile (tailles dans interp.h) */
    const member *entry;
    const cp_entry *name;
    value arg, result[2];
    int c, rc;

    (void)len;    /* déjà validé par classfile_parse */
    memset(&m, 0, sizeof m);
    m.out = out;
    m.load = user_loader;
    m.load_ctx = user_loader_ctx;
    if (init_base(&m) != 0) return -1;

    if (!class_name(cf, cf->this_class)) return fail("this_class invalide");
    name = &cf->cp[class_name(cf, cf->this_class)];
    if ((c = add_class(&m, (const char *)name->utf8, name->utf8_len)) < 0) return -1;
    m.cls[c].cf = cf;
    m.cls[c].attrs = attrs;
    m.cls[c].data = data;
    if (link_class(&m, c) != 0 || init_class(&m, c, 0) != 0) return -1;

    entry = method_z(&m, c, "main", "([Ljava/lang/String;)V");
    if (!entry || !(entry->access_flags & ACC_STATIC))
        return fail("méthode main introuvable");
    rc = find_class_z(&m, "[Ljava/lang/String;");
    if (rc < 0 || new_array(&m, rc, 0, &arg) != 0) return -1;
    rc = execute(&m, c, entry, &arg, 1, 0, result);
    if (rc > 0) report_uncaught(&m);
    return rc == 0 ? 0 : -1;
}
