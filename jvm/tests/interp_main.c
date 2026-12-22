/* Charge un .class et exécute sa méthode main avec l'interpréteur.
 *
 * Les autres classes sont cherchées dans le module java.base du jimage, puis
 * dans le dossier du .class donné. Jimage utilisé : la variable
 * d'environnement JVM_MODULES si elle existe, sinon
 * ../tools/jdk21/lib/modules par rapport au dossier de l'exécutable. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/interp.h"
#include "../src/jimage.h"

#define CP_MAX      INTERP_CP_MAX
#define FIELD_MAX   128
#define METHOD_MAX  256
#define ATTR_MAX    2048
#define FILE_MAX    (1024L * 1024L)
#define PATH_CAP    4096

static cp_entry cp[CP_MAX];
static member fields[FIELD_MAX];
static member methods[METHOD_MAX];
static attribute attrs[ATTR_MAX];

typedef struct {
    jimage img;
    const char *file;    /* .class donné ; son dossier contient les autres */
    size_t dir_len;
} class_source;

/* Longueur de la partie dossier d'un chemin, '/' compris. */
static size_t dir_len(const char *path) {
    const char *p = strrchr(path, '/');
    return p ? (size_t)(p - path) + 1 : 0;
}

/* Voir interp_loader dans interp.h. */
static int load_class(void *ctx, const char *name, uint8_t *buf, size_t cap,
                      size_t *len) {
    class_source *src = ctx;
    static char path[PATH_CAP];
    jimage_location loc;
    FILE *f;
    int r;

    if (src->dir_len + strlen(name) + 32 > sizeof path) return -1;
    sprintf(path, "/java.base/%s.class", name);
    r = jimage_find(&src->img, path, &loc);
    if (r == JIMAGE_OK) {
        r = jimage_read(&src->img, &loc, buf, cap);
        if (r == JIMAGE_OK) {
            *len = (size_t)loc.size;
            return 0;
        }
    }
    if (r != JIMAGE_E_NOT_FOUND) {
        fprintf(stderr, "jimage : %s : %s\n", path, jimage_strerror(r));
        return -1;
    }

    sprintf(path, "%.*s%s.class", (int)src->dir_len, src->file, name);
    f = fopen(path, "rb");
    if (!f) return 1;
    *len = fread(buf, 1, cap, f);
    r = ferror(f) || fgetc(f) != EOF ? -1 : 0;   /* illisible ou trop gros */
    fclose(f);
    return r;
}

/* Ouvre le jimage et installe le chargeur. */
static int open_modules(class_source *src, const char *exe) {
    static char path[PATH_CAP];
    const char *file = getenv("JVM_MODULES");
    size_t n = dir_len(exe);
    int r;

    if (!file) {
        if (n + 64 > sizeof path) return -1;
        sprintf(path, "%.*s../tools/jdk21/lib/modules", (int)n, exe);
        file = path;
    }
    r = jimage_open(&src->img, file);
    if (r != JIMAGE_OK) {
        fprintf(stderr, "jimage : %s : %s\n", file, jimage_strerror(r));
        return -1;
    }
    interp_set_loader(load_class, src);
    return 0;
}

int main(int argc, char **argv) {
    static class_source src;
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

    src.file = argv[1];
    src.dir_len = dir_len(argv[1]);
    if (open_modules(&src, argv[0]) != 0) {
        free(buf);
        return 1;
    }
    r = interp_run_main(&cf, attrs, buf, (size_t)sz, stdout);
    jimage_close(&src.img);
    free(buf);
    return r == 0 ? 0 : 1;
}
