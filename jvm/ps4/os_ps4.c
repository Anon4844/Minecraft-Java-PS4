/* Couche système de JamVM pour la PS4, et recherche des fonctions JNI liées
 * statiquement. */
#include "linux/linux.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>

#ifdef MOTEUR_HOTSPOT
#define TRUE 1
#define FALSE 0
#include <signal.h>
#else
#include "jam.h"
#endif
#include "jni_table.h"

#ifndef PS4_JAVA_HOME
#define PS4_JAVA_HOME "/app0/jre"
#endif

int pthread_attr_get_np(pthread_t thread, pthread_attr_t *attr);
int sceKernelRaiseException(pthread_t thread, int sig);
int sceKernelInstallExceptionHandler(int sig, void (*handler)(int, void *));
int sceKernelRemoveExceptionHandler(int sig);
int sceKernelUsleep(unsigned int us);

#ifndef MOTEUR_HOTSPOT
void *nativeStackBase() {
    pthread_attr_t attr;
    size_t size = 0;
    void *addr = NULL;

    pthread_attr_init(&attr);
    pthread_attr_get_np(pthread_self(), &attr);
    pthread_attr_getstack(&attr, &addr, &size);
    pthread_attr_destroy(&attr);

    return (char *)addr + size;
}

int nativeAvailableProcessors() {
    return 6;   /* un jeu dispose de 6 des 8 coeurs */
}

long long nativePhysicalMemory() {
    return 0;   /* inconnu : JamVM prend ses valeurs par défaut */
}

char *nativeJVMPath() {
    static const char path[] = PS4_JAVA_HOME "/lib/amd64/server/libjvm.so";
    return strcpy(sysMalloc(sizeof(path)), path);
}

#endif
/* Suspension d'un thread Java, pour le ramasse-miettes. Deux mécanismes :
 * les exceptions de libkernel (celui des jeux), ou un signal ordinaire.
 * ShadPS4 simule le premier sans rien faire et sans erreur : on l'essaie donc
 * sur soi-même au démarrage. */
static volatile int probed;
static int use_signal;
static int retries;

static void probeException(int sig, void *context) { probed = 1; }
static void probeSignal(int sig) { probed = 1; }

static int waitProbe() {
    int i;
    for(i = 0; i < 100 && !probed; i++)
        sceKernelUsleep(100);
    return probed;
}

static void deferrableSuspend(int sig, void *info, void *context);
static void exceptionSuspend(int sig, void *context);

static int installSuspend(void) {
    struct sigaction act;

    probed = 0;
    if(sceKernelInstallExceptionHandler(SIGUSR1, probeException) == 0
            && sceKernelRaiseException(pthread_self(), SIGUSR1) == 0
            && waitProbe()) {
        sceKernelRemoveExceptionHandler(SIGUSR1);
        printf("jvm: suspension par exception\n");
        return sceKernelInstallExceptionHandler(SIGUSR1, exceptionSuspend);
    }
    sceKernelRemoveExceptionHandler(SIGUSR1);

    use_signal = TRUE;
    memset(&act, 0, sizeof(act));
    act.sa_handler = probeSignal;
    act.sa_flags = SA_RESTART;
    if(sigaction(SIGUSR1, &act, NULL) != 0
            || pthread_kill(pthread_self(), SIGUSR1) != 0 || !waitProbe()) {
        printf("jvm: aucun mecanisme de suspension ne fonctionne\n");
        return -1;
    }
    act.sa_handler = (void (*)(int))deferrableSuspend;
    act.sa_flags = SA_RESTART | SA_SIGINFO;
    printf("jvm: suspension par signal\n");
    return sigaction(SIGUSR1, &act, NULL);
}

int ps4RaiseSuspend(pthread_t thread) {
    retries = 0;
    int err;
    if(use_signal)
        return pthread_kill(thread, SIGUSR1);
    err = sceKernelRaiseException(thread, SIGUSR1);
    return err == (int)0x80020003 ? ESRCH : err;
}

/* ---- Fonctions JNI liées statiquement ---- */

static int compareName(const void *key, const void *entry) {
    return strcmp((const char *)key, ((const JniEntry *)entry)->name);
}

