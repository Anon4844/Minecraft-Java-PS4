/* Le système Linux vu par les bibliothèques des mods : seules les fonctions dont la forme diffère entre Linux et la PS4 sont ici (numéros d'erreur,
 * options d'ouverture, structures, verrous, langues) ; les autres viennent telles quelles de la libc (linux_table, voir generer.sh). */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <pthread.h>
#include <sched.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>
#undef d_fileno
#include "linux.h"
#include "linux_table.h"
#include "../compat.h"
#undef dlopen
#undef dlsym

int ps4Seed(unsigned char *o, unsigned n);
int sceKernelDlsym(int module, const char *nom, void **adresse);

/* ---- numéros d'erreur ---- */
static const short erreurs[][2] = {     /* Linux, puis le nôtre ; les 34 premiers sont les mêmes, sauf 11 */
    { 11, EAGAIN }, { 35, EDEADLK }, { 36, ENAMETOOLONG }, { 37, ENOLCK }, { 38, ENOSYS }, { 39, ENOTEMPTY }, { 40, ELOOP }, { 75, EOVERFLOW }, { 84, EILSEQ },
    { 88, ENOTSOCK }, { 90, EMSGSIZE }, { 95, EOPNOTSUPP }, { 97, EAFNOSUPPORT }, { 98, EADDRINUSE }, { 99, EADDRNOTAVAIL }, { 101, ENETUNREACH }, { 103, ECONNABORTED },
    { 104, ECONNRESET }, { 105, ENOBUFS }, { 106, EISCONN }, { 107, ENOTCONN }, { 110, ETIMEDOUT }, { 111, ECONNREFUSED }, { 113, EHOSTUNREACH }, { 114, EALREADY }, { 115, EINPROGRESS } };
static int versLinux(int e) {
    unsigned i;
    for(i = 0; i < sizeof(erreurs) / sizeof(*erreurs); i++) if(erreurs[i][1] == e) return erreurs[i][0];
    return e < 35 ? e : 5;
}
static int versNous(int e) {
    unsigned i;
    for(i = 0; i < sizeof(erreurs) / sizeof(*erreurs); i++) if(erreurs[i][0] == e) return erreurs[i][1];
    return e;
}
/* Le programme lit et écrit sa copie ; une erreur neuve de la libc y est reprise, puis effacée chez nous. */
static __thread int l_errno;
static int *x_errno(void) { if(errno != 0) { l_errno = versLinux(errno); errno = 0; } return &l_errno; }
static char *x_strerror(int e) { return strerror(versNous(e)); }
static int x_strerror_r(int e, char *b, size_t n) { return strerror_r(versNous(e), b, n); }

/* ---- fichiers ---- */
static int options(int o) {
    static const int t[][2] = { { 0100, O_CREAT }, { 0200, O_EXCL }, { 01000, O_TRUNC }, { 02000, O_APPEND }, { 04000, O_NONBLOCK }, { 0200000, O_DIRECTORY }, { 0400000, O_NOFOLLOW }, { 04010000, O_SYNC } };
    int r = o & 3; unsigned i;
    for(i = 0; i < sizeof(t) / sizeof(*t); i++) if((o & t[i][0]) != 0) r |= t[i][1];
    return r;       /* O_CLOEXEC : rien à fermer, aucun autre programme n'est lancé */
}
/* La PS4 rend 0 comme numéro de fichier ; stat() en fabrique un avec le chemin (os_ps4.c). fstat() doit rendre le même :
 * sinon SQLite croit que sa base a été déplacée, ou prend deux bases pour une seule. */
