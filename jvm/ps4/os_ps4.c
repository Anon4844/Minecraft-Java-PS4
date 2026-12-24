/* Couche système de JamVM pour la PS4, et recherche des fonctions JNI liées
 * statiquement. */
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
    return NULL;
}

int ps4_dlclose(void *handle) { return 0; }
char *ps4_dlerror(void) { return "bibliotheque non liee dans l'executable"; }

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
static const char *chemin(const char *p, char *buf) {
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

static struct { char *addr; size_t len; off_t off; } blocs[4096];
static int nblocs;
static pthread_mutex_t blocs_lock = PTHREAD_MUTEX_INITIALIZER;

void *__real_mmap(void *a, size_t l, int p, int f, int fd, off_t o);
int __real_munmap(void *a, size_t l);

static void *mapDirect(size_t len) {
    void *addr = NULL;
    off_t off = 0;
    pthread_mutex_lock(&blocs_lock);
    if(nblocs < 4096 && sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), len, PAGE_PS4, 0, &off) == 0) {
        if(sceKernelMapDirectMemory(&addr, len, PROT_READ | PROT_WRITE, 0, off, PAGE_PS4) == 0) {
            blocs[nblocs].addr = addr; blocs[nblocs].len = len; blocs[nblocs++].off = off;
        } else {
            sceKernelReleaseDirectMemory(off, len);
            addr = NULL;
        }
    }
    pthread_mutex_unlock(&blocs_lock);
    return addr;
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
    size_t len = (l + PAGE_PS4 - 1) & -PAGE_PS4;
    ENTER();
    pthread_mutex_lock(&blocs_lock);
    for(i = 0; i < nblocs && blocs[i].addr != a; i++) ;
    ret = __real_munmap(a, l);
    /* libération partielle : la mémoire physique reste prise, sans autre conséquence */
    if(ret == 0 && i < nblocs && blocs[i].len == len) {
        sceKernelReleaseDirectMemory(blocs[i].off, len);
        blocs[i] = blocs[--nblocs];
    }
    pthread_mutex_unlock(&blocs_lock);
    LEAVE();
    return ret;
}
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
SHORT_CALL(int, pthread_create, (pthread_t *t, const pthread_attr_t *a,
                                 void *(*f)(void *), void *arg), (t, a, f, arg))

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