void *ps4_dlsym(void *handle, const char *name) {
    if(soEst(handle)) return soSymbole(handle, name);
    if(linuxDessin && (strcmp(name, "JNI_OnLoad_awt") == 0 || strncmp(name, "Java_java_awt_", 14) == 0 || strncmp(name, "Java_sun_awt_", 13) == 0
        || strncmp(name, "Java_sun_java2d_", 16) == 0 || strncmp(name, "Java_sun_font_", 14) == 0)) return NULL;       /* la vraie libawt répond */
    const JniEntry *e = bsearch(name, jni_table, jni_table_count,
                                sizeof(JniEntry), compareName);
    /* LWJGL 2 et 3 ont des classes de même nom : dès que le cœur du 3 est cherché, ses liens passent devant */
    static int trois, deux;
    if(strncmp(name, "Java_org_lwjgl_", 15) == 0) {
        /* sauf si le jeu est en LWJGL 2 : un mod peut apporter son LWJGL 3 à côté (OneConfig, pour NanoVG) */
        if(strncmp(name + 15, "DefaultSysImplementation_", 25) == 0) deux = 1;
        if(!deux && strncmp(name + 15, "system_", 7) == 0) trois = 1;
        else if(trois && strncmp(name + 15, "opengl_", 7) == 0) {
            char l3[600];
            snprintf(l3, sizeof(l3), "L3_%s", name);
            e = bsearch(l3, jni_table, jni_table_count, sizeof(JniEntry), compareName);
        }
    }
    return e == NULL ? NULL : e->func;
}

/* NULL désigne le programme lui-même ; libjava est ouverte par son chemin au
 * démarrage. Les autres bibliothèques passent par JNI_OnLoad_<nom>. */
void *ps4_dlopen(const char *name, int mode) {
    if(name == NULL || strstr(name, "/libjava.so") != NULL || strstr(name, "/libzip.so") != NULL
        || strstr(name, "/libjimage.so") != NULL || strstr(name, "/libverify.so") != NULL)
        return (void *)jni_table;
    if(strstr(name, ".so") != NULL) return soOuvrir(name);       /* celle d'un mod, faite pour Linux */
    return NULL;
}

int ps4_dlclose(void *handle) { return 0; }
char *ps4_dlerror(void) { return soErreur()[0] ? (char *)soErreur() : "bibliotheque non liee dans l'executable"; }

#ifndef MOTEUR_HOTSPOT
char *nativeLibError() { return ps4_dlerror(); }
char *nativeLibPath() { return PS4_JAVA_HOME "/lib/amd64"; }
void *nativeLibOpen(char *path) { return ps4_dlopen(path, 0); }
void nativeLibClose(void *handle) { }
void *nativeLibSym(void *handle, char *symbol) { return ps4_dlsym(handle, symbol); }

char *nativeLibMapName(char *name) {
    char *buff = sysMalloc(strlen(name) + sizeof("lib.so") + 1);
    sprintf(buff, "lib%s.so", name);
    return buff;
}

#endif

/* Dossier courant : la PS4 n'en a pas. C'est celui de l'option -Duser.dir (main.c),
 * ajouté devant les chemins relatifs. */
char ps4_dossier[512] = "/app0";
/* La PS4 n'a pas de /proc. Les outils Java qui décrivent la machine (oshi, dont C2ME et d'autres mods se servent) refusent de démarrer sans lui :
 * on leur donne un petit dossier qui dit vrai sur l'essentiel, écrit avant de lancer Java. */
#define PROC "/data/mcps4/proc"
void procPoser(void) {
    static const char *const noms[] = { "stat", "cpuinfo", "meminfo", "uptime", "loadavg", "version" };
    char f[64];
    unsigned i, k;
    mkdir(PROC, 0777); mkdir(PROC "/sys", 0777);      /* /sys, vide : oshi exige seulement qu'il existe */
    for(i = 0; i < sizeof(noms) / sizeof(*noms); i++) {
        FILE *o;
        snprintf(f, sizeof(f), PROC "/%s", noms[i]);
        if((o = fopen(f, "w")) == NULL) return;
        if(i == 0) { fputs("cpu  1 0 1 100 0 0 0 0 0 0\n", o); for(k = 0; k < 6; k++) fprintf(o, "cpu%u 1 0 1 100 0 0 0 0 0 0\n", k); fprintf(o, "ctxt 1\nbtime %ld\nprocesses 1\nprocs_running 1\nprocs_blocked 0\n", (long)time(NULL)); }
        if(i == 1) for(k = 0; k < 6; k++) fprintf(o, "processor\t: %u\nvendor_id\t: AuthenticAMD\ncpu family\t: 22\nmodel\t\t: 48\nmodel name\t: AMD Jaguar (PlayStation 4)\nstepping\t: 1\ncpu MHz\t\t: 1600.000\n"
            "physical id\t: 0\nsiblings\t: 6\ncore id\t\t: %u\ncpu cores\t: 6\nflags\t\t: fpu sse sse2 ssse3 sse4_1 sse4_2 avx f16c bmi1 aes lm\n\n", k, k);
        if(i == 2) fputs("MemTotal:        5242880 kB\nMemFree:         2097152 kB\nMemAvailable:    2097152 kB\nSwapTotal:             0 kB\nSwapFree:              0 kB\nHugepagesize:       2048 kB\n", o);
        if(i == 3) fputs("60.00 60.00\n", o);
        if(i == 4) fputs("1.00 1.00 1.00 1/1 1\n", o);
        if(i == 5) fputs("Linux version 6.0 (PlayStation 4)\n", o);
        fclose(o);
    }
}
static const char *chemin(const char *p, char *buf) {
    if(p != NULL && strncmp(p, "/proc", 5) == 0 && (p[5] == '/' || p[5] == '\0') && strlen(p) < PATH_MAX - 32) { sprintf(buf, PROC "%s", p + 5); return buf; }
    if(p != NULL && strncmp(p, "/sys", 4) == 0 && (p[4] == '/' || p[4] == '\0') && strlen(p) < PATH_MAX - 32) { sprintf(buf, PROC "%s", p); return buf; }
    if(p == NULL || p[0] == '/' || p[0] == '\0' || strlen(p) + strlen(ps4_dossier) + 2 > PATH_MAX) return p;
    while(p[0] == '.' && p[1] == '/') for(p += 2; *p == '/'; p++) ;
    sprintf(buf, "%s%s%s", ps4_dossier, *p != '\0' ? "/" : "", p);
    return buf;
}
#define CHEMIN(nom, params, args) \
    int __real_##nom params; \
    int __wrap_##nom params { char b[PATH_MAX]; p = chemin(p, b); return __real_##nom args; }