#define MAX_FD 1024
static struct { uint64_t ino, dev; } numeros[MAX_FD];
static int retenir(int fd, const char *p) {
    struct stat s;
    int e = errno;
    if(fd >= 0 && fd < MAX_FD) { int ok = stat(p, &s) == 0; numeros[fd].ino = ok ? s.st_ino : 0; numeros[fd].dev = ok ? s.st_dev : 0; errno = e; }
    return fd;
}
static int x_open(const char *p, int o, ...) {
    va_list a; int m = 0;
    if(o & 0100) { va_start(a, o); m = va_arg(a, int); va_end(a); }
    return retenir(open(p, options(o), m), p);
}
static int x_openat(int d, const char *p, int o, ...) {
    va_list a; int m = 0;
    if(o & 0100) { va_start(a, o); m = va_arg(a, int); va_end(a); }
    if(d != -100 && p[0] != '/') { errno = ENOSYS; return -1; }
    return retenir(open(p, options(o), m), p);
}
static int x_fcntl(int fd, int c, ...) {
    va_list a; long v; int r;
    va_start(a, c); v = va_arg(a, long); va_end(a);
    switch(c) {
        case 0: case 1030: r = fcntl(fd, F_DUPFD, (int)v); if(r >= 0 && r < MAX_FD && fd >= 0 && fd < MAX_FD) numeros[r] = numeros[fd]; return r;
        case 1: return 1;
        case 2: return 0;
        case 3: r = fcntl(fd, F_GETFL, 0); return r < 0 ? r : (r & 3) | (r & O_APPEND ? 02000 : 0) | (r & O_NONBLOCK ? 04000 : 0);
        case 4: return fcntl(fd, F_SETFL, options((int)v));
        case 5: if(v) *(short *)v = 2; return 0;                  /* verrous de fichier : un seul programme, toujours libres */
        case 6: case 7: case 36: case 37: case 38: return 0;
    }
    errno = EINVAL; return -1;
}
struct l_stat { uint64_t dev, ino, nlink; uint32_t mode, uid, gid, vide; uint64_t rdev; int64_t taille, bloc, blocs; int64_t a[2], m[2], c[2]; int64_t reste[3]; };
static int rendre(int rc, const struct stat *s, struct l_stat *l) {
    if(rc != 0) return rc;
    memset(l, 0, sizeof(*l));
    l->dev = s->st_dev; l->ino = s->st_ino; l->nlink = s->st_nlink; l->mode = s->st_mode; l->uid = s->st_uid; l->gid = s->st_gid; l->rdev = s->st_rdev;
    l->taille = s->st_size; l->bloc = s->st_blksize; l->blocs = s->st_blocks;
    l->a[0] = s->st_atim.tv_sec; l->a[1] = s->st_atim.tv_nsec; l->m[0] = s->st_mtim.tv_sec; l->m[1] = s->st_mtim.tv_nsec; l->c[0] = s->st_ctim.tv_sec; l->c[1] = s->st_ctim.tv_nsec;
    return 0;
}
static int x_stat(const char *p, struct l_stat *l) { struct stat s; return rendre(stat(p, &s), &s, l); }
static int x_lstat(const char *p, struct l_stat *l) { struct stat s; return rendre(lstat(p, &s), &s, l); }
static int x_fstat(int fd, struct l_stat *l) {
    struct stat s; int rc = fstat(fd, &s);
    if(rc == 0 && fd < MAX_FD && numeros[fd].ino != 0) {      /* même quand le noyau donne un numéro : celui de stat() fait foi */
        static int dit;
        if(s.st_ino != numeros[fd].ino && dit++ < 4) printf("linux: fichier %d, numero %llx pour fstat, %llx pour stat\n", fd, (unsigned long long)s.st_ino, (unsigned long long)numeros[fd].ino);
        s.st_ino = numeros[fd].ino; s.st_dev = numeros[fd].dev;
    }
    return rendre(rc, &s, l);
}
static int x_xstat(int v, const char *p, struct l_stat *l) { (void)v; return x_stat(p, l); }
static int x_lxstat(int v, const char *p, struct l_stat *l) { (void)v; return x_lstat(p, l); }
static int x_fxstat(int v, int fd, struct l_stat *l) { (void)v; return x_fstat(fd, l); }
struct l_dirent { uint64_t ino; int64_t place; uint16_t taille; uint8_t genre; char nom[256]; };
static struct l_dirent *x_readdir(DIR *d) {
    static __thread struct l_dirent l;
    struct dirent *e = readdir(d);
    if(e == NULL) return NULL;
    l.ino = e->d_fileno; l.taille = sizeof(l); l.genre = e->d_type; snprintf(l.nom, sizeof(l.nom), "%s", e->d_name);
    return &l;
}
static int x_scandir(const char *p, void *l, void *f, void *t) { (void)p; (void)l; (void)f; (void)t; errno = ENOSYS; return -1; }
static ssize_t x_readlink(const char *p, char *b, size_t n) { (void)p; (void)b; (void)n; errno = EINVAL; return -1; }
static char *x_realpath(const char *p, char *o) { return ps4_realpath(p, o); }
static char *x_realpath_chk(const char *p, char *o, size_t n) { (void)n; return ps4_realpath(p, o); }
static char *x_getcwd(char *b, size_t n) { if(b == NULL && (b = malloc(n ? n : 1024)) != NULL) return ps4_getcwd(b, n ? n : 1024); return b ? ps4_getcwd(b, n) : NULL; }
/* Un fichier partagé en mémoire et modifiable (SQLite) : la PS4 n'est pas sûre là-dessus. Un seul programme s'en sert : une copie, réécrite à la fin. */
static struct { void *a; size_t n; int fd; off_t d; } partages[64];
static pthread_mutex_t p_verrou = PTHREAD_MUTEX_INITIALIZER;
static void *x_mmap(void *a, size_t n, int p, int o, int fd, off_t d) {
    void *r; unsigned i; size_t lu = 0; ssize_t k;
    if((o & 0x20) || (o & 3) != 1 || !(p & PROT_WRITE)) return mmap(a, n, p, (o & 0x20 ? o & 3 : MAP_PRIVATE) | (o & 0x10 ? MAP_FIXED : 0) | (o & 0x20 ? MAP_ANON : 0), o & 0x20 ? -1 : fd, d);
    if((r = mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0)) == MAP_FAILED) return r;
    while(lu < n && (k = pread(fd, (char *)r + lu, n - lu, d + lu)) > 0) lu += k;
    pthread_mutex_lock(&p_verrou);
    for(i = 0; i < 64 && partages[i].a != NULL; i++) ;
    if(i < 64) { partages[i].n = n; partages[i].d = d; partages[i].fd = dup(fd); partages[i].a = r; }
    pthread_mutex_unlock(&p_verrou);
    if(i == 64) { munmap(r, n); errno = ENOMEM; return MAP_FAILED; }
    return r;
}
static int rendrePartage(void *a, int fini) {
    unsigned i; size_t mis = 0; ssize_t k;
    pthread_mutex_lock(&p_verrou);
    for(i = 0; i < 64 && partages[i].a != a; i++) ;
    if(i < 64) {
        while(mis < partages[i].n && (k = pwrite(partages[i].fd, (char *)a + mis, partages[i].n - mis, partages[i].d + mis)) > 0) mis += k;
        if(fini) { close(partages[i].fd); partages[i].a = NULL; }
    }
    pthread_mutex_unlock(&p_verrou);
    return 0;
}
static int x_munmap(void *a, size_t n) { rendrePartage(a, 1); return munmap(a, n); }
static int x_msync(void *a, size_t n, int o) { (void)n; (void)o; return rendrePartage(a, 0); }
static void *x_mremap(void *a, size_t o, size_t n, int f, ...) { (void)a; (void)o; (void)n; (void)f; errno = ENOMEM; return MAP_FAILED; }

