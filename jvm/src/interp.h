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

/* Il n'y a pas de ramasse-miettes : les limites suivantes portent sur le
 * total créé pendant toute l'exécution, pas sur les objets encore vivants.
 * Tout dépassement arrête le programme avec un message explicite. */
#define INTERP_SB_MAX      256  /* StringBuilder */
#define INTERP_SB_CAP      256  /* octets par StringBuilder */
#define INTERP_ARENA_CAP 65536  /* octets pour les String créées */
#define INTERP_FIELD_MAX   128  /* champs déclarés par la classe */
#define INTERP_OBJ_MAX    1024  /* instances de la classe utilisateur */
#define INTERP_OBJ_CELLS  4096  /* total des champs de toutes les instances */
#define INTERP_ARR_MAX     256  /* tableaux int */
#define INTERP_ARR_CELLS 65536  /* total des éléments de tous les tableaux */
#define INTERP_EXC_MAX      64  /* exceptions */

/* Exécute `public static void main(String[])` de la classe `cf`.
 * `data`/`len` : le buffer même qui a été passé à classfile_parse (il est
 * relu car le parseur ne garde pas les index des Fieldref, Methodref et
 * NameAndType). `attrs` : le tableau d'attributs fourni au parseur.
 * La sortie de System.out est écrite dans `out`.
 * Le bloc `static {}` de la classe est exécuté avant main.
 * Retourne 0 si OK ; -1 en cas d'erreur ou d'exception Java non attrapée
 * (message sur stderr).
 * Non réentrant (état statique). */
int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out);

#endif