CHEMIN(mkdir, (const char *p, mode_t m), (p, m))
CHEMIN(rmdir, (const char *p), (p))
CHEMIN(unlink, (const char *p), (p))
CHEMIN(chmod, (const char *p, mode_t m), (p, m))
CHEMIN(truncate, (const char *p, off_t n), (p, n))
/* Dates et propriétaire d'un fichier : absents de la libc de la console (ENOSYS), alors que Files.copy(…, COPY_ATTRIBUTES) les exige ; les mods
 * qui posent des réglages par défaut échouaient. Une date refusée par le système n'est pas une raison d'échouer. */
/* facultatives : un paquet plus ancien ne les a pas, et la mise à jour du launcher y serait refusée au chargement */
extern __typeof__(pthread_attr_getstacksize) pthread_attr_getstacksize __attribute__((weak));
__attribute__((weak)) int sceKernelUtimes(const char *p, const struct timeval *tv);
__attribute__((weak)) int sceKernelFutimes(int fd, const struct timeval *tv);
int utimensat(int fd, const char *p, const struct timespec ts[2], int options) {
    struct timeval tv[2];
    struct timespec t;
    char b[PATH_MAX];
    int i;
    (void)options;
    clock_gettime(CLOCK_REALTIME, &t);
    for(i = 0; i < 2; i++) {        /* NULL ou UTIME_NOW : maintenant ; UTIME_OMIT : de même, la PS4 ne sait pas en garder une */
        const struct timespec *s = ts == NULL || ts[i].tv_nsec >= 1000000000 ? &t : &ts[i];
        tv[i].tv_sec = s->tv_sec; tv[i].tv_usec = s->tv_nsec / 1000;
    }
    if(p != NULL) { if(access(p, F_OK) != 0) return -1; if(sceKernelUtimes) sceKernelUtimes(chemin(p, b), tv); }
    else if(sceKernelFutimes) sceKernelFutimes(fd, tv);
    return 0;
}
int fchown(int fd, uid_t u, gid_t g) { (void)fd; (void)u; (void)g; return 0; }
int lchown(const char *p, uid_t u, gid_t g) { (void)p; (void)u; (void)g; return 0; }
int __real_rename(const char *a, const char *b);
int __wrap_rename(const char *a, const char *b) {
    char x[PATH_MAX], y[PATH_MAX];
    return __real_rename(chemin(a, x), chemin(b, y));
}

char *ps4_getcwd(char *buf, size_t size) {
    if(size < strlen(ps4_dossier) + 1) {
        errno = ERANGE;
        return NULL;
    }
    return strcpy(buf, ps4_dossier);
}

/* realpath de musl passe par /proc, absent ici. Les liens symboliques n'existent
 * pas dans une application PS4 : une simplification du texte suffit. */
char *ps4_realpath(const char *path, char *out) {
    struct stat st;
    char tmp[1024];
    size_t n = 0;

    if(path == NULL || path[0] == '\0' || strlen(path) >= sizeof(tmp) - 8) {
        errno = path == NULL ? EINVAL : ENOENT;
        return NULL;
    }
    if(stat(path, &st) != 0)
        return NULL;
    if(path[0] != '/') {
        n = strlen(strcpy(tmp, ps4_dossier));
    }
    while(*path != '\0') {
        size_t len;
        while(*path == '/') path++;
        len = strcspn(path, "/");
        if(len == 0) break;
        if(len == 2 && path[0] == '.' && path[1] == '.') {
            while(n > 0 && tmp[--n] != '/') ;
        } else if(!(len == 1 && path[0] == '.')) {
            tmp[n++] = '/';
            memcpy(tmp + n, path, len);
            n += len;
        }
        path += len;
    }
    if(n == 0) tmp[n++] = '/';
    tmp[n] = '\0';
    if(out == NULL && (out = malloc(n + 1)) == NULL)
        return NULL;
    return strcpy(out, tmp);
}

