/* Inventaire des opcodes et références utilisés par des classes du JDK.
 * usage (depuis jvm/) : inventory [image [classe...]] > report.md
 *
 *   gcc -std=c99 -Wall -Wextra -Werror -pedantic -Isrc -o build/inventory \
 *       tests/tools_inventory/inventory.c src/classfile.c src/jimage.c
 *
 * Analyse statique : toutes les méthodes de chaque classe sont parcourues.
 * Sont ajoutées à la liste de départ les superclasses, les interfaces et les
 * classes internes référencées des classes parcourues. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "classfile.h"
#include "jimage.h"

#define ACC_NATIVE 0x0100
#define MAX_CLASSES 512
#define MAX_REFS 8192
#define NAME_CAP 512

/* Noms des opcodes 0x00 à 0xc9, dans l'ordre (JVMS chapitre 6). */
static const char *const names[] = {
    "nop", "aconst_null", "iconst_m1", "iconst_0", "iconst_1", "iconst_2",
    "iconst_3", "iconst_4", "iconst_5", "lconst_0", "lconst_1", "fconst_0",
    "fconst_1", "fconst_2", "dconst_0", "dconst_1", "bipush", "sipush", "ldc",
    "ldc_w", "ldc2_w", "iload", "lload", "fload", "dload", "aload", "iload_0",
    "iload_1", "iload_2", "iload_3", "lload_0", "lload_1", "lload_2",
    "lload_3", "fload_0", "fload_1", "fload_2", "fload_3", "dload_0",
    "dload_1", "dload_2", "dload_3", "aload_0", "aload_1", "aload_2",
    "aload_3", "iaload", "laload", "faload", "daload", "aaload", "baload",
    "caload", "saload", "istore", "lstore", "fstore", "dstore", "astore",
    "istore_0", "istore_1", "istore_2", "istore_3", "lstore_0", "lstore_1",
    "lstore_2", "lstore_3", "fstore_0", "fstore_1", "fstore_2", "fstore_3",
    "dstore_0", "dstore_1", "dstore_2", "dstore_3", "astore_0", "astore_1",
    "astore_2", "astore_3", "iastore", "lastore", "fastore", "dastore",
    "aastore", "bastore", "castore", "sastore", "pop", "pop2", "dup",
    "dup_x1", "dup_x2", "dup2", "dup2_x1", "dup2_x2", "swap", "iadd", "ladd",
    "fadd", "dadd", "isub", "lsub", "fsub", "dsub", "imul", "lmul", "fmul",
    "dmul", "idiv", "ldiv", "fdiv", "ddiv", "irem", "lrem", "frem", "drem",
    "ineg", "lneg", "fneg", "dneg", "ishl", "lshl", "ishr", "lshr", "iushr",
    "lushr", "iand", "land", "ior", "lor", "ixor", "lxor", "iinc", "i2l",
    "i2f", "i2d", "l2i", "l2f", "l2d", "f2i", "f2l", "f2d", "d2i", "d2l",
    "d2f", "i2b", "i2c", "i2s", "lcmp", "fcmpl", "fcmpg", "dcmpl", "dcmpg",
    "ifeq", "ifne", "iflt", "ifge", "ifgt", "ifle", "if_icmpeq", "if_icmpne",
    "if_icmplt", "if_icmpge", "if_icmpgt", "if_icmple", "if_acmpeq",
    "if_acmpne", "goto", "jsr", "ret", "tableswitch", "lookupswitch",
    "ireturn", "lreturn", "freturn", "dreturn", "areturn", "return",
    "getstatic", "putstatic", "getfield", "putfield", "invokevirtual",
    "invokespecial", "invokestatic", "invokeinterface", "invokedynamic",
    "new", "newarray", "anewarray", "arraylength", "athrow", "checkcast",
    "instanceof", "monitorenter", "monitorexit", "wide", "multianewarray",
    "ifnull", "ifnonnull", "goto_w", "jsr_w"
};
#define NOPS ((int)(sizeof names / sizeof names[0]))

