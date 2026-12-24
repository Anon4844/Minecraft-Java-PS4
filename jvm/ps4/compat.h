/* Inclus avant chaque fichier (JamVM et bibliothèques natives du JDK).
 * Les en-têtes d'OpenOrbis viennent de musl : fichiers, erreurs et mmap y sont
 * adaptés au noyau de la PS4 (FreeBSD 9), mais pas les signaux ni les horloges. */
#ifndef PS4_COMPAT_H
#define PS4_COMPAT_H
#ifdef __cplusplus
#define EXTERNC extern "C"
#else
#define EXTERNC
#endif
#ifndef __ASSEMBLER__

/* Dans OpenOrbis, mode_t fait 4 octets au lieu de 2 : struct stat est alors
 * décalée (taille et dates fausses). À définir avant tout autre en-tête. */
typedef unsigned short mode_t;
#define __DEFINED_mode_t
#include <stddef.h>
#include <sys/stat.h>
_Static_assert(offsetof(struct stat, st_size) == 72 && sizeof(struct stat) == 120,
               "struct stat differente de celle du noyau");

#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>

#undef SIGBUS
#undef SIGSYS
#undef SIGURG
#undef SIGSTOP
#undef SIGTSTP
#undef SIGCONT
#undef SIGCHLD
#undef SIGUSR1
#undef SIGUSR2
#define SIGBUS   10
#define SIGSYS   12
#define SIGURG   16
#define SIGSTOP  17
#define SIGTSTP  18
#define SIGCONT  19
#define SIGCHLD  20
#define SIGUSR1  30
#define SIGUSR2  31

#undef SA_ONSTACK
#undef SA_RESTART
#undef SA_RESETHAND
#undef SA_NODEFER
#undef SA_SIGINFO
#define SA_ONSTACK   0x01
#define SA_RESTART   0x02
#define SA_RESETHAND 0x04
#define SA_NODEFER   0x10
#define SA_SIGINFO   0x40

#undef SIG_BLOCK
#undef SIG_UNBLOCK
#undef SIG_SETMASK
#define SIG_BLOCK   1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3

#undef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 4

#undef SOCK_NONBLOCK
#undef SOCK_CLOEXEC

#ifndef FIONREAD
#define FIONREAD 0x4004667f
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* Pas de chargement dynamique : tout est lié dans l'exécutable et les symboles
 * JNI sont cherchés dans une table (voir os_ps4.c). */
void *ps4_dlopen(const char *name, int mode);
void *ps4_dlsym(void *handle, const char *name);
int ps4_dlclose(void *handle);
char *ps4_dlerror(void);
#ifdef __cplusplus
}
#endif
#include <dlfcn.h>
#define dlopen  ps4_dlopen
#define dlsym   ps4_dlsym
#define dlclose ps4_dlclose
#define dlerror ps4_dlerror

/* La console n'a pas de dossier courant exploitable. */
#include <unistd.h>
EXTERNC char *ps4_getcwd(char *buf, size_t size);
#define getcwd ps4_getcwd

#include <stdlib.h>
EXTERNC char *ps4_realpath(const char *path, char *out);
#define realpath ps4_realpath

/* Voir os_ps4.c. sem_t (musl) est assez grand pour contenir un pointeur. */
#include <semaphore.h>
EXTERNC int ps4_sem_init(void **sem, int shared, unsigned value);
EXTERNC int ps4_sem_post(void **sem);
EXTERNC int ps4_sem_wait(void **sem);
#define sem_init(s, p, v) ps4_sem_init((void **)(s), p, v)
#define sem_post(s) ps4_sem_post((void **)(s))
#define sem_wait(s) ps4_sem_wait((void **)(s))

/* Sert à copier les registres sur la pile pour le ramasse-miettes : la version
 * de libkernel est simulée par ShadPS4, celle de musl est complète. */
#include <setjmp.h>
#undef sigsetjmp
#define sigsetjmp(env, save) setjmp(env)

#endif
#endif