/* Sémaphores : ceux de musl utilisent un appel que ShadPS4 ne fait que simuler.
 * Mêmes opérations avec un mutex et une condition de libkernel. */
typedef struct { pthread_mutex_t lock; pthread_cond_t cond; int value; } Sem;

int ps4_sem_init(void **sem, int shared, unsigned value) {
    Sem *s = calloc(1, sizeof(Sem));
    if(s == NULL) { errno = ENOMEM; return -1; }
    pthread_mutex_init(&s->lock, NULL);
    pthread_cond_init(&s->cond, NULL);
    s->value = value;
    *sem = s;
    return 0;
}

int ps4_sem_post(void **sem) {
    Sem *s = *sem;
    pthread_mutex_lock(&s->lock);
    s->value++;
    pthread_cond_signal(&s->cond);
    pthread_mutex_unlock(&s->lock);
    return 0;
}

int ps4_sem_wait(void **sem) {
    Sem *s = *sem;
    pthread_mutex_lock(&s->lock);
    while(s->value == 0)
        pthread_cond_wait(&s->cond, &s->lock);
    s->value--;
    pthread_mutex_unlock(&s->lock);
    return 0;
}

/* Appels courts pendant lesquels un thread ne doit pas être suspendu : ShadPS4 y
 * tient ses propres verrous, dont le ramasse-miettes a besoin aussi (blocage
 * observé sur mmap). La suspension demandée est faite à la sortie de l'appel.
 * L'éditeur de liens dirige ces appels ici (--wrap, voir build_ps4.sh). */
#include <stdarg.h>
#include <sys/mman.h>
#include <fcntl.h>

static __thread volatile int short_call, suspend_pending;
static void (*suspend_handler)(int, void *);

extern char __text_start[];

/* Signal reçu en plein code de ShadPS4 (journal, fichiers...) : un verrou de
 * l'émulateur est peut-être pris, donc on refuse et le demandeur recommence.
 * Après une vingtaine de refus (environ 10 ms), l'appel est bloquant, pas en
 * train de tenir un verrou : on accepte. Sur console, le noyau ne livre un
 * signal qu'à la sortie de l'appel : la question ne se pose pas. */
static __thread int refusals;
static volatile unsigned long refused_pc;     /* pour le diagnostic */


static int inEmulator(void *ucontext) {
    unsigned long pc;
    if(!use_signal || ucontext == NULL)
        return FALSE;
    pc = *(unsigned long *)((char *)ucontext + 64 + 160);       /* mc_rip */
    refused_pc = pc;
    return pc < (unsigned long)__text_start || pc > (unsigned long)__text_start + 0x4000000;
}

static void deferrableSuspend(int sig, void *info, void *context) {
    if(short_call)
        suspend_pending = 1;
    else if(inEmulator(context) && ++refusals < 20)
        return;
    else {
        refusals = 0;
        suspend_handler(sig, context);
    }
}

static void exceptionSuspend(int sig, void *context) {
    deferrableSuspend(sig, NULL, NULL);
}

void ps4RetrySuspend(pthread_t thread) {
    if(use_signal) {
        /* remis à zéro à chaque demande ; environ 2 s sans succès */
        if(++retries == 4000)
            printf("jvm: le thread %p ne se suspend pas (derniere position 0x%lx)\n", (void *)thread, refused_pc);
        sceKernelUsleep(300);
        pthread_kill(thread, SIGUSR1);
    }
}

#define ENTER() short_call++
#define LEAVE() do {                                    \
    if(--short_call == 0 && suspend_pending) {          \
        int saved = errno;                              \
        suspend_pending = 0;                            \
        suspend_handler(SIGUSR1, NULL);                 \
        errno = saved;                                  \
    }                                                   \
} while(0)

#define SHORT_CALL(type, name, params, args)            \
    type __real_##name params;                          \
    type __wrap_##name params {                         \
        type ret;                                       \
        ENTER();                                        \
        ret = __real_##name args;                       \
        LEAVE();                                        \
        return ret;                                     \
    }

/* Mémoire. Un jeu n'a que 448 Mo de mémoire « flexible » (celle de mmap), mais plus de
 * 4 Go de mémoire « directe ». Les gros blocs, dont le tas Java, vont dans la seconde. */
#define GROS (256 * 1024)
#define PAGE_PS4 0x4000UL
int sceKernelAllocateDirectMemory(off_t from, off_t to, size_t len, size_t align, int type, off_t *out);
int sceKernelMapDirectMemory(void **addr, size_t len, int prot, int flags, off_t off, size_t align);
int sceKernelReleaseDirectMemory(off_t off, size_t len);
size_t sceKernelGetDirectMemorySize(void);

static struct { char *addr; size_t len; off_t off; } blocs[16384];
static int nblocs;
static size_t blocs_octets;
size_t memoireNative(int *n) { *n = nblocs; return blocs_octets; }      /* pour l'atelier */
static pthread_mutex_t blocs_lock = PTHREAD_MUTEX_INITIALIZER;

