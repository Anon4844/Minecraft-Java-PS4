/* Ce que HotSpot demande au système et que la PS4 fait autrement : mémoire
 * réservée puis engagée, sémaphores avec délai, réponses de sysctl, dladdr. */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "systeme.h"

#define PAGE 0x4000UL
#define FIXE 0x10
#define ARRONDI(l) (((l) + PAGE - 1) & -PAGE)
int sceKernelReserveVirtualRange(void **addr, size_t len, int flags, size_t align);
int sceKernelAllocateDirectMemory(off_t from, off_t to, size_t len, size_t align, int type, off_t *out);
int sceKernelMapDirectMemory(void **addr, size_t len, int prot, int flags, off_t off, size_t align);
int sceKernelReleaseDirectMemory(off_t off, size_t len);
int sceKernelAvailableDirectMemorySize(off_t from, off_t to, size_t align, off_t *off, size_t *len);
size_t sceKernelGetDirectMemorySize(void);
void *__real_mmap(void *a, size_t l, int p, int f, int fd, off_t o);
int __real_munmap(void *a, size_t l);

/* Morceaux de mémoire directe engagés, triés par adresse. */
#define MAX_MORCEAUX 16384
static struct morceau { char *a; size_t len; off_t off; } m[MAX_MORCEAUX];
static int nm;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

static int premier(const char *a) {       /* premier morceau finissant après a */
    int lo = 0, hi = nm;
    while(lo < hi) {
        int k = (lo + hi) / 2;
        if(m[k].a + m[k].len > a) hi = k; else lo = k + 1;
    }
    return lo;
}

static int inserer(char *a, size_t len, off_t off) {
    int i = premier(a);
    if(nm == MAX_MORCEAUX) return -1;
    memmove(&m[i + 1], &m[i], (nm - i) * sizeof(m[0]));
    m[i].a = a; m[i].len = len; m[i].off = off; nm++;
    return 0;
}

/* Rend la mémoire physique de [a, a+len), déjà détachée de ses adresses. */
static void rendre(char *a, size_t len) {
    int i = premier(a);
    while(i < nm && m[i].a < a + len) {
        struct morceau s = m[i];
        char *d = s.a > a ? s.a : a, *f = s.a + s.len < a + len ? s.a + s.len : a + len;
        memmove(&m[i], &m[i + 1], (nm - i - 1) * sizeof(m[0])); nm--;
        if(d > s.a) { inserer(s.a, d - s.a, s.off); i++; }
        if(f < s.a + s.len) inserer(f, s.a + s.len - f, s.off + (f - s.a));
        sceKernelReleaseDirectMemory(s.off + (d - s.a), f - d);
    }
}

/* Plages réservées : on y engage au moins GRAIN à la fois. Java demande sa mémoire des classes par 64 Ko, chaque morceau compte pour le
 * système, et il refuse tout (mémoire, piles) quand un gros modpack en a pris des milliers, même avec un gigaoctet libre. */
#define GRAIN 0x100000UL
#define MAX_PLAGES 512
static struct { char *a; size_t len; } plages[MAX_PLAGES];
static int np;

static void oublier(char *a, size_t len);
void *ps4_reserve(void *addr, size_t len, size_t align) {
    void *a = addr;
    if(sceKernelReserveVirtualRange(&a, ARRONDI(len), 0, align < PAGE ? PAGE : align) != 0) return NULL;
    pthread_mutex_lock(&verrou);
    /* Java réserve parfois 1 Go pour voir, le rend par un munmap que nous ne voyons pas, et la place resservait : l'ancienne plage, plus
     * grande, laissait l'arrondi au grain déborder chez le voisin et l'effacer (tables de noms de Java, plantages au hasard). */
    oublier(a, ARRONDI(len));
    if(np < MAX_PLAGES) { plages[np].a = a; plages[np++].len = ARRONDI(len); }
    pthread_mutex_unlock(&verrou);
    return a;
}
static int engage(const char *a, size_t len) {      /* verrou pris : [a, a+len) est-il entièrement engagé ? */
    const char *f = a + len;
    int i;
    for(i = premier(a); i < nm && m[i].a <= a; i++) { a = m[i].a + m[i].len; if(a >= f) return 1; }
    return 0;
}
/* Élargit une petite demande au grain, sans sortir de sa plage ni toucher un morceau déjà pris. */
static void elargir(char **a, size_t *len) {
    char *d = (char *)((size_t)*a & -GRAIN), *f = (char *)(((size_t)*a + *len + GRAIN - 1) & -GRAIN);
    int i;
    for(i = 0; i < np && !(*a >= plages[i].a && *a + *len <= plages[i].a + plages[i].len); i++) ;
    if(i == np) return;
    if(d < plages[i].a) d = plages[i].a;
    if(f > plages[i].a + plages[i].len) f = plages[i].a + plages[i].len;
    i = premier(*a);
    if(i < nm && m[i].a < f) f = m[i].a;
    if(i > 0 && m[i - 1].a + m[i - 1].len > d) d = m[i - 1].a + m[i - 1].len;
    *a = d; *len = f - d;
}
int ps4_morceaux(void) { return nm; }
/* Où est la mémoire de Java : le total engagé et, si dire, une ligne par plage d'au moins 8 Mo engagés. */
size_t ps4_octets(void (*dire)(const char *ligne)) {
    size_t total = 0; int i, k;
    pthread_mutex_lock(&verrou);
    for(i = 0; i < nm; i++) total += m[i].len;
    if(dire) for(k = 0; k < np; k++) {
        size_t t = 0; char l[96];
        for(i = premier(plages[k].a); i < nm && m[i].a < plages[k].a + plages[k].len; i++) t += m[i].len;
        if(t >= 8UL << 20) { snprintf(l, sizeof(l), "%p : %zu Mo engages sur %zu Mo", (void *)plages[k].a, t >> 20, plages[k].len >> 20); dire(l); }
    }
    pthread_mutex_unlock(&verrou);
    return total;
}

