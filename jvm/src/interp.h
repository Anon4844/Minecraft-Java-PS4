/* Interpréteur de bytecode Java minimal (JVMS chapitre 6).
 * Portable C99, libc standard uniquement, aucune allocation dynamique. */
#ifndef INTERP_H
#define INTERP_H

#include <stdio.h>
#include "classfile.h"

#define INTERP_CP_MAX     1024  /* entrées de constant pool */
#define INTERP_STACK_MAX    64  /* profondeur de pile d'opérandes par frame */
#define INTERP_LOCALS_MAX   64  /* variables locales par frame */
#define INTERP_DEPTH_MAX    64  /* profondeur d'appels */
#define INTERP_SB_MAX       16  /* StringBuilder créés par exécution */
#define INTERP_SB_CAP      256  /* octets par StringBuilder */
#define INTERP_ARENA_CAP  4096  /* octets pour les String issues de toString() */

/* Exécute `public static void main(String[])` de la classe `cf`.
 * `data`/`len` : le buffer même qui a été passé à classfile_parse (il est
 * relu car le parseur ne garde pas les index des Fieldref, Methodref et
 * NameAndType). `attrs` : le tableau d'attributs fourni au parseur.
 * La sortie de System.out est écrite dans `out`.
 * Retourne 0 si OK ; -1 en cas d'erreur (message sur stderr).
 * Non réentrant (état statique). */
int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out);

#endif