void *__real_mmap(void *a, size_t l, int p, int f, int fd, off_t o);
int __real_munmap(void *a, size_t l);

/* Combien de fois, et combien de temps, on prend et rend de gros blocs : trop, et les fils qui dessinent le monde y passent leur temps. */
static volatile long gros_fois, gros_us;
void memoireTemps(long *fois, long *us) { *fois = gros_fois; *us = gros_us; }
uint64_t sceKernelGetProcessTime(void);
#define GROS_DEBUT() uint64_t gros_t = sceKernelGetProcessTime()
#define GROS_FIN() (__sync_fetch_and_add(&gros_us, (long)(sceKernelGetProcessTime() - gros_t)), __sync_fetch_and_add(&gros_fois, 1))
static void *mapDirect(size_t len) {
    void *addr = NULL;
    off_t off = 0;
    pthread_mutex_lock(&blocs_lock);
    if(nblocs < 16384 && sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), len, PAGE_PS4, 0, &off) == 0) {
        if(sceKernelMapDirectMemory(&addr, len, PROT_READ | PROT_WRITE, 0, off, PAGE_PS4) == 0) {
            blocs[nblocs].addr = addr; blocs[nblocs].len = len; blocs[nblocs++].off = off; blocs_octets += len;
        } else {
            sceKernelReleaseDirectMemory(off, len);
            addr = NULL;
        }
    }
    pthread_mutex_unlock(&blocs_lock);
    return addr;
}

/* L'agrandissement du tas de la libc (musl), à la place du sien : il double tous les deux agrandissements, sans limite. Sur Linux ce n'est que
 * de l'espace d'adresses ; ici tout est pris aussitôt, et un gros modpack y perdait 1 Go d'un seul coup (Cobblemon NeoForge, Zombie
 * Invade). Des paliers de 1 puis 4 Mo suffisent. Appelée sous le verrou de malloc. */
void *__mmap(void *a, size_t l, int p, int f, int fd, off_t o);
void *__expand_heap(size_t *pn) {
    static int fois;
    size_t n = *pn, min = fois < 8 ? 1UL << 20 : 4UL << 20;
    void *a;
    if(n > (size_t)PTRDIFF_MAX - PAGE_PS4) { errno = ENOMEM; return NULL; }
    n = (n + PAGE_PS4 - 1) & -PAGE_PS4;
    if(n < min) n = min;
    if((a = __mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0)) == MAP_FAILED) {
        if(n == min && *pn < min) {         /* presque plus rien : juste ce qu'il faut */
            n = (*pn + PAGE_PS4 - 1) & -PAGE_PS4;
            a = __mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        }
        if(a == MAP_FAILED) return NULL;
    }
    fois++; *pn = n;
    return a;
}

int jarPrendre(int fd), jarEst(int fd);
void jarRendre(int fd);
void *__wrap_mmap(void *a, size_t l, int p, int f, int fd, off_t o) {
    void *ret = NULL;
    size_t len = (l + PAGE_PS4 - 1) & -PAGE_PS4;
    ENTER();
    if(l >= GROS && p == (PROT_READ | PROT_WRITE) && (f & MAP_ANON) && !(f & MAP_FIXED)) ret = mapDirect(len);
    LEAVE();
    if(ret != NULL) return memset(ret, 0, len);     /* mmap promet des zéros, pas cette mémoire */
    if(!(f & MAP_ANON) && jarEst(fd)) {
        int r = jarPrendre(fd);
        if(r < 0) return MAP_FAILED;
        ENTER(); ret = __real_mmap(a, l, p, f, r, o); LEAVE();
        jarRendre(fd);
        return ret;
    }
    ENTER();
    ret = __real_mmap(a, l, p, f, fd, o);
    LEAVE();
    return ret;
}

int __wrap_munmap(void *a, size_t l) {
    int ret, i;
    GROS_DEBUT();
    size_t len = (l + PAGE_PS4 - 1) & -PAGE_PS4;
    ENTER();
    pthread_mutex_lock(&blocs_lock);
    for(i = 0; i < nblocs && blocs[i].addr != a; i++) ;
    ret = __real_munmap(a, l);
    /* libération partielle : la mémoire physique reste prise, sans autre conséquence */
    if(ret == 0 && i < nblocs && blocs[i].len == len) {
        sceKernelReleaseDirectMemory(blocs[i].off, len);
        blocs_octets -= len;
        blocs[i] = blocs[--nblocs];
        GROS_FIN();
    }
    pthread_mutex_unlock(&blocs_lock);
    LEAVE();
    return ret;
}
/* La réserve de malloc : musl la prend par ses propres noms, donc toujours en mémoire flexible, où tiennent aussi le code compilé et les
 * piles. Un gros modpack la vidait (« malloc failed », Java s'arrête). Les gros morceaux vont dans la mémoire directe, les autres aussi quand
 * la flexible est épuisée. Les drapeaux sont ceux du noyau (FreeBSD) : 0x1000 anonyme, 0x10 adresse imposée. */
