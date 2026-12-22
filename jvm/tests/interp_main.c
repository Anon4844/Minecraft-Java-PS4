/* Charge un .class et exécute sa méthode main avec l'interpréteur. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/interp.h"

#define CP_MAX      INTERP_CP_MAX
#define FIELD_MAX   128
#define METHOD_MAX  256
#define ATTR_MAX    2048
#define FILE_MAX    (1024L * 1024L)

static cp_entry cp[CP_MAX];
static member fields[FIELD_MAX];
static member methods[METHOD_MAX];
static attribute attrs[ATTR_MAX];

int main(int argc, char **argv) {
    classfile_mem mem;
    classfile cf;
    uint8_t *buf;
    FILE *f;
    long sz;
    int r;

    if (argc != 2) {
        fprintf(stderr, "usage: %s fichier.class\n", argv[0]);
        return 2;
    }

    f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return 1; }
    if (fseek(f, 0, SEEK_END) != 0 || (sz = ftell(f)) <= 0 || sz > FILE_MAX ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        fprintf(stderr, "fichier vide, trop gros ou illisible\n");
        return 1;
    }
    buf = malloc((size_t)sz);
    if (!buf) { fclose(f); return 1; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        fclose(f);
        free(buf);
        fprintf(stderr, "lecture incomplète\n");
        return 1;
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

    r = interp_run_main(&cf, attrs, buf, (size_t)sz, stdout);
    free(buf);
    return r == 0 ? 0 : 1;
}