static int vider(char *a, size_t len) {   /* verrou pris */
    void *p = a;
    int rc = sceKernelReserveVirtualRange(&p, len, FIXE, 0);
    if(rc == 0) rendre(a, len);
    return rc;
}

int ps4_uncommit(void *addr, size_t len) {
    int rc;
    if(ARRONDI(len) < GRAIN) return 0;      /* trop petit pour couper un grain : gardé, remis à zéro s'il ressert */
    pthread_mutex_lock(&verrou);
    rc = vider(addr, ARRONDI(len));
    pthread_mutex_unlock(&verrou);
    return rc;
}

/* Les objets de Java (la seule réserve de plus de 1,1 Go) ne prennent pas les derniers mégaoctets. Java agrandit volontiers cette zone au
 * lieu de la nettoyer ; mais une classe de mod, une image ou une pile qui ne trouve plus 64 Ko arrête tout le jeu (Prominence II : 400 Mo
 * d'objets d'avance, 1 Mo libre). Refusé ici, il fait le ménage et continue. */
#ifndef GARDE_PETIT      /* tests/memoire les agrandit pour provoquer la pénurie */
#define GARDE_PETIT (96UL << 20)
#define GARDE_GRAND (320UL << 20)
#endif
static int trop_gourmand(const char *a, size_t len) {      /* verrou pris */
    size_t pris = 0, libre = 0; off_t o; int i, k; static int dit;
    for(k = 0; k < np && !(a >= plages[k].a && a + len <= plages[k].a + plages[k].len); k++) ;
    if(k == np || plages[k].len <= 1100UL << 20) return 0;
    for(i = premier(plages[k].a); i < nm && m[i].a < plages[k].a + plages[k].len; i++) pris += m[i].len;
    if(sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), PAGE, &o, &libre) != 0) return 0;
    if(libre >= len + (pris > 1UL << 30 ? GARDE_GRAND : GARDE_PETIT)) return 0;
    if(dit++ < 5) printf("memoire: %zu Mo de plus refuses aux objets de Java (%zu Mo pris, %zu Mo libres)\n", len >> 20, pris >> 20, libre >> 20);
    return 1;
}
int ps4_commit(void *addr, size_t len, int exec) {
    void *p;
    char *g = addr;
    size_t lg;
    off_t off = 0;
    int i, rc = 0;
    len = lg = ARRONDI(len);
    if(len == 0) return 0;
    pthread_mutex_lock(&verrou);
    if(!exec && engage(addr, len)) { pthread_mutex_unlock(&verrou); memset(addr, 0, len); return 0; }
    if(!exec && len >= GRAIN / 2 && trop_gourmand(addr, len)) { pthread_mutex_unlock(&verrou); errno = ENOMEM; return -1; }
    i = premier(addr);
    if(i < nm && m[i].a < (char *)addr + len) rc = vider(addr, len);       /* déjà engagé en partie */
    if(rc == 0 && exec) {
        if(__real_mmap(addr, len, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) != addr) rc = -1;
    } else if(rc == 0) {
        if(len < GRAIN) elargir(&g, &lg);
        p = g;
        rc = nm > MAX_MORCEAUX - 2 ? -1 : sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), lg, PAGE, 0, &off);
        if(rc == 0) {
            rc = sceKernelMapDirectMemory(&p, lg, PROT_READ | PROT_WRITE, FIXE, off, 0);
            if(rc != 0) sceKernelReleaseDirectMemory(off, lg);
            else inserer(g, lg, off);
        }
    }
    pthread_mutex_unlock(&verrou);
    if(rc != 0) {
        static int dit; size_t l = 0; off_t o;
        if(!dit++) { sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), PAGE, &o, &l); printf("memoire: refus de %zu Ko (code 0x%x), %d morceaux, plus grand bloc libre %zu Ko\n", len >> 10, rc, nm, l >> 10); }
        errno = ENOMEM; return -1;
    }
    if(!exec) memset(addr, 0, len);       /* HotSpot compte sur des pages à zéro */
    return 0;
}