void *__real___mmap(void *a, size_t l, int p, int f, int fd, off_t o);
int __real___munmap(void *a, size_t l);
void *__wrap___mmap(void *a, size_t l, int p, int f, int fd, off_t o) {
    size_t len = (l + PAGE_PS4 - 1) & -PAGE_PS4;
    int libre = a == NULL && p == (PROT_READ | PROT_WRITE) && (f & 0x1000) && !(f & 0x10);
    void *r = NULL;
    if(libre && l >= GROS) { GROS_DEBUT(); if((r = mapDirect(len)) != NULL) memset(r, 0, len); GROS_FIN(); if(r != NULL) return r; }
    r = __real___mmap(a, l, p, f, fd, o);
    if(r == MAP_FAILED && libre && l < GROS && (r = mapDirect(len)) != NULL) return memset(r, 0, len);
    return r ? r : MAP_FAILED;
}
int __wrap___munmap(void *a, size_t l) { return __wrap_munmap(a, l); }
/* absent du système de la PS4, qui n'a pas de liens symboliques à la portée d'un jeu */
int __wrap_stat(const char *p, struct stat *s);
int __wrap_lstat(const char *p, struct stat *s) { return __wrap_stat(p, s); }
int __real_stat(const char *p, struct stat *s);
/* Le noyau rend 0 aux applications pour st_ino et st_dev : Java prenait alors deux fichiers pour un seul (Files.copy,
 * ou deux jars de même date). Un numéro tiré du chemin les distingue ; un même fichier vu par deux chemins paraît double. */
static void identite(const char *p, struct stat *s) {
    uint64_t h = 0xcbf29ce484222325u;
    if(s->st_ino != 0) return;
    for(; *p; p++) h = (h ^ (unsigned char)*p) * 0x100000001b3u;
    s->st_ino = (uint32_t)h | 1; s->st_dev = (uint32_t)(h >> 33) + 1;
}
int __wrap_stat(const char *p, struct stat *s) {
    char b[PATH_MAX];
    int ret;
    p = chemin(p, b);
    ENTER();
    ret = __real_stat(p, s);
    LEAVE();
    if(ret == 0) identite(p, s);
    return ret;
}
static char noms[256][96];
#include "fichiers.h"
int __real_close(int fd);
void netFerme(int fd);
int __wrap_close(int fd) {
    int ret = jarFermer(fd);
    if(ret != 0) { if(ret < 0) errno = EBADF; return ret < 0 ? -1 : 0; }
    netFerme(fd);
    if(fd >= 0 && fd < 256) noms[fd][0] = 0;
    ENTER();
    ret = __real_close(fd);
    LEAVE();
    return ret;
}
/* Les piles se prennent dans la mémoire flexible, petite. Quand elle manque (Connector ouvre des dizaines de groupes de fils d'un coup),
 * le fil part avec une pile réduite plutôt que pas du tout : Java lit la taille réelle de sa pile, il s'y adapte. */