/* Opcodes traités par src/interp.c (relevés à la main, bornes incluses). */
static const unsigned char handled[][2] = {
    {0x00, 0x08}, {0x10, 0x13}, {0x15, 0x15}, {0x19, 0x1d}, {0x2a, 0x2e},
    {0x36, 0x36}, {0x3a, 0x3e}, {0x4b, 0x4f}, {0x57, 0x57}, {0x59, 0x5c},
    {0x60, 0x60}, {0x64, 0x64}, {0x68, 0x68}, {0x6c, 0x6c}, {0x70, 0x70},
    {0x74, 0x74}, {0x78, 0x78}, {0x7a, 0x7a}, {0x7c, 0x7c}, {0x7e, 0x7e},
    {0x80, 0x80}, {0x82, 0x82}, {0x84, 0x84}, {0x99, 0xa7}, {0xac, 0xac},
    {0xb0, 0xb8}, {0xbb, 0xbc}, {0xbe, 0xbf}, {0xc4, 0xc4}, {0xc6, 0xc7}
};

static char classes[MAX_CLASSES][NAME_CAP];
static int nclasses;
static char supers[MAX_CLASSES][2048];
static int found[MAX_CLASSES];

typedef struct { char *text; unsigned long count; } item;
typedef struct { item v[MAX_REFS]; int n; } set;
static set invokes, fields_used, types_used, natives, ldc_kinds;

static unsigned long freq[256];

static void die(const char *what, const char *why) {
    fprintf(stderr, "inventory : %s : %s\n", what, why);
    exit(1);
}

static void set_add(set *s, const char *text) {
    int i;
    for (i = 0; i < s->n; i++)
        if (strcmp(s->v[i].text, text) == 0) { s->v[i].count++; return; }
    if (s->n >= MAX_REFS) die("table pleine", text);
    s->v[s->n].text = malloc(strlen(text) + 1);
    if (!s->v[s->n].text) die("malloc", text);
    strcpy(s->v[s->n].text, text);
    s->v[s->n++].count = 1;
}

static void add_class(const char *name) {
    int i;
    for (i = 0; i < nclasses; i++)
        if (strcmp(classes[i], name) == 0) return;
    if (nclasses >= MAX_CLASSES || strlen(name) >= NAME_CAP)
        die("trop de classes", name);
    strcpy(classes[nclasses++], name);
}

static void utf(const classfile *cf, uint16_t idx, char *out) {
    if (idx == 0 || idx >= cf->cp_count || cf->cp[idx].tag != CP_UTF8 ||
        cf->cp[idx].utf8_len >= NAME_CAP)
        die("UTF8 invalide ou trop long", "constant pool");
    memcpy(out, cf->cp[idx].utf8, cf->cp[idx].utf8_len);
    out[cf->cp[idx].utf8_len] = 0;
}

static void cls(const classfile *cf, uint16_t idx, char *out) {
    if (idx == 0 || idx >= cf->cp_count || cf->cp[idx].tag != CP_CLASS)
        die("entrée Class invalide", "constant pool");
    utf(cf, cf->cp[idx].ref1, out);
}

static unsigned be16(const uint8_t *p) { return (unsigned)((p[0] << 8) | p[1]); }

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)be16(p) << 16) | be16(p + 2);
}

/* Longueur totale de l'instruction à `pc`. */
static uint32_t insn_len(const uint8_t *c, uint32_t len, uint32_t pc) {
    uint8_t op = c[pc];
    uint32_t p;

    if (op >= NOPS) die("opcode inconnu", "Code");
    if (op == 0xaa || op == 0xab) {             /* tableswitch, lookupswitch */
        p = (pc + 4) & ~(uint32_t)3;
        if (p + 12 > len) die("switch tronqué", names[op]);
        if (op == 0xaa)
            return p + 12 + 4 * (be32(c + p + 8) - be32(c + p + 4) + 1) - pc;
        return p + 8 + 8 * be32(c + p + 4) - pc;
    }
    if (op == 0xc4) {                           /* wide */
        if (pc + 1 >= len) die("wide tronqué", "Code");
        return c[pc + 1] == 0x84 ? 6 : 4;
    }
    if (op == 0x10 || op == 0x12 || (op >= 0x15 && op <= 0x19) ||
        (op >= 0x36 && op <= 0x3a) || op == 0xa9 || op == 0xbc)
        return 2;
    if (op == 0x11 || op == 0x13 || op == 0x14 || op == 0x84 ||
        (op >= 0x99 && op <= 0xa8) || (op >= 0xb2 && op <= 0xb8) ||
        op == 0xbb || op == 0xbd || op == 0xc0 || op == 0xc1 ||
        op == 0xc6 || op == 0xc7)
        return 3;
    if (op == 0xc5) return 4;
    if (op == 0xb9 || op == 0xba || op == 0xc8 || op == 0xc9) return 5;
    return 1;
}