/* ---- fils et verrous. Ceux de la PS4 sont des pointeurs, plus petits que ceux de Linux, et une zone à zéro convient aux deux ---- */
static pthread_mutex_t garde = PTHREAD_MUTEX_INITIALIZER;
struct l_mutex { void *p; int vide[2], genre; };       /* 40 octets chez Linux : la PS4 ne se sert que du pointeur, malgré la taille annoncée par pthread.h */
#define M(l) ((pthread_mutex_t *)&(l)->p)
static int recursif(pthread_mutex_t *m) {
    /* cherchées à l'exécution : le premier paquet publié ne les demandait pas, une mise à jour ne s'y chargerait pas */
    static int (*init)(pthread_mutexattr_t *), (*genre)(pthread_mutexattr_t *, int), (*fin)(pthread_mutexattr_t *);
    pthread_mutexattr_t a; int r;
    if(fin == NULL) { sceKernelDlsym(0x2001, "pthread_mutexattr_init", (void **)&init); sceKernelDlsym(0x2001, "pthread_mutexattr_settype", (void **)&genre); sceKernelDlsym(0x2001, "pthread_mutexattr_destroy", (void **)&fin); }
    if(init == NULL || genre == NULL || fin == NULL) return pthread_mutex_init(m, NULL);
    if((r = init(&a)) != 0) return r;
    genre(&a, PTHREAD_MUTEX_RECURSIVE); r = pthread_mutex_init(m, &a); fin(&a);
    return r;
}
static void pret(struct l_mutex *l) {       /* PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP : le genre est écrit dans la zone */
    if(*(void *volatile *)&l->p != NULL || l->genre != 1) return;
    pthread_mutex_lock(&garde);
    if(*(void *volatile *)&l->p == NULL) recursif(M(l));
    pthread_mutex_unlock(&garde);
}
static int x_mutex_init(struct l_mutex *l, const int *a) { l->p = NULL; l->genre = a ? *a & 3 : 0; return l->genre == 1 ? recursif(M(l)) : pthread_mutex_init(M(l), NULL); }
static int x_mutex_lock(struct l_mutex *l) { pret(l); return versLinux(pthread_mutex_lock(M(l))); }
static int x_mutex_trylock(struct l_mutex *l) { pret(l); return versLinux(pthread_mutex_trylock(M(l))); }
static int x_mutexattr_init(int *a) { *a = 0; return 0; }
static int x_mutexattr_rien(int *a) { (void)a; return 0; }
static int x_mutexattr_settype(int *a, int g) { *a = g; return 0; }
static int x_mutexattr_autre(int *a, int g) { (void)a; (void)g; return 0; }
static int x_condattr_setclock(int *a, int h) { *a = h; return 0; }
static int x_cond_init(pthread_cond_t *c, const void *a) { (void)a; *(void **)c = NULL; return pthread_cond_init(c, NULL); }
static int x_cond_timedwait(pthread_cond_t *c, struct l_mutex *l, const struct timespec *t) { return versLinux(pthread_cond_timedwait(c, M(l), t)); }
static int x_cond_clockwait(pthread_cond_t *c, struct l_mutex *l, int h, const struct timespec *t) {
    struct timespec m, r; int64_t ns;
    if(h == 0) return x_cond_timedwait(c, l, t);
    clock_gettime(h, &m); clock_gettime(CLOCK_REALTIME, &r);
    ns = (t->tv_sec - m.tv_sec) * 1000000000LL + t->tv_nsec - m.tv_nsec + r.tv_nsec;
    r.tv_sec += ns / 1000000000LL; ns %= 1000000000LL; if(ns < 0) { ns += 1000000000LL; r.tv_sec--; } r.tv_nsec = ns;
    return x_cond_timedwait(c, l, &r);
}
static int x_once(volatile int *o, void (*f)(void)) {       /* un entier chez Linux : 0 à faire, 1 en cours, 2 fait */
    if(__atomic_load_n(o, __ATOMIC_ACQUIRE) == 2) return 0;
    if(__sync_bool_compare_and_swap(o, 0, 1)) { f(); __atomic_store_n(o, 2, __ATOMIC_RELEASE); }
    else while(__atomic_load_n(o, __ATOMIC_ACQUIRE) != 2) usleep(100);
    return 0;
}
static int x_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *v) { return versLinux(pthread_create(t, a, f, v)); }
static int x_zero(void) { return 0; }
static int x_un(void) { return 1; }
static int x_enosys(void) { errno = ENOSYS; return -1; }
static int x_getattr(pthread_t t, void *a) { (void)t; (void)a; return 38; }
static int x_getschedparam(pthread_t t, int *g, int *p) { (void)t; if(g) *g = 0; if(p) *p = 0; return 0; }
static int x_getaffinity(int p, size_t n, unsigned char *m) { (void)p; if(n == 0) return -1; memset(m, 0, n); m[0] = 0x3f; return 0; }
static int x_gettid(void) { return (int)((uintptr_t)pthread_self() >> 4 & 0x7fffffff); }