/* Java rend souvent les bords d'une réserve trop grande : la plage rétrécit, sinon on élargirait chez un autre. */
static void oublier(char *a, size_t len) {
    char *f = a + len;
    int i;
    for(i = np - 1; i >= 0; i--) {
        char *d = plages[i].a, *e = d + plages[i].len;
        if(e <= a || d >= f) continue;
        if(d < a && e > f) { plages[i].len = a - d; if(np < MAX_PLAGES) { plages[np].a = f; plages[np++].len = e - f; } }
        else if(d < a) plages[i].len = a - d;
        else if(e > f) { plages[i].a = f; plages[i].len = e - f; }
        else plages[i] = plages[--np];
    }
}

int ps4_release(void *addr, size_t len) {
    int rc;
    len = ARRONDI(len);
    pthread_mutex_lock(&verrou);
    rc = __real_munmap(addr, len);
    if(rc == 0) oublier(addr, len);
    if(rc == 0) rendre(addr, len);
    pthread_mutex_unlock(&verrou);
    return rc;
}

size_t ps4_libre(void) {
    off_t off; size_t len = 0;
    sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), PAGE, &off, &len);
    return len;
}

static int zero(const char *p, size_t len) {
    size_t i;
    for(i = 0; i < len; i += 512) if(*(const long *)(p + i) != 0) return 0;
    return 1;
}

int ps4_memoire_essai(void (*dire)(const char *)) {
    static const unsigned char code[] = { 0xb8, 0x2a, 0, 0, 0, 0xc3 };     /* mov eax,42 ; ret */
    size_t G = 1UL << 30, M = 1UL << 20, avant = ps4_libre();
    char ligne[160], *b, *x;
    int bad = 0, i, n0 = nm;
#define V(nom, cond) do { int ok_ = (cond); bad += !ok_; snprintf(ligne, sizeof(ligne), "%s : %s\n", nom, ok_ ? "ok" : "ECHEC"); dire(ligne); } while(0)
    b = ps4_reserve(NULL, G, 2 * M);
    snprintf(ligne, sizeof(ligne), "libre %lu Mo, reserve en %p\n", (unsigned long)(avant / M), (void *)b); dire(ligne);
    V("reserver 1 Go aligne sur 2 Mo", b != NULL && ((size_t)b & (2 * M - 1)) == 0);
    if(b == NULL) return bad;
    V("engager 64 Mo", ps4_commit(b + 16 * M, 64 * M, 0) == 0);
    V("pages a zero", zero(b + 16 * M, 64 * M));
    memset(b + 16 * M, 0x55, 64 * M);
    V("rendre 16 Mo au milieu", ps4_uncommit(b + 32 * M, 16 * M) == 0 && nm == n0 + 2);
    V("voisins intacts", b[32 * M - 1] == 0x55 && b[48 * M] == 0x55);
    V("reprendre 16 Mo a zero", ps4_commit(b + 32 * M, 16 * M, 0) == 0 && zero(b + 32 * M, 16 * M));
    V("voisins encore intacts", b[32 * M - 1] == 0x55 && b[48 * M] == 0x55);
    V("code executable", ps4_commit(b + 512 * M, 4 * M, 1) == 0);
    memcpy(b + 512 * M, code, sizeof(code));
    V("executer", ((int (*)(void))(b + 512 * M))() == 42);
    V("agrandir le code", ps4_commit(b + 516 * M, M, 1) == 0 && ((int (*)(void))(b + 512 * M))() == 42);
    V("proteger puis rouvrir", mprotect(b + 16 * M, PAGE, PROT_NONE) == 0
        && mprotect(b + 16 * M, PAGE, PROT_READ | PROT_WRITE) == 0 && b[16 * M] == 0x55);
    for(i = 0; i < 1000 && ps4_commit(b + 600 * M + i * 4 * PAGE, 4 * PAGE, 0) == 0; i++) ;
    V("petits morceaux regroupes", nm - n0 < 200);
    V("1000 petits engagements", i == 1000);
    V("interdire une zone reservee", mprotect(b + 900 * M, PAGE, PROT_NONE) == 0);
    x = ps4_reserve(NULL, 64 * M, PAGE);
    V("liberer les bords", ps4_release(x, 8 * M) == 0 && ps4_release(x + 40 * M, 24 * M) == 0
        && ps4_commit(x + 8 * M, 32 * M, 0) == 0 && zero(x + 8 * M, 32 * M) && ps4_release(x + 8 * M, 32 * M) == 0);
    x = ps4_reserve((void *)0x700000000UL, 512 * M, PAGE);
    snprintf(ligne, sizeof(ligne), "adresse demandee 0x700000000, obtenue %p\n", (void *)x); dire(ligne);
    if(x != NULL) ps4_release(x, 512 * M);
    V("tout liberer", ps4_release(b, G) == 0 && nm == n0);
    V("memoire physique rendue", ps4_libre() == avant);
    return bad;
}