static void add_ref(const classfile *cf, uint16_t idx, set *s, const char *op) {
    char c[NAME_CAP], n[NAME_CAP], d[NAME_CAP], line[4 * NAME_CAP];
    uint16_t nat;

    if (idx == 0 || idx >= cf->cp_count) die("référence invalide", op);
    cls(cf, cf->cp[idx].ref1, c);
    nat = cf->cp[idx].ref2;
    utf(cf, cf->cp[nat].ref1, n);
    utf(cf, cf->cp[nat].ref2, d);
    sprintf(line, "%s.%s %s (%s)", c, n, d, op);
    set_add(s, line);
}

static void scan_code(const classfile *cf, const code_attr *code,
                      const char *self) {
    uint32_t pc = 0, n;

    while (pc < code->code_length) {
        uint8_t op = code->code[pc];
        n = insn_len(code->code, code->code_length, pc);
        if (n > code->code_length - pc) die("instruction tronquée", self);
        freq[op]++;
        if (op >= 0xb2 && op <= 0xb5)
            add_ref(cf, (uint16_t)be16(code->code + pc + 1), &fields_used,
                    names[op]);
        else if (op >= 0xb6 && op <= 0xb9)
            add_ref(cf, (uint16_t)be16(code->code + pc + 1), &invokes,
                    names[op]);
        else if (op == 0xbb || op == 0xbd || op == 0xc0 || op == 0xc1 ||
                 op == 0xc5) {
            char c[NAME_CAP], line[2 * NAME_CAP];
            cls(cf, (uint16_t)be16(code->code + pc + 1), c);
            sprintf(line, "%s (%s)", c, names[op]);
            set_add(&types_used, line);
        } else if (op >= 0x12 && op <= 0x14) {
            unsigned idx = op == 0x12 ? code->code[pc + 1]
                                      : be16(code->code + pc + 1);
            const char *k = "autre";
            if (idx == 0 || idx >= cf->cp_count) die("ldc invalide", self);
            switch (cf->cp[idx].tag) {
            case CP_INTEGER: k = "Integer"; break;
            case CP_FLOAT: k = "Float"; break;
            case CP_LONG: k = "Long"; break;
            case CP_DOUBLE: k = "Double"; break;
            case CP_STRING: k = "String"; break;
            case CP_CLASS: k = "Class"; break;
            case CP_METHOD_TYPE: k = "MethodType"; break;
            case CP_METHOD_HANDLE: k = "MethodHandle"; break;
            case CP_DYNAMIC: k = "Dynamic"; break;
            default: break;
            }
            set_add(&ldc_kinds, k);
        }
        pc += n;
    }
}

/* classfile_parse saute les interfaces : on les relit après la pool. */
static size_t after_pool(const classfile *cf) {
    size_t p = 10;
    uint16_t i;
    for (i = 1; i < cf->cp_count; i++) {
        uint8_t tag = cf->cp[i].tag;
        p++;
        switch (tag) {
        case CP_UTF8: p += 2u + cf->cp[i].utf8_len; break;
        case CP_LONG:
        case CP_DOUBLE: p += 8; i++; break;
        case CP_CLASS:
        case CP_STRING:
        case CP_METHOD_TYPE:
        case CP_MODULE:
        case CP_PACKAGE: p += 2; break;
        case CP_METHOD_HANDLE: p += 3; break;
        default: p += 4; break;
        }
    }
    return p;
}