/* futex : attendre qu'un entier change. Une salle d'attente par paquet d'adresses ; les réveils en trop sont permis. */
static struct { pthread_mutex_t m; pthread_cond_t c; } salles[64];
static long futex(volatile int *a, int op, int v, const struct timespec *t) {
    unsigned k = (uintptr_t)a >> 2 & 63; int r = 0;
    switch(op & 0x7f) {
        case 0: case 9: {
            struct timespec fin;
            if(t != NULL) {
                int64_t ns = t->tv_sec * 1000000000LL + t->tv_nsec;
                clock_gettime(CLOCK_REALTIME, &fin);
                if((op & 0x7f) == 9) { struct timespec m; if(op & 256) m = fin; else clock_gettime(CLOCK_MONOTONIC, &m); ns -= m.tv_sec * 1000000000LL + m.tv_nsec; }
                if(ns < 0) ns = 0;
                ns += fin.tv_nsec; fin.tv_sec += ns / 1000000000LL; fin.tv_nsec = ns % 1000000000LL;
            }
            pthread_mutex_lock(&salles[k].m);
            if(*a != v) { pthread_mutex_unlock(&salles[k].m); errno = EAGAIN; return -1; }
            r = t ? pthread_cond_timedwait(&salles[k].c, &salles[k].m, &fin) : pthread_cond_wait(&salles[k].c, &salles[k].m);
            pthread_mutex_unlock(&salles[k].m);
            if(r == ETIMEDOUT) { errno = ETIMEDOUT; return -1; }
            return 0; }
        case 1: case 10: pthread_mutex_lock(&salles[k].m); pthread_cond_broadcast(&salles[k].c); pthread_mutex_unlock(&salles[k].m); return v > 0 && v < 64 ? 1 : v;
    }
    errno = ENOSYS; return -1;
}
static ssize_t x_getrandom(void *b, size_t n, unsigned f) { (void)f; if(ps4Seed(b, n) != 0) { errno = EIO; return -1; } return n; }
static int x_getentropy(void *b, size_t n) { return x_getrandom(b, n, 0) < 0 ? -1 : 0; }
static uint32_t x_arc4random(void) { uint32_t v = 0; ps4Seed((unsigned char *)&v, sizeof(v)); return v; }
static long x_syscall(long n, long a, long b, long c, long d) {
    switch(n) {
        case 202: return futex((volatile int *)a, (int)b, (int)c, (const struct timespec *)d);
        case 186: return x_gettid();
        case 24: return sched_yield();
        case 318: return x_getrandom((void *)a, b, c);
    }
    errno = ENOSYS; return -1;
}

