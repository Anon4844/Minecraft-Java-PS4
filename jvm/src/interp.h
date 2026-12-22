/* Interpréteur de bytecode Java minimal (JVMS chapitre 6).
 * Portable C99, libc standard uniquement, aucune allocation dynamique. */
#ifndef INTERP_H
#define INTERP_H

#include <stdio.h>
#include "classfile.h"

#define INTERP_CP_MAX     1024  /* taille conseillée de la constant pool que
                                 * l'appelant fournit pour la classe main */
#define INTERP_STACK_MAX    64  /* profondeur de pile d'opérandes par frame */
#define INTERP_LOCALS_MAX   64  /* variables locales par frame */
#define INTERP_DEPTH_MAX   128  /* profondeur d'appels (récursion C : environ
                                 * 1,5 Ko de pile native par niveau) */

/* Classes chargées. Les classes de tableau et les types primitifs nommés
 * (Class.getPrimitiveClass) occupent aussi une entrée. */
#define INTERP_CLASS_MAX       256
#define INTERP_CLASS_BYTES 1048576  /* total des fichiers .class chargés */
#define INTERP_CP_POOL       49152  /* total des entrées de constant pool */
#define INTERP_MEMBER_POOL    8192  /* total des champs et méthodes */
#define INTERP_ATTR_POOL     16384  /* total des attributs */
#define INTERP_IFACE_POOL     1024  /* total des interfaces directes */
#define INTERP_NAME_MAX        256  /* longueur d'un nom de classe, avec '\0' */
#define INTERP_NAME_BYTES     8192  /* noms des classes de tableau créés */

/* Il n'y a pas de ramasse-miettes : les limites suivantes portent sur le
 * total créé pendant toute l'exécution, pas sur les objets encore vivants.
 * Tout dépassement arrête le programme avec un message explicite. */
#define INTERP_SB_MAX      256  /* StringBuilder */
#define INTERP_SB_CAP      256  /* caractères UTF-16 par StringBuilder */
#define INTERP_OBJ_MAX   16384  /* objets et tableaux (une String en prend 2) */
#define INTERP_CELLS    131072  /* champs d'instance, champs statiques et
                                 * éléments des tableaux de références */
#define INTERP_BYTES   1048576  /* octets des tableaux de primitifs */
#define INTERP_INTERN_MAX 4096  /* littéraux String distincts */

/* Chargeur de classes : écrit le fichier .class de la classe `name` (forme
 * interne, par exemple "java/util/ArrayList") dans buf et sa taille dans *len.
 * Retourne 0 si OK, 1 si la classe n'existe pas, -1 en cas d'erreur. */
typedef int (*interp_loader)(void *ctx, const char *name,
                             uint8_t *buf, size_t cap, size_t *len);

/* Définit le chargeur utilisé par les appels suivants à interp_run_main.
 * Sans chargeur (NULL, valeur initiale), seules la classe main et des versions
 * réduites de java/lang/Object et java/lang/String existent : pas
 * d'exceptions ni d'autres classes du JDK. */
void interp_set_loader(interp_loader load, void *ctx);

/* Exécute `public static void main(String[])` de la classe `cf`.
 * `data`/`len` : le buffer même qui a été passé à classfile_parse (il est
 * relu car le parseur ne garde pas les interfaces). `attrs` : le tableau
 * d'attributs fourni au parseur.
 * La sortie de System.out est écrite dans `out`.
 * Le bloc `static {}` de la classe est exécuté avant main.
 * Retourne 0 si OK ; -1 en cas d'erreur ou d'exception Java non attrapée
 * (message sur stderr).
 * Non réentrant (état statique). */
int interp_run_main(const classfile *cf, const attribute *attrs,
                    const uint8_t *data, size_t len, FILE *out);

#endif