static void scan_class(jimage *img, int ci) {
    static uint8_t buf[1 << 21];
    static cp_entry cp[65535];
    static member fields[8192], methods[8192];
    static attribute attrs[65535];
    classfile_mem mem;
    classfile cf;
    jimage_location loc;
    char path[NAME_CAP + 32], sup[NAME_CAP], name[NAME_CAP], desc[NAME_CAP];
    char line[4 * NAME_CAP];
    size_t p;
    unsigned ni, k;
    uint16_t i;
    int r;

    mem.cp = cp; mem.cp_max = 65535;
    mem.fields = fields; mem.field_max = 8192;
    mem.methods = methods; mem.method_max = 8192;
    mem.attrs = attrs; mem.attr_max = 65535;

    sprintf(path, "/java.base/%s.class", classes[ci]);
    r = jimage_find(img, path, &loc);
    if (r == JIMAGE_E_NOT_FOUND) return;
    if (r == JIMAGE_OK) r = jimage_read(img, &loc, buf, sizeof buf);
    if (r != JIMAGE_OK) die(path, jimage_strerror(r));
    if (classfile_parse(buf, (size_t)loc.size, &cf, &mem) != 0)
        die(path, "classfile_parse");
    found[ci] = 1;

    sup[0] = 0;
    if (cf.super_class) { cls(&cf, cf.super_class, sup); add_class(sup); }
    sprintf(supers[ci], "%s |", sup[0] ? sup : "-");
    p = after_pool(&cf) + 6;
    ni = be16(buf + p);
    for (k = 0; k < ni; k++) {
        cls(&cf, (uint16_t)be16(buf + p + 2 + 2 * k), name);
        add_class(name);
        if (strlen(supers[ci]) + strlen(name) + 3 >= sizeof supers[ci])
            die("trop d'interfaces", path);
        strcat(supers[ci], " ");
        strcat(supers[ci], name);
    }

    /* classes internes référencées d'une classe parcourue */
    for (i = 1; i < cf.cp_count; i++) {
        const char *d;
        if (cf.cp[i].tag != CP_CLASS) continue;
        utf(&cf, cf.cp[i].ref1, name);
        d = strchr(name, '$');
        if (name[0] != '[' && d &&
            strncmp(name, classes[ci], (size_t)(d - name)) == 0 &&
            (classes[ci][d - name] == 0 || classes[ci][d - name] == '$'))
            add_class(name);
    }

    for (i = 0; i < cf.method_count; i++) {
        code_attr code;
        utf(&cf, cf.methods[i].name_idx, name);
        utf(&cf, cf.methods[i].desc_idx, desc);
        if (cf.methods[i].access_flags & ACC_NATIVE) {
            sprintf(line, "%s.%s %s", classes[ci], name, desc);
            set_add(&natives, line);
        }
        if (classfile_get_code(&cf, &cf.methods[i], attrs, &code) == 0)
            scan_code(&cf, &code, classes[ci]);
    }
}

static int by_text(const void *a, const void *b) {
    return strcmp(((const item *)a)->text, ((const item *)b)->text);
}

static int by_freq(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    if (freq[x] != freq[y]) return freq[x] < freq[y] ? 1 : -1;
    return x - y;
}

static int is_handled(int op) {
    size_t k;
    for (k = 0; k < sizeof handled / sizeof handled[0]; k++)
        if (op >= handled[k][0] && op <= handled[k][1]) return 1;
    return 0;
}

static void print_set(const char *title, set *s) {
    int i;
    qsort(s->v, (size_t)s->n, sizeof s->v[0], by_text);
    printf("\n## %s (%d distinctes)\n\n", title, s->n);
    for (i = 0; i < s->n; i++)
        printf("- `%s` : %lu\n", s->v[i].text, s->v[i].count);
}