/* ---- langues : la bibliothèque C++ lit directement l'intérieur de celle de la glibc. Une seule, « C » ---- */
struct l_locale { void *parts[13]; const unsigned short *b; const int32_t *bas, *haut; const char *noms[13]; };
const unsigned short **__ctype_b_loc(void); const int32_t **__ctype_tolower_loc(void); const int32_t **__ctype_toupper_loc(void);
static struct l_locale *x_locale(void) {
    static struct l_locale l; int i;
    if(l.b == NULL) { l.bas = *__ctype_tolower_loc(); l.haut = *__ctype_toupper_loc(); for(i = 0; i < 13; i++) l.noms[i] = "C"; l.b = *__ctype_b_loc(); }
    return &l;
}
static struct l_locale *x_newlocale(int m, const char *n, void *b) { (void)m; (void)b; if(n && *n && strcmp(n, "C") && strcmp(n, "POSIX")) { errno = ENOENT; return NULL; } return x_locale(); }
static struct l_locale *x_uselocale(void *l) { (void)l; return x_locale(); }
static float x_strtof_l(const char *s, char **f, void *l) { (void)l; return strtof(s, f); }
static double x_strtod_l(const char *s, char **f, void *l) { (void)l; return strtod(s, f); }
static long double x_strtold_l(const char *s, char **f, void *l) { (void)l; return strtold(s, f); }
static int x_strcoll_l(const char *a, const char *b, void *l) { (void)l; return strcmp(a, b); }
static size_t x_strxfrm_l(char *a, const char *b, size_t n, void *l) { (void)l; return strxfrm(a, b, n); }
static int x_wcscoll_l(const wchar_t *a, const wchar_t *b, void *l) { (void)l; return wcscmp(a, b); }
static size_t x_wcsxfrm_l(wchar_t *a, const wchar_t *b, size_t n, void *l) { (void)l; return wcsxfrm(a, b, n); }
static size_t x_strftime_l(char *s, size_t n, const char *f, const struct tm *t, void *l) { (void)l; return strftime(s, n, f, t); }
static size_t x_wcsftime_l(wchar_t *s, size_t n, const wchar_t *f, const struct tm *t, void *l) { (void)l; return wcsftime(s, n, f, t); }
char *nl_langinfo(int);
static char *x_langinfo_l(int i, void *l) { (void)l; return nl_langinfo(i); }
static wctype_t x_wctype_l(const char *n, void *l) { (void)l; return wctype(n); }
static int x_iswctype_l(wint_t c, wctype_t t, void *l) { (void)l; return iswctype(c, t); }
static wint_t x_towlower_l(wint_t c, void *l) { (void)l; return towlower(c); }
static wint_t x_towupper_l(wint_t c, void *l) { (void)l; return towupper(c); }

/* ---- variantes « vérifiées » de la glibc : la taille du tampon est en plus ---- */
static int x_vsnprintf_chk(char *b, size_t n, int f, size_t t, const char *s, va_list a) { (void)f; return vsnprintf(b, n < t ? n : t, s, a); }
static int x_snprintf_chk(char *b, size_t n, int f, size_t t, const char *s, ...) { va_list a; int r; va_start(a, s); r = x_vsnprintf_chk(b, n, f, t, s, a); va_end(a); return r; }
static int x_vsprintf_chk(char *b, int f, size_t t, const char *s, va_list a) { (void)f; return t == (size_t)-1 ? vsprintf(b, s, a) : vsnprintf(b, t, s, a); }
static int x_sprintf_chk(char *b, int f, size_t t, const char *s, ...) { va_list a; int r; va_start(a, s); r = x_vsprintf_chk(b, f, t, s, a); va_end(a); return r; }
static int x_vfprintf_chk(FILE *o, int f, const char *s, va_list a) { (void)f; return vfprintf(o, s, a); }
static int x_fprintf_chk(FILE *o, int f, const char *s, ...) { va_list a; int r; (void)f; va_start(a, s); r = vfprintf(o, s, a); va_end(a); return r; }
static int x_printf_chk(int f, const char *s, ...) { va_list a; int r; (void)f; va_start(a, s); r = vprintf(s, a); va_end(a); return r; }
static size_t x_fread_chk(void *b, size_t t, size_t n, size_t k, FILE *f) { (void)t; return fread(b, n, k, f); }
static ssize_t x_read_chk(int fd, void *b, size_t n, size_t t) { return read(fd, b, n < t ? n : t); }
static size_t x_mbsnrtowcs_chk(wchar_t *d, const char **s, size_t n, size_t k, mbstate_t *e, size_t t) { (void)t; return mbsnrtowcs(d, s, n, k, e); }
static size_t x_mbsrtowcs_chk(wchar_t *d, const char **s, size_t k, mbstate_t *e, size_t t) { (void)t; return mbsrtowcs(d, s, k, e); }

