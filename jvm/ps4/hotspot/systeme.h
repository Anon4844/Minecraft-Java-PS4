/* Couche système de HotSpot pour la PS4 (systeme.c). */
#ifndef PS4_SYSTEME_H
#define PS4_SYSTEME_H
#include <stddef.h>
#define PS4_LIBJVM "/app0/jre/lib/amd64/server/libjvm.so"

#define PS4_TMP "/data/mcps4"
#ifdef __cplusplus
extern "C" {
#endif
/* Mémoire en deux temps : réserver des adresses, puis y placer de la mémoire
 * physique (« directe », ou « flexible » si elle doit être exécutable). */
void *ps4_reserve(void *addr, size_t len, size_t align);
int ps4_commit(void *addr, size_t len, int exec);
int ps4_uncommit(void *addr, size_t len);
int ps4_release(void *addr, size_t len);
size_t ps4_libre(void);
/* Java 17 et 21 : le dossier jre17 ou jre21 de /data/mcps4 (essais) passe avant celui du paquet. */
const char *ps4_libjvm17(void);
/* Vérifie tout ce qui précède ; renvoie le nombre d'erreurs. */
int ps4_memoire_essai(void (*dire)(const char *ligne));
#ifdef __cplusplus
}
#endif
#endif
