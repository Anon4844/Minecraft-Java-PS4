/* Test du lecteur jimage.
 * usage : jimage_test [image [dossier_de_sortie]]
 * Avec un dossier de sortie (existant), les .class extraits y sont écrits
 * (Object.class, String.class, ArrayList.class) pour comparaison externe.
 *
 * Compilation, depuis jvm/ :
 *   gcc -std=c99 -Wall -Wextra -Werror -pedantic -Isrc -o build/jimage_test \
 *       src/jimage.c src/classfile.c tests/jimage_test.c */
#include <stdio.h>
#include <string.h>
#include "classfile.h"
#include "jimage.h"

#define CP_MAX     8192
#define FIELD_MAX  512
#define METHOD_MAX 1024
#define ATTR_MAX   8192

static uint8_t buf[1 << 20];
static cp_entry cp[CP_MAX];
static member fields[FIELD_MAX];
static member methods[METHOD_MAX];
static attribute attrs[ATTR_MAX];

static int passed, failed;

static int check(int ok, const char *subject, const char *what) {
    printf("[%s] %s : %s\n", ok ? "PASS" : "FAIL", subject, what);
    if (ok) passed++;
    else failed++;
    return ok;
}

static int write_file(const char *dir, const char *name, size_t n) {
    char path[1024];
    FILE *f;
    size_t w;
    int len = snprintf(path, sizeof path, "%s/%s.class", dir, name);
    if (len < 0 || (size_t)len >= sizeof path) return -1;
    f = fopen(path, "wb");
    if (!f) return -1;
    w = fwrite(buf, 1, n, f);
    return (fclose(f) == 0 && w == n) ? 0 : -1;
}

static void test_class(jimage *img, const char *internal, const char *simple,
                       const char *outdir) {
    char path[256];
    jimage_location loc;
    classfile cf;
    classfile_mem mem;
    size_t n;
    int r;

    snprintf(path, sizeof path, "/java.base/%s.class", internal);
    r = jimage_find(img, path, &loc);
    if (!check(r == JIMAGE_OK, path, jimage_strerror(r))) return;
    r = jimage_read(img, &loc, buf, sizeof buf);
    if (!check(r == JIMAGE_OK, simple, "lecture")) {
        printf("       %s\n", jimage_strerror(r));
        return;
    }
    n = (size_t)loc.size;
    check(n >= 4 && buf[0] == 0xCA && buf[1] == 0xFE &&
          buf[2] == 0xBA && buf[3] == 0xBE, simple, "magie CAFEBABE");

    mem.cp = cp;           mem.cp_max = CP_MAX;
    mem.fields = fields;   mem.field_max = FIELD_MAX;
    mem.methods = methods; mem.method_max = METHOD_MAX;
    mem.attrs = attrs;     mem.attr_max = ATTR_MAX;
    r = classfile_parse(buf, n, &cf, &mem);
    if (check(r == 0, simple, "classfile_parse")) {
        check(cf.this_class < cf.cp_count &&
              cf.cp[cf.this_class].tag == CP_CLASS &&
              classfile_utf8_eq(&cf, cf.cp[cf.this_class].ref1, internal),
              simple, "this_class correspond au nom demandé");
        printf("       %lu octets, version %u.%u, cp=%u, champs=%u, méthodes=%u\n",
               (unsigned long)n, (unsigned)cf.major_version,
               (unsigned)cf.minor_version, (unsigned)cf.cp_count,
               (unsigned)cf.field_count, (unsigned)cf.method_count);
    } else {
        printf("       code %d\n", r);
    }

    if (outdir) check(write_file(outdir, simple, n) == 0, simple, "écriture");
}

static void test_absent(jimage *img, const char *path) {
    jimage_location loc;
    check(jimage_find(img, path, &loc) == JIMAGE_E_NOT_FOUND,
          path[0] ? path : "(nom vide)", "absent, comme attendu");
}

int main(int argc, char **argv) {
    const char *file = argc > 1 ? argv[1] : "tools/jdk21/lib/modules";
    const char *outdir = argc > 2 ? argv[2] : NULL;
    jimage img;
    jimage_location loc;
    int r = jimage_open(&img, file);

    if (!check(r == JIMAGE_OK, file, jimage_strerror(r))) return 1;
    printf("       ressources=%lu table=%lu locations=%lu strings=%lu index=%lu\n",
           (unsigned long)img.resource_count, (unsigned long)img.table_length,
           (unsigned long)img.locations_size, (unsigned long)img.strings_size,
           (unsigned long)img.data_pos);

    test_class(&img, "java/lang/Object", "Object", outdir);
    test_class(&img, "java/lang/String", "String", outdir);
    test_class(&img, "java/util/ArrayList", "ArrayList", outdir);

    test_absent(&img, "/java.base/java/util/Inexistante.class");
    test_absent(&img, "/java.base/java/util/ArrayList.clas");
    test_absent(&img, "/java.base/java/util/ArrayList.class2");
    test_absent(&img, "java/util/ArrayList");
    test_absent(&img, "");

    r = jimage_find(&img, "/java.base/java/lang/Object.class", &loc);
    check(r == JIMAGE_OK && jimage_read(&img, &loc, buf, 16) == JIMAGE_E_TOO_SMALL,
          "Object", "buffer trop petit refusé");
    jimage_close(&img);

    check(jimage_open(&img, "tests/classes/Hello.class") == JIMAGE_E_MAGIC,
          "Hello.class", "refusé (pas une image jimage)");

    printf("Résumé : %d PASS, %d FAIL\n", passed, failed);
    return failed ? 1 : 0;
}