/* ---- divers ---- */
static __thread int (*tri)(const void *, const void *, void *); static __thread void *tri_avec;
static int trier(const void *a, const void *b) { return tri(a, b, tri_avec); }
static void x_qsort_r(void *b, size_t n, size_t t, int (*f)(const void *, const void *, void *), void *v) {
    int (*f0)(const void *, const void *, void *) = tri; void *v0 = tri_avec;       /* un tri peut en appeler un autre */
    tri = f; tri_avec = v; qsort(b, n, t, trier); tri = f0; tri_avec = v0;
}
static void *x_reallocarray(void *p, size_t a, size_t b) { size_t t; if(__builtin_mul_overflow(a, b, &t)) { errno = ENOMEM; return NULL; } return realloc(p, t); }
static int x_isinf(double x) { return __builtin_isinf_sign(x); }
static int x_isinff(float x) { return __builtin_isinf_sign(x); }
static int x_isnan(double x) { return x != x; }
static int x_isnanf(float x) { return x != x; }
static int x_finite(double x) { return __builtin_isfinite(x); }
static int x_finitef(float x) { return __builtin_isfinite(x); }
static unsigned long x_getauxval(unsigned long t) { return t == 6 ? 4096 : 0; }
static char *x_gettext(const char *m) { return (char *)m; }
static char *x_dgettext(const char *d, const char *m) { (void)d; return (char *)m; }
static long x_sysconf(int n) { switch(n) { case 30: return 4096; case 83: case 84: return 6; case 85: return 5L << 30 >> 12; case 86: return 1L << 30 >> 12; case 4: return 256; case 2: return 100; } return sysconf(n); }
static void *x_rawmemchr(const char *p, int c) { while(*p != (char)c) p++; return (void *)p; }
/* sémaphores : 32 octets chez Linux */
struct l_sem { void *m, *c; int n, vide[3]; };
static int x_sem_init(struct l_sem *s, int p, unsigned n) { (void)p; memset(s, 0, sizeof(*s)); s->n = n; pthread_mutex_init((pthread_mutex_t *)&s->m, NULL); pthread_cond_init((pthread_cond_t *)&s->c, NULL); return 0; }
static int x_sem_destroy(struct l_sem *s) { pthread_mutex_destroy((pthread_mutex_t *)&s->m); pthread_cond_destroy((pthread_cond_t *)&s->c); return 0; }
static int x_sem_post(struct l_sem *s) { pthread_mutex_lock((pthread_mutex_t *)&s->m); s->n++; pthread_cond_signal((pthread_cond_t *)&s->c); pthread_mutex_unlock((pthread_mutex_t *)&s->m); return 0; }
static int prendre(struct l_sem *s, int attendre, const struct timespec *t) {
    int r = 0;
    pthread_mutex_lock((pthread_mutex_t *)&s->m);
    while(s->n <= 0 && attendre && r != ETIMEDOUT) r = t ? pthread_cond_timedwait((pthread_cond_t *)&s->c, (pthread_mutex_t *)&s->m, t) : pthread_cond_wait((pthread_cond_t *)&s->c, (pthread_mutex_t *)&s->m);
    if(s->n > 0) { s->n--; r = 0; } else r = attendre ? ETIMEDOUT : EAGAIN;
    pthread_mutex_unlock((pthread_mutex_t *)&s->m);
    if(r) { errno = r; return -1; }
    return 0;
}
static int x_sem_wait(struct l_sem *s) { return prendre(s, 1, NULL); }
static int x_sem_trywait(struct l_sem *s) { return prendre(s, 0, NULL); }
static int x_sem_timedwait(struct l_sem *s, const struct timespec *t) { return prendre(s, 1, t); }
static int x_sem_getvalue(struct l_sem *s, int *v) { *v = s->n; return 0; }
static int x_pagesize(void) { return 4096; }
static int x_nproc(void) { return 6; }
static void *x_dlsym(void *h, const char *n) { return soEst(h) ? soSymbole(h, n) : linuxFonction(n); }
static void *x_dlopen(const char *n, int m) { (void)m; return n && n[0] == '/' ? soOuvrir(n) : NULL; }
static const char *x_dlerror(void) { return soErreur()[0] ? soErreur() : NULL; }
struct l_info { const char *fichier; void *base; const char *nom; void *a; };
static int x_dladdr(const void *a, struct l_info *i) { memset(i, 0, sizeof(*i)); i->fichier = soFichier(a, &i->base); return i->fichier != NULL; }
static void x_finalize(void *d) { (void)d; }
static FILE *l_stdin, *l_stdout, *l_stderr;
static char seul;       /* __libc_single_threaded : non */

