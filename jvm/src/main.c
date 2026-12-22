/* Outil de test : lit un fichier .class et affiche son contenu. */
#include <stdio.h>
#include <stdlib.h>
#include "classfile.h"

#define CP_MAX      8192
#define FIELD_MAX   128
#define METHOD_MAX  256
#define ATTR_MAX    2048

static void print_utf8(const classfile *cf, uint16_t idx) {
    if (idx == 0 || idx >= cf->cp_count || cf->cp[idx].tag != CP_UTF8) {
        printf("?");
        return;
    }
    printf("%.*s", (int)cf->cp[idx].utf8_len, (const char *)cf->cp[idx].utf8);
}

static void dump_code(const code_attr *c) {
    uint32_t i;
    printf("      Code: max_stack=%u max_locals=%u length=%lu\n",
           c->max_stack, c->max_locals, (unsigned long)c->code_length);
    printf("      ");
    for (i = 0; i < c->code_length; i++) {
        printf("%02x ", c->code[i]);
        if ((i + 1) % 16 == 0 && i + 1 < c->code_length) printf("\n      ");
    }
    printf("\n");
}

int main(int argc, char **argv) {
    FILE *f;
    long sz;
    uint8_t *buf;
    cp_entry cp[CP_MAX];
    member fields[FIELD_MAX];
    member methods[METHOD_MAX];
    attribute attrs[ATTR_MAX];
    classfile_mem mem;
    classfile cf;
    int r;
    uint16_t i;

    if (argc != 2) {
        fprintf(stderr, "usage: %s fichier.class\n", argv[0]);
        return 2;
    }

    f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); fprintf(stderr, "fichier vide\n"); return 1; }

    buf = malloc((size_t)sz);
    if (!buf) { fclose(f); return 1; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        fclose(f); free(buf); fprintf(stderr, "lecture incomplète\n"); return 1;
    }
    fclose(f);

    mem.cp = cp;           mem.cp_max = CP_MAX;
    mem.fields = fields;   mem.field_max = FIELD_MAX;
    mem.methods = methods; mem.method_max = METHOD_MAX;
    mem.attrs = attrs;     mem.attr_max = ATTR_MAX;

    r = classfile_parse(buf, (size_t)sz, &cf, &mem);
    if (r != 0) {
        fprintf(stderr, "échec du parsing (code %d)\n", r);
        free(buf);
        return 1;
    }

    printf("version %u.%u, constant pool : %u entrées\n",
           cf.major_version, cf.minor_version, (unsigned)cf.cp_count);
    printf("classe : ");
    if (cf.this_class < cf.cp_count && cf.cp[cf.this_class].tag == CP_CLASS)
        print_utf8(&cf, cf.cp[cf.this_class].ref1);
    else
        printf("?");
    printf(" (access 0x%04x)\n", cf.access_flags);

    printf("champs (%u) :\n", (unsigned)cf.field_count);
    for (i = 0; i < cf.field_count; i++) {
        printf("  ");
        print_utf8(&cf, cf.fields[i].name_idx);
        printf(" : ");
        print_utf8(&cf, cf.fields[i].desc_idx);
        printf("\n");
    }

    printf("méthodes (%u) :\n", (unsigned)cf.method_count);
    for (i = 0; i < cf.method_count; i++) {
        code_attr code;
        const member *m = &cf.methods[i];
        printf("  ");
        print_utf8(&cf, m->name_idx);
        printf(" ");
        print_utf8(&cf, m->desc_idx);
        printf(" (access 0x%04x)\n", m->access_flags);
        if (classfile_get_code(&cf, m, mem.attrs, &code) == 0) {
            dump_code(&code);
        } else {
            printf("      (pas de Code)\n");
        }
    }

    free(buf);
    return 0;
}