/* ---- Sémaphores : complément de os_ps4.c, même structure ---- */
typedef struct { pthread_mutex_t lock; pthread_cond_t cond; int value; } Sem;

int ps4_sem_timedwait(void **sem, const struct timespec *abs) {
    Sem *s = *sem;
    int rc = 0;
    pthread_mutex_lock(&s->lock);
    while(s->value == 0 && rc == 0)
        rc = abs == NULL ? ETIMEDOUT : pthread_cond_timedwait(&s->cond, &s->lock, abs);
    if(s->value > 0) { s->value--; rc = 0; }
    pthread_mutex_unlock(&s->lock);
    if(rc != 0) { errno = rc; return -1; }
    return 0;
}
int ps4_sem_trywait(void **sem) { return ps4_sem_timedwait(sem, NULL); }
int ps4_sem_destroy(void **sem) {
    Sem *s = *sem;
    if(s != NULL) { pthread_mutex_destroy(&s->lock); pthread_cond_destroy(&s->cond); free(s); *sem = NULL; }
    return 0;
}

/* ---- sysctl : 6 coeurs et 4 Go pour un jeu ---- */
int ps4_sysctl(const int *name, unsigned n, void *old, size_t *oldlen, const void *nw, size_t nwlen) {
    if(n == 2 && name[0] == 6 && name[1] == 3) { *(int *)old = 6; return 0; }
    if(n == 2 && name[0] == 6 && name[1] == 5) { *(unsigned long *)old = 4UL << 30; return 0; }
    errno = ENOENT;
    return -1;
}
int ps4_sysctlbyname(const char *name, void *old, size_t *oldlen, const void *nw, size_t nwlen) { errno = ENOENT; return -1; }
int ps4_sysctlnametomib(const char *name, int *mib, size_t *n) { errno = ENOENT; return -1; }

/* ---- dladdr : une seule « bibliothèque », le programme ---- */
#include <dlfcn.h>
extern char __text_start[];
int ps4_dladdr(const void *addr, Dl_info *info) {
    size_t d = (size_t)addr - (size_t)__text_start;
    if((size_t)addr < (size_t)__text_start || d > (64UL << 20)) return 0;
    info->dli_fname = PS4_LIBJVM; info->dli_fbase = __text_start;
    info->dli_sname = NULL; info->dli_saddr = NULL;
    return 1;
}
const char *const sys_signame[32] = { "0", "HUP", "INT", "QUIT", "ILL", "TRAP", "ABRT", "EMT", "FPE", "KILL", "BUS",
    "SEGV", "SYS", "PIPE", "ALRM", "TERM", "URG", "STOP", "TSTP", "CONT", "CHLD", "TTIN", "TTOU", "IO", "XCPU",
    "XFSZ", "VTALRM", "PROF", "WINCH", "INFO", "USR1", "USR2" };
/* Profileur de Sun, jamais présent. */
void collector_func_load(char *name, void *a, void *b, void *c, int len, int off, void *d) { }

/* ---- Thread courant de HotSpot (voir compat_hs.hpp) ---- */
static __thread void *courant __attribute__((tls_model("local-exec")));
int ps4_cle_creer(pthread_key_t *k, void (*fin)(void *)) { *k = 0; return 0; }
void *ps4_cle_lire(pthread_key_t k) { return courant; }
int ps4_cle_ecrire(pthread_key_t k, const void *v) { courant = (void *)v; return 0; }

#include <unistd.h>
#define TEXTE_(x) #x
#define TEXTE(x) TEXTE_(x)
#ifndef PS4_JAVA
#define PS4_JAVA 17
#endif
#define JRE "jre" TEXTE(PS4_JAVA)
const char *ps4_libjvm17(void) {
    return access("/data/mcps4/" JRE "/lib/modules", F_OK) == 0 ? "/data/mcps4/" JRE "/lib/server/libjvm.so" : "/app0/" JRE "/lib/server/libjvm.so";
}