#define X(n, f) { n, (void *)(f) }
static struct linux_nom propres[] = {
    X("__errno_location", x_errno), X("strerror", x_strerror), X("__xpg_strerror_r", x_strerror_r), X("open", x_open), X("open64", x_open), X("openat", x_openat), X("openat64", x_openat), X("fcntl", x_fcntl), X("fcntl64", x_fcntl),
    X("stat", x_stat), X("stat64", x_stat), X("lstat", x_lstat), X("lstat64", x_lstat), X("fstat", x_fstat), X("fstat64", x_fstat), X("__xstat", x_xstat), X("__xstat64", x_xstat), X("__lxstat", x_lxstat), X("__lxstat64", x_lxstat),
    X("__fxstat", x_fxstat), X("__fxstat64", x_fxstat), X("statx", x_enosys), X("readdir", x_readdir), X("readdir64", x_readdir), X("scandir", x_scandir), X("scandir64", x_scandir), X("readlink", x_readlink), X("realpath", x_realpath),
    X("__realpath_chk", x_realpath_chk), X("getcwd", x_getcwd), X("mremap", x_mremap), X("mmap", x_mmap), X("mmap64", x_mmap), X("munmap", x_munmap), X("msync", x_msync), X("madvise", x_zero), X("posix_madvise", x_zero), X("mlock", x_zero), X("munlock", x_zero), X("fchown", x_zero), X("fchmodat", x_enosys), X("unlinkat", x_enosys), X("fdopendir", x_enosys), X("sendfile", x_enosys), X("statvfs", x_enosys), X("__openat_2", x_openat),
    X("pthread_mutex_init", x_mutex_init), X("pthread_mutex_lock", x_mutex_lock), X("pthread_mutex_trylock", x_mutex_trylock), X("pthread_mutexattr_init", x_mutexattr_init), X("pthread_mutexattr_destroy", x_mutexattr_rien),
    X("pthread_mutexattr_settype", x_mutexattr_settype), X("pthread_mutexattr_setprotocol", x_mutexattr_autre), X("pthread_mutexattr_setprioceiling", x_mutexattr_autre), X("pthread_mutexattr_setpshared", x_mutexattr_autre), X("pthread_mutexattr_setrobust", x_mutexattr_autre),
    X("pthread_condattr_init", x_mutexattr_init), X("pthread_condattr_destroy", x_mutexattr_rien), X("pthread_condattr_setclock", x_condattr_setclock), X("pthread_condattr_setpshared", x_mutexattr_autre),
    X("pthread_cond_init", x_cond_init), X("pthread_cond_timedwait", x_cond_timedwait), X("pthread_cond_clockwait", x_cond_clockwait), X("pthread_once", x_once), X("pthread_create", x_create), X("pthread_setname_np", x_zero), X("pthread_getattr_np", x_getattr),
    X("pthread_getschedparam", x_getschedparam), X("pthread_setschedparam", x_zero), X("pthread_setaffinity_np", x_zero), X("pthread_cancel", x_enosys), X("sched_getaffinity", x_getaffinity), X("sched_setaffinity", x_zero), X("sched_getscheduler", x_zero),
    X("sched_setscheduler", x_zero), X("sched_get_priority_min", x_zero), X("sched_get_priority_max", x_zero), X("gettid", x_gettid), X("sigaltstack", x_zero), X("syscall", x_syscall), X("getrandom", x_getrandom), X("getentropy", x_getentropy), X("arc4random", x_arc4random),
    X("newlocale", x_newlocale), X("__newlocale", x_newlocale), X("duplocale", x_uselocale), X("__duplocale", x_uselocale), X("uselocale", x_uselocale), X("__uselocale", x_uselocale), X("freelocale", x_finalize), X("__freelocale", x_finalize),
    X("strtof_l", x_strtof_l), X("__strtof_l", x_strtof_l), X("strtod_l", x_strtod_l), X("__strtod_l", x_strtod_l), X("strtold_l", x_strtold_l), X("__strtold_l", x_strtold_l), X("strcoll_l", x_strcoll_l), X("__strcoll_l", x_strcoll_l), X("strxfrm_l", x_strxfrm_l), X("__strxfrm_l", x_strxfrm_l),
    X("wcscoll_l", x_wcscoll_l), X("__wcscoll_l", x_wcscoll_l), X("wcsxfrm_l", x_wcsxfrm_l), X("__wcsxfrm_l", x_wcsxfrm_l), X("strftime_l", x_strftime_l), X("__strftime_l", x_strftime_l), X("wcsftime_l", x_wcsftime_l), X("__wcsftime_l", x_wcsftime_l), X("nl_langinfo_l", x_langinfo_l), X("__nl_langinfo_l", x_langinfo_l),
    X("wctype_l", x_wctype_l), X("__wctype_l", x_wctype_l), X("iswctype_l", x_iswctype_l), X("__iswctype_l", x_iswctype_l), X("towlower_l", x_towlower_l), X("__towlower_l", x_towlower_l), X("towupper_l", x_towupper_l), X("__towupper_l", x_towupper_l),
    X("gettext", x_gettext), X("dgettext", x_dgettext), X("bindtextdomain", x_dgettext), X("bind_textdomain_codeset", x_dgettext),
    X("__vsnprintf_chk", x_vsnprintf_chk), X("__snprintf_chk", x_snprintf_chk), X("__vsprintf_chk", x_vsprintf_chk), X("__sprintf_chk", x_sprintf_chk), X("__vfprintf_chk", x_vfprintf_chk), X("__fprintf_chk", x_fprintf_chk), X("__printf_chk", x_printf_chk), X("__fread_chk", x_fread_chk),
    X("__read_chk", x_read_chk), X("__mbsnrtowcs_chk", x_mbsnrtowcs_chk), X("__mbsrtowcs_chk", x_mbsrtowcs_chk), X("__memcpy_chk", memcpy), X("__memmove_chk", memmove), X("__memset_chk", memset), X("__strcpy_chk", strcpy), X("__strcat_chk", strcat), X("__strncpy_chk", strncpy),
    X("__wmemcpy_chk", wmemcpy), X("__wmemset_chk", wmemset), X("qsort_r", x_qsort_r), X("reallocarray", x_reallocarray), X("__isinf", x_isinf), X("__isinff", x_isinff), X("__isnan", x_isnan), X("__isnanf", x_isnanf), X("__finite", x_finite), X("__finitef", x_finitef), X("isinf", x_isinf), X("isnan", x_isnan),
    X("__isoc23_strtoul", strtoul), X("__isoc23_strtol", strtol), X("__isoc23_strtoull", strtoull), X("__isoc23_strtoll", strtoll), X("__isoc23_sscanf", sscanf), X("getauxval", x_getauxval), X("sysconf", x_sysconf), X("__sysconf", x_sysconf), X("getpagesize", x_pagesize), X("get_nprocs", x_nproc), X("get_nprocs_conf", x_nproc),
    X("feenableexcept", x_zero), X("fedisableexcept", x_zero), X("secure_getenv", getenv), X("sem_init", x_sem_init), X("sem_destroy", x_sem_destroy), X("sem_post", x_sem_post), X("sem_wait", x_sem_wait), X("sem_trywait", x_sem_trywait), X("sem_timedwait", x_sem_timedwait), X("sem_getvalue", x_sem_getvalue),
    X("system", x_enosys), X("chdir", x_enosys), X("waitpid", x_enosys), X("posix_spawn", x_enosys), X("pclose", x_enosys), X("fork", x_enosys), X("execve", x_enosys), X("popen", x_zero),
    X("socket", x_enosys), X("connect", x_enosys), X("bind", x_enosys), X("listen", x_enosys), X("accept", x_enosys), X("send", x_enosys), X("recv", x_enosys), X("shutdown", x_enosys), X("setsockopt", x_enosys), X("gethostbyname", x_zero), X("gethostbyaddr", x_zero),
    X("dlsym", x_dlsym), X("dlopen", x_dlopen), X("dlclose", x_zero), X("dladdr", x_dladdr), X("getitimer", x_enosys), X("setitimer", x_enosys), X("pthread_attr_setguardsize", x_zero), X("__pthread_key_create", pthread_key_create), X("__strdup", strdup), X("rawmemchr", x_rawmemchr), X("__rawmemchr", x_rawmemchr), X("fopen64", fopen), X("exit", exit), X("dlerror", x_dlerror), X("dl_iterate_phdr", soParcourir), X("_dl_find_object", soObjet), X("__tls_get_addr", soVariable), X("__cxa_thread_atexit_impl", soDestructeur), X("__cxa_atexit", x_zero), X("__cxa_finalize", x_finalize), X("atexit", x_zero),
    X("stdin", &l_stdin), X("stdout", &l_stdout), X("stderr", &l_stderr), X("__libc_single_threaded", &seul), X("__cxa_thread_atexit_un", x_un) };