int main(int argc, char **argv) {
    static const char *const roots[] = {
        "java/util/ArrayList", "java/lang/String", "java/lang/Integer",
        "java/lang/Object", "java/util/AbstractList",
        "java/util/AbstractCollection", "java/lang/Number",
        "java/lang/Comparable", "java/lang/Iterable", "java/util/Collection",
        "java/util/List", "java/util/RandomAccess", "java/lang/CharSequence"
    };
    const char *file = argc > 1 ? argv[1] : "tools/jdk21/lib/modules";
    jimage img;
    int i, r, order[256], nops = 0, nmissing = 0, nfound = 0;
    unsigned long total = 0, missing_total = 0;

    if (argc > 2)
        for (i = 2; i < argc; i++) add_class(argv[i]);
    else
        for (i = 0; i < (int)(sizeof roots / sizeof roots[0]); i++)
            add_class(roots[i]);
    r = jimage_open(&img, file);
    if (r != JIMAGE_OK) die(file, jimage_strerror(r));
    for (i = 0; i < nclasses; i++) scan_class(&img, i);  /* nclasses croît */
    jimage_close(&img);

    for (i = 0; i < 256; i++)
        if (freq[i]) {
            order[nops++] = i;
            total += freq[i];
            if (!is_handled(i)) { nmissing++; missing_total += freq[i]; }
        }
    qsort(order, (size_t)nops, sizeof order[0], by_freq);
    for (i = 0; i < nclasses; i++) nfound += found[i];

    printf("# Inventaire des classes JDK\n\n");
    printf("Analyse statique de toutes les méthodes des classes ci-dessous, "
           "exécutées ou non par Jdk1, Jdk2 et Jdk3. Les classes seulement "
           "appelées (hors superclasses, interfaces et classes internes) ne "
           "sont pas parcourues.\n\n");
    printf("- Classes parcourues : %d\n- Instructions : %lu\n"
           "- Opcodes distincts : %d\n- Opcodes non gérés : %d "
           "(%lu instructions)\n", nfound, total, nops, nmissing,
           missing_total);

    printf("\n## Classes, superclasses et interfaces\n\n"
           "| Classe | Superclasse | Interfaces |\n|---|---|---|\n");
    for (i = 0; i < nclasses; i++) {
        char *bar;
        if (!found[i]) {
            printf("| `%s` | introuvable dans java.base | |\n", classes[i]);
            continue;
        }
        bar = strchr(supers[i], '|');
        printf("| `%s` | %.*s| %s |\n", classes[i], (int)(bar - supers[i]),
               supers[i], bar + 1);
    }

    printf("\n## Opcodes non gérés par src/interp.c\n\n"
           "| Code | Nom | Fréquence |\n|---|---|---|\n");
    for (i = 0; i < nops; i++)
        if (!is_handled(order[i]))
            printf("| 0x%02x | %s | %lu |\n", order[i], names[order[i]],
                   freq[order[i]]);
    printf("\nGestion partielle dans interp.c : `newarray` (int seulement), "
           "`wide` (iinc seulement), `ldc`/`ldc_w` (int et String seulement), "
           "accès aux champs et invocations (classe utilisateur et stubs "
           "seulement).\n");

    printf("\n## Tous les opcodes utilisés\n\n"
           "| Code | Nom | Fréquence | Géré |\n|---|---|---|---|\n");
    for (i = 0; i < nops; i++)
        printf("| 0x%02x | %s | %lu | %s |\n", order[i], names[order[i]],
               freq[order[i]], is_handled(order[i]) ? "oui" : "non");

    print_set("Constantes chargées par ldc, ldc_w, ldc2_w", &ldc_kinds);
    print_set("Méthodes natives des classes parcourues", &natives);
    {
        /* externes : la classe cible n'est pas parcourue */
        static set ext, in;
        for (i = 0; i < invokes.n; i++) {
            const char *dot = strchr(invokes.v[i].text, '.');
            size_t len = (size_t)(dot - invokes.v[i].text);
            set *dst = &ext;
            for (r = 0; r < nclasses; r++)
                if (found[r] && strlen(classes[r]) == len &&
                    memcmp(classes[r], invokes.v[i].text, len) == 0)
                    dst = &in;
            dst->v[dst->n++] = invokes.v[i];
        }
        print_set("Méthodes externes appelées (classe non parcourue)", &ext);
        print_set("Méthodes appelées dans les classes parcourues", &in);
    }
    print_set("Champs accédés", &fields_used);
    print_set("Types utilisés (new, anewarray, checkcast, instanceof)",
              &types_used);
    return 0;
}