int sceKernelAvailableFlexibleMemorySize(size_t *out);
int __real_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg);
/* Registre des fils ouverts : la PS4 n'en accepte qu'une centaine par programme, il faut savoir qui les tient. */
#define MAX_FILS 256
static struct { volatile int pris; char nom[32]; pthread_t t; void *fond; } registre[MAX_FILS];
static __thread int mon_fil;     /* sa place + 1. Pas de pthread_setspecific : il plante sur la vraie console au départ d'un fil (CE-34878-0) */
struct depart { void *(*f)(void *); void *arg; };
static void *filPartir(void *v) {
    struct depart d = *(struct depart *)v;
    int i;
    void *r;
    free(v);
    for(i = 0; i < MAX_FILS; i++) if(__sync_bool_compare_and_swap(&registre[i].pris, 0, 1)) {
        snprintf(registre[i].nom, sizeof(registre[i].nom), "@%p", (void *)d.f); registre[i].t = pthread_self(); registre[i].fond = (void *)&d; mon_fil = i + 1; break;
    }
    r = d.f(d.arg);
    soFilFini();
    if(mon_fil) registre[mon_fil - 1].pris = 0;
    return r;
}
/* Debug seulement (option --wrap de build_ps4.sh) : Mesa crée ses fils directement ; inscrits aussi, pour leur pile native. Inutilisé dans la version publiée. */
#ifdef NATIF
int __real_scePthreadCreate(pthread_t *t, const void *a, void *(*f)(void *), void *arg, const char *nom);
static void *filMesa(void *v) {
    struct depart d = *(struct depart *)v; int i; void *r;
    free(v);
    for(i = 0; i < MAX_FILS; i++) if(__sync_bool_compare_and_swap(&registre[i].pris, 0, 1)) {
        snprintf(registre[i].nom, sizeof(registre[i].nom), "@%p", (void *)d.f); registre[i].t = pthread_self(); registre[i].fond = (void *)&d; mon_fil = i + 1; break;
    }
    r = d.f(d.arg);
    if(mon_fil) registre[mon_fil - 1].pris = 0;
    return r;
}
int __wrap_scePthreadCreate(pthread_t *t, const void *a, void *(*f)(void *), void *arg, const char *nom) {
    struct depart *d;
    int r;
    if(f == filPartir || (d = malloc(sizeof(*d))) == NULL) return __real_scePthreadCreate(t, a, f, arg, nom);
    d->f = f; d->arg = arg;
    if((r = __real_scePthreadCreate(t, a, filMesa, d, nom)) != 0) free(d);
    return r;
}
#endif
void __real_pthread_set_name_np(pthread_t t, const char *nom);
void __wrap_pthread_set_name_np(pthread_t t, const char *nom) {
    int i = mon_fil;
    if(i && nom && pthread_equal(t, pthread_self())) snprintf(registre[i - 1].nom, sizeof(registre[0].nom), "%s", nom);
    __real_pthread_set_name_np(t, nom);
}
/* Combien de fils ouverts ; dire : une ligne par famille (les numéros de fin sont confondus). */
int filsOuverts(void (*dire)(const char *ligne)) {
    char vu[MAX_FILS][32], l[64]; int n[MAX_FILS], i, k, nv = 0, total = 0;
    for(i = 0; i < MAX_FILS; i++) if(registre[i].pris) {
        char b[32]; char *p;
        total++; memcpy(b, registre[i].nom, 32); b[31] = 0;
        if(b[0] != '@') for(p = b; *p; p++) if(*p >= '0' && *p <= '9') *p = '#';
        for(k = 0; k < nv && strcmp(vu[k], b) != 0; k++) ;
        if(k == nv) { strcpy(vu[nv], b); n[nv++] = 0; }
        n[k]++;
    }
    if(dire) for(k = 0; k < nv; k++) { snprintf(l, sizeof(l), "%3d %s", n[k], vu[k]); dire(l); }
    return total;
}
/* Le n-ième fil ouvert, pour la pile native de la version Debug. */
int filOuvert(int i, const char **nom, pthread_t *t, void **fond) {
    if(i < 0 || i >= MAX_FILS) return -1;
    if(!registre[i].pris || !registre[i].fond) return 0;
    *nom = registre[i].nom; *t = registre[i].t; *fond = registre[i].fond;
    return 1;
}
static void direFil(const char *l) { printf("fils: %s\n", l); }
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
    static int crees, reduits, attentes; static volatile int vaines;
    size_t avant = 0, taille, libre = 0;
    struct depart *d = malloc(sizeof(*d));
    int ret, n = __sync_add_and_fetch(&crees, 1);
    if(d == NULL) return EAGAIN;
    d->f = f; d->arg = arg; f = filPartir; arg = d;
    ENTER();
    ret = __real_pthread_create(t, a, f, arg);
    if(ret == EAGAIN && a != NULL && pthread_attr_getstacksize != NULL && pthread_attr_getstacksize(a, &avant) == 0) {
        for(taille = avant / 2; ret == EAGAIN && taille >= 256 * 1024; taille /= 2) {
            pthread_attr_setstacksize((pthread_attr_t *)a, taille);
            ret = __real_pthread_create(t, a, f, arg);
        }
        pthread_attr_setstacksize((pthread_attr_t *)a, avant);
        /* Le nombre de fils est lui aussi compté (refus au 87e avec Zombie Invade, dont un mod en ouvre et en ferme un à chaque tic) :
         * un fil bref rend bientôt sa place, on l'attend au plus deux secondes. Après trois attentes vaines de suite, on n'attend plus. */
        if(ret == EAGAIN && vaines < 3) {
            int k;
            for(k = 0; k < 200 && ret == EAGAIN; k++) { sceKernelUsleep(10000); ret = __real_pthread_create(t, a, f, arg); }
            if(ret == 0) vaines = 0; else __sync_add_and_fetch(&vaines, 1);
            if(__sync_add_and_fetch(&attentes, 1) <= 5) printf("fils: %d crees, place attendue %d ms, code %d\n", n, k * 10, ret);
        }
        if(__sync_add_and_fetch(&reduits, 1) <= 5 || ret != 0) {
            sceKernelAvailableFlexibleMemorySize(&libre);
            printf("fils: %d crees, pile de %zu Ko reduite a %zu Ko, reste %zu Ko flexibles, code %d\n", n, avant >> 10, taille * 2 >> 10, libre >> 10, ret);
        }
    }
    LEAVE();
    if(ret != 0) { static int dit; free(d); if(!__sync_lock_test_and_set(&dit, 1)) printf("fils: %d ouverts, un de plus est refuse\n", filsOuverts(direFil)); }
    return ret;
}