static int comparer(const void *a, const void *b) { return strcmp(((const struct linux_nom *)a)->nom, ((const struct linux_nom *)b)->nom); }
void *linuxFonction(const char *nom) {
    static volatile int pretes;
    struct linux_nom c = { nom, NULL }, *r;
    if(!pretes) {       /* sous le verrou de charger.c au premier usage */
        int i;
        for(i = 0; i < 64; i++) { pthread_mutex_init(&salles[i].m, NULL); pthread_cond_init(&salles[i].c, NULL); }
        l_stdin = stdin; l_stdout = stdout; l_stderr = stderr; x_locale();
        qsort(propres, sizeof(propres) / sizeof(*propres), sizeof(*propres), comparer);
        pretes = 1;
    }
    if((r = bsearch(&c, propres, sizeof(propres) / sizeof(*propres), sizeof(*propres), comparer)) != NULL) return r->f;
    { void *f = linuxJava(nom); if(f != NULL) return f; }
    r = bsearch(&c, linux_table, linux_ntable, sizeof(*linux_table), comparer);
    if(r != NULL && r->f == NULL) {     /* du système, mais pas demandée par le paquet déjà installé (mise à jour) : cherchée maintenant */
        void *f = NULL;
        return sceKernelDlsym(0x2001, nom, &f) == 0 ? f : NULL;
    }
    return r ? r->f : NULL;
}
