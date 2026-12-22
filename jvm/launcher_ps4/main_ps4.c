/* Launcher PS4 de test : parse une classe Java embarquée et exécute son main
 * avec l'interpréteur minimal. Destiné à ShadPS4 uniquement (pas de PKG). */
#include <stdio.h>
#include "../src/classfile.h"
#include "../src/interp.h"
#include "hello_class_data.h"

#define CP_MAX     1024
#define FIELD_MAX   128
#define METHOD_MAX  256
#define ATTR_MAX   2048

static cp_entry   cp[CP_MAX];
static member     fields[FIELD_MAX];
static member     methods[METHOD_MAX];
static attribute  attrs[ATTR_MAX];

int main(void) {
    classfile cf;
    classfile_mem mem;
    int r;

    mem.cp = cp;           mem.cp_max = CP_MAX;
    mem.fields = fields;   mem.field_max = FIELD_MAX;
    mem.methods = methods; mem.method_max = METHOD_MAX;
    mem.attrs = attrs;     mem.attr_max = ATTR_MAX;

    printf("launcher: classe embarquee de %lu octets\n", (unsigned long)HELLO_CLASS_LEN);

    r = classfile_parse(HELLO_CLASS, HELLO_CLASS_LEN, &cf, &mem);
    if (r != 0) {
        printf("launcher: echec du parsing (code %d)\n", r);
        return 1;
    }

    r = interp_run_main(&cf, mem.attrs, HELLO_CLASS, HELLO_CLASS_LEN, stdout);
    if (r != 0) {
        printf("launcher: echec de l'execution (code %d)\n", r);
        return 1;
    }
    printf("launcher: fin normale\n");
    return 0;
}