/* La libc lit les siens par ses propres appels, qui ignorent les numéros virtuels de fichiers_ps4.c. */
static __thread int par_fopen;
FILE *__real_fopen(const char *path, const char *mode);
FILE *__wrap_fopen(const char *path, const char *mode) {
    FILE *f;
    par_fopen++; f = __real_fopen(path, mode); par_fopen--;
    return f;
}
/* Au premier refus faute de place, on dit ce qui est ouvert. */
static char noms[256][96];
static void noter(int fd, const char *path) { size_t n = strlen(path); if(fd >= 0 && fd < 256) snprintf(noms[fd], sizeof(noms[fd]), "%s", n > 95 ? path + n - 95 : path); }
int __real_fstat(int fd, struct stat *s);
static void releve(const char *path) {
    static int fait;
    struct stat s;
    int i;
    if(__sync_lock_test_and_set(&fait, 1)) return;
    printf("fichiers: plus de place pour %s ; ouverts :\n", path);
    for(i = 0; i < 256; i++) if(__real_fstat(i, &s) == 0) printf("fichiers: %d %o %s\n", i, (unsigned)s.st_mode, noms[i]);
}
int __real_open(const char *path, int flags, ...);
int __wrap_open(const char *path, int flags, ...) {
    va_list ap;
    char b[PATH_MAX];
    int mode, ret;
    va_start(ap, flags);
    mode = (flags & O_CREAT) ? va_arg(ap, int) : 0;
    va_end(ap);
    path = chemin(path, b);
    do {
        ENTER();
        ret = __real_open(path, flags, mode);
        LEAVE();
    } while(ret < 0 && errno == EMFILE && jarPlace() == 0);
    if(ret >= 0) noter(ret, path); else if(errno == EMFILE) { releve(path); errno = EMFILE; }
    if(!par_fopen) ret = jarOuvrir(ret, path, flags);
    return ret;
}

int ps4InstallSuspendHandler(void (*handler)(int, void *)) {
    suspend_handler = handler;
    return installSuspend();
}

/* Place sur le disque : la libc lit la réponse du noyau (struct statfs de FreeBSD) comme celle de Linux, bien plus petite :
 * valeurs au hasard et pile écrasée. Avec Java 21, la copie d'un fichier cherchait alors un multiple commun sans fin. */
#include <sys/statvfs.h>
int _fstatfs(int fd, void *b);
int fstatvfs(int fd, struct statvfs *s) {
    struct { uint32_t version, type; uint64_t flags, bsize, iosize, blocks, bfree; int64_t bavail; uint64_t files; int64_t ffree; char reste[4096]; } b;
    int rc;
    memset(&b, 0, sizeof(b)); memset(s, 0, sizeof(*s));
    rc = _fstatfs(fd, &b);
    if(rc != 0 && (rc == -1 ? errno : rc) == EBADF) { errno = EBADF; return -1; }
    /* interdit aux applications (EPERM) : place inconnue, on annonce 8 Go libres pour que personne ne renonce à écrire.
     * L'émulateur, lui, répond sans rien remplir : même chose. */
    if(rc != 0 || b.blocks == 0) { memset(&b, 0, sizeof(b)); b.bsize = 16384; b.blocks = b.bfree = b.bavail = 1 << 19; }
    if(b.bsize == 0 || b.bsize > 1 << 24 || (b.bsize & (b.bsize - 1))) b.bsize = 16384;      /* l'émulateur ne remplit rien */
    s->f_bsize = s->f_frsize = b.bsize; s->f_blocks = b.blocks; s->f_bfree = b.bfree; s->f_bavail = b.bavail < 0 ? 0 : b.bavail;
    s->f_files = b.files; s->f_ffree = s->f_favail = b.ffree < 0 ? 0 : b.ffree; s->f_namemax = 255;
    return 0;
}
int statvfs(const char *path, struct statvfs *s) {
    int fd = __wrap_open(path, O_RDONLY), rc, e;
    if(fd < 0) return -1;
    rc = fstatvfs(fd, s); e = errno; __wrap_close(fd); errno = e;
    return rc;
}

/* realloc de la bibliothèque C de la console : rétrécir un gros bloc (pris par mmap) recopie l'ANCIENNE taille dans le nouveau, et écrase ce qui suit
 * (mremap n'existe pas ici, et la suite suppose qu'on agrandit). En tête du bloc : sa taille, bit 0 à zéro s'il vient de mmap. */
void *__real_realloc(void *p, size_t n);
void *__wrap_realloc(void *p, size_t n) {
    size_t c, utile; void *q;
    if(p == NULL || n == 0 || ((c = ((size_t *)p)[-1]) & 1) || n >= (utile = c - 16)) return __real_realloc(p, n);
    if(n > utile - utile / 4 || (q = malloc(n)) == NULL) return p;
    memcpy(q, p, n);
    free(p);
    return q;
}
